#pragma once

#include <cstdint>
#include <istream>
#include <string>
#include <vector>

#include "core/mem.hpp"

namespace esp {

// NT_GNU_BUILD_ID note at the start of both native libraries. Verifying the
// 20-byte ID prevents patching a library whose layout no longer matches.
constexpr uint64_t RVA_ELF_BUILD_ID_NOTE = 0x2D0;
constexpr size_t ELF_BUILD_ID_LEN = 20;
inline constexpr uint8_t ANOGS_BUILD_ID[ELF_BUILD_ID_LEN] = {
    0x4e, 0x40, 0xc1, 0x81, 0xfe, 0x87, 0xe8, 0x29, 0x0a, 0xd2,
    0xe2, 0x26, 0x8a, 0x60, 0xd8, 0x60, 0xde, 0xc6, 0x43, 0x47,
};
inline constexpr uint8_t ANORT_BUILD_ID[ELF_BUILD_ID_LEN] = {
    0x66, 0x35, 0x86, 0x77, 0x7d, 0xeb, 0x64, 0xec, 0x17, 0x84,
    0x68, 0x4a, 0x1b, 0xd9, 0xec, 0x98, 0x9f, 0x1c, 0x21, 0xc0,
};

// libanort.so (TSS anti-hook runtime, build 1.135.1). At 0x15217c the library
// itself writes 0x58 to both bytes when its signature/integrity check passes;
// 0 marks a failed check and feeds a detection report. Keeping them at the
// clean value leaves the hook bridges and report channels fully functional.
constexpr uint64_t RVA_ANORT_SIG_OK_A = 0x1D2D00;
constexpr uint64_t RVA_ANORT_SIG_OK_B = 0x1D2F00;
constexpr uint8_t ANORT_SIG_OK_VALUE = 0x58;
constexpr uint64_t RVA_ANORT_HOOK_MONITOR = 0x1D3DB4; // read-only diagnostic

// Offsets/RVAs for libanogs.so (XCLOUD_VERSION_ACE_7.7.50.28931, build 1.135.1).
constexpr uint64_t RVA_ANOGS_ROOT_TABLE = 0x507FB0;      // 14 root-check callbacks
constexpr size_t ANOGS_ROOT_CHECKS = 14;
constexpr uint64_t RVA_ANOGS_ZERO_RET = 0x1CBAB0;        // mov w0, wzr; ret
constexpr uint64_t RVA_ANOGS_ZERO_RET_ALT = 0x1CBAB8;    // mov w0, wzr; ret
constexpr uint64_t RVA_ANOGS_ROOT_READY = 0x550988;
constexpr uint64_t RVA_ANOGS_ROOT_RESULT = 0x550A0C;
constexpr uint64_t RVA_ANOGS_ROOT_EVIDENCE = 0x550989;
constexpr uint64_t ANOGS_ROOT_EVIDENCE_LEN = 0x80;
constexpr uint64_t RVA_ANOGS_ROOT_CTX_PTR = 0x554AB0;
constexpr uint64_t OFF_ANOGS_ROOT_CTX_RESULT = 0x39D;
constexpr uint64_t OFF_ANOGS_ROOT_CTX_READY = 0x39F;
constexpr uint64_t RVA_ANOGS_TDM_READY = 0x55A19D;
constexpr uint64_t RVA_ANOGS_TDM_ENABLED = 0x55A19C;
constexpr uint64_t RVA_ANOGS_COLLECTOR_PTR = 0x55A218;
constexpr uint64_t OFF_ANOGS_COLLECTOR_98 = 0x98;
constexpr uint64_t OFF_ANOGS_COLLECTOR_HBEAT = 0x99;

// libanogs native check-result objects. Each object is lazily created by a
// pthread_once getter and stored in the global at global_rva. Layout:
//   +0x00 vtable, +0x08 has-run byte, +0x09 result byte (or +0x0C u32 bitmask),
//   evidence buffer follows. Forcing has-run=1 and clearing the result/evidence
//   makes the check report clean without suppressing its report path.
struct NativeCheckObject {
    uint64_t global_rva;
    uint64_t vtable_rva;
    uint32_t object_size;
    uint32_t ready_off;
    uint32_t result_off;   // 0 = none
    uint32_t bitmask_off;  // 0 = none
    uint32_t evidence_off;
    uint32_t evidence_len;
};

inline constexpr NativeCheckObject ANOGS_CHECK_OBJECTS[] = {
    {0x550720, 0x5073E0, 0x50, 8, 9, 0, 0x0A, 0x46},
    {0x550730, 0x507418, 0x90, 8, 9, 0, 0x0A, 0x86},
    {0x550740, 0x507450, 0x50, 8, 9, 0, 0x0A, 0x46},
    {0x550750, 0x507488, 0x10, 8, 0, 0x0C, 0, 0},
    {0x550760, 0x5074C0, 0xA8, 8, 0, 0x0C, 0x10, 0x80},
    {0x550790, 0x507568, 0x90, 8, 9, 0, 0x0A, 0x86},
};
inline constexpr size_t ANOGS_CHECK_OBJECT_COUNT =
    sizeof(ANOGS_CHECK_OBJECTS) / sizeof(ANOGS_CHECK_OBJECTS[0]);

std::vector<uint64_t> parse_library_bases(std::istream &maps, const char *needle);
std::vector<uint64_t> build_root_check_table(uint64_t libanogs_base,
                                             uint64_t thunk_rva = RVA_ANOGS_ZERO_RET);
bool find_library_base(ProcessMem &mem, const char *needle, uint64_t &base);
bool read_build_id(const Memory &mem, uint64_t base, uint8_t out[ELF_BUILD_ID_LEN]);
bool verify_build_id(const Memory &mem, uint64_t base,
                     const uint8_t expected[ELF_BUILD_ID_LEN]);
bool find_library_base_verified(ProcessMem &mem, const char *needle,
                                const uint8_t expected[ELF_BUILD_ID_LEN],
                                uint64_t &base);

class AntiCheatPatcher {
public:
    void reset();

    // Verifies the exact build IDs, redirects libanogs' 14 native root-check
    // callbacks to its built-in "mov w0, wzr; ret" thunk, clears cached root
    // and lazily-created check-result state, and holds libanort's integrity
    // flags at their clean value. Report collection, TDM/TSS upload and the
    // heartbeat collector stay enabled so ACE does not blacklist the client
    // for disabling data upload.
    std::string apply(ProcessMem &mem);

    bool root_patched() const { return root_cache_patched_; }
    bool root_table_patched() const { return root_table_patched_; }
    uint32_t check_objects_patched() const { return check_objects_mask_; }
    bool libanogs_ready() const { return libanogs_verified_; }
    bool libanort_ready() const { return libanort_verified_; }

private:
    bool ensure_bases(ProcessMem &mem);
    bool apply_anogs(ProcessMem &mem, std::string &newly);
    bool apply_anort(ProcessMem &mem, std::string &newly);

    uint64_t libanogs_base_ = 0;
    uint64_t libanort_base_ = 0;
    uint64_t root_thunk_rva_ = 0;
    bool libanogs_verified_ = false;
    bool libanort_verified_ = false;
    bool root_table_patched_ = false;
    bool root_cache_patched_ = false;
    uint32_t check_objects_mask_ = 0;
    bool anort_patched_ = false;
    bool anort_monitor_logged_ = false;
    bool failure_logged_ = false;
    bool active_logged_ = false;
    int attempts_ = 0;
};

} // namespace esp
