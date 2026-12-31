#include "core/anticheat.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace esp {

namespace {

bool write_if_different(ProcessMem &mem, uint64_t addr, const uint8_t *data, size_t len) {
    std::vector<uint8_t> cur(len, 0);
    if (mem.read(addr, cur.data(), len)) {
        if (std::memcmp(cur.data(), data, len) == 0) {
            return true;
        }
    }
    if (!mem.write(addr, data, len)) {
        return false;
    }
    std::vector<uint8_t> check(len, 0);
    return mem.read(addr, check.data(), len) && std::memcmp(check.data(), data, len) == 0;
}

uint64_t find_zero_ret_thunk(const ProcessMem &mem, uint64_t base) {
    for (uint64_t rva : {RVA_ANOGS_ZERO_RET, RVA_ANOGS_ZERO_RET_ALT}) {
        uint32_t insn0 = 0;
        uint32_t insn1 = 0;
        if (mem.read_u32(base + rva, insn0) && mem.read_u32(base + rva + 4, insn1) &&
            insn0 == 0x2A1F03E0u && insn1 == 0xD65F03C0u) {
            return rva;
        }
    }
    return 0;
}

} // namespace

std::vector<uint64_t> parse_library_bases(std::istream &maps, const char *needle) {
    std::vector<uint64_t> candidates;
    if (needle == nullptr || *needle == '\0') {
        return candidates;
    }
    std::string line;
    while (std::getline(maps, line)) {
        std::istringstream iss(line);
        std::string range, perms, offset_text, dev, inode;
        if (!(iss >> range >> perms >> offset_text >> dev >> inode)) {
            continue;
        }
        std::string path;
        std::getline(iss, path);
        if (path.find(needle) == std::string::npos) {
            continue;
        }
        const size_t dash = range.find('-');
        if (dash == std::string::npos) {
            continue;
        }
        uint64_t start = std::strtoull(range.substr(0, dash).c_str(), nullptr, 16);
        if (start == 0) {
            continue;
        }
        uint64_t file_off = std::strtoull(offset_text.c_str(), nullptr, 16);
        if (file_off == 0) {
            candidates.push_back(start);
        } else if (start >= file_off) {
            candidates.push_back(start - file_off);
        }
    }
    return candidates;
}

std::vector<uint64_t> build_root_check_table(uint64_t libanogs_base, uint64_t thunk_rva) {
    return std::vector<uint64_t>(ANOGS_ROOT_CHECKS, libanogs_base + thunk_rva);
}

bool find_library_base(ProcessMem &mem, const char *needle, uint64_t &base) {
    base = 0;
    if (mem.pid <= 0 || needle == nullptr || *needle == '\0') {
        return false;
    }
    std::ifstream maps("/proc/" + std::to_string(mem.pid) + "/maps");
    if (!maps) {
        return false;
    }
    for (uint64_t candidate : parse_library_bases(maps, needle)) {
        uint32_t magic = 0;
        if (candidate >= 0x10000 && mem.read_u32(candidate, magic) && magic == ELF_MAGIC) {
            base = candidate;
            return true;
        }
    }
    return false;
}

bool read_build_id(const Memory &mem, uint64_t base, uint8_t out[ELF_BUILD_ID_LEN]) {
    if (base < 0x10000) {
        return false;
    }
    uint8_t note[12 + 4 + ELF_BUILD_ID_LEN]{};
    if (!mem.read(base + RVA_ELF_BUILD_ID_NOTE, note, sizeof(note))) {
        return false;
    }
    auto u32 = [&](size_t off) {
        return static_cast<uint32_t>(note[off]) |
               (static_cast<uint32_t>(note[off + 1]) << 8) |
               (static_cast<uint32_t>(note[off + 2]) << 16) |
               (static_cast<uint32_t>(note[off + 3]) << 24);
    };
    // Elf64_Nhdr: namesz=4, descsz=20, type=3 (NT_GNU_BUILD_ID), "GNU\0".
    if (u32(0) != 4 || u32(4) != ELF_BUILD_ID_LEN || u32(8) != 3 ||
        std::memcmp(note + 12, "GNU\0", 4) != 0) {
        return false;
    }
    std::memcpy(out, note + 16, ELF_BUILD_ID_LEN);
    return true;
}

bool verify_build_id(const Memory &mem, uint64_t base,
                     const uint8_t expected[ELF_BUILD_ID_LEN]) {
    uint8_t actual[ELF_BUILD_ID_LEN]{};
    return read_build_id(mem, base, actual) &&
           std::memcmp(actual, expected, ELF_BUILD_ID_LEN) == 0;
}

bool find_library_base_verified(ProcessMem &mem, const char *needle,
                                const uint8_t expected[ELF_BUILD_ID_LEN],
                                uint64_t &base) {
    base = 0;
    std::ifstream maps("/proc/" + std::to_string(mem.pid) + "/maps");
    if (!maps) {
        return false;
    }
    for (uint64_t candidate : parse_library_bases(maps, needle)) {
        uint32_t magic = 0;
        if (candidate >= 0x10000 && mem.read_u32(candidate, magic) &&
            magic == ELF_MAGIC && verify_build_id(mem, candidate, expected)) {
            base = candidate;
            return true;
        }
    }
    return false;
}

void AntiCheatPatcher::reset() {
    libanogs_base_ = 0;
    libanort_base_ = 0;
    root_thunk_rva_ = 0;
    libanogs_verified_ = false;
    libanort_verified_ = false;
    root_table_patched_ = false;
    root_cache_patched_ = false;
    check_objects_mask_ = 0;
    anort_patched_ = false;
    anort_monitor_logged_ = false;
    failure_logged_ = false;
    active_logged_ = false;
    attempts_ = 0;
}

bool AntiCheatPatcher::ensure_bases(ProcessMem &mem) {
    if (libanogs_base_ == 0 ||
        !verify_build_id(mem, libanogs_base_, ANOGS_BUILD_ID)) {
        libanogs_base_ = 0;
        libanogs_verified_ = false;
        root_thunk_rva_ = 0;
        root_table_patched_ = false;
        root_cache_patched_ = false;
        check_objects_mask_ = 0;
        find_library_base_verified(mem, "libanogs.so", ANOGS_BUILD_ID, libanogs_base_);
        libanogs_verified_ = libanogs_base_ != 0;
    }
    if (libanort_base_ == 0 ||
        !verify_build_id(mem, libanort_base_, ANORT_BUILD_ID)) {
        libanort_base_ = 0;
        libanort_verified_ = false;
        anort_patched_ = false;
        anort_monitor_logged_ = false;
        find_library_base_verified(mem, "libanort.so", ANORT_BUILD_ID, libanort_base_);
        libanort_verified_ = libanort_base_ != 0;
    }
    return libanogs_verified_ || libanort_verified_;
}

bool AntiCheatPatcher::apply_anogs(ProcessMem &mem, std::string &newly) {
    const uint64_t base = libanogs_base_;
    if (base == 0) {
        return false;
    }
    const uint8_t zero = 0;
    const uint8_t one = 1;

    // If libanogs restored the thunk code, stop pointing callbacks at it until a
    // valid zero-return thunk is available again; pointing at arbitrary code
    // would make root checks run and report root.
    const uint64_t thunk_rva = find_zero_ret_thunk(mem, base);
    if (root_table_patched_ && root_thunk_rva_ != thunk_rva) {
        root_table_patched_ = false;
    }

    // Re-arm automatically if the game or libanogs restores any patched data.
    if (root_table_patched_ && root_thunk_rva_ != 0) {
        const std::vector<uint64_t> expected = build_root_check_table(base, root_thunk_rva_);
        std::vector<uint64_t> current(expected.size(), 0);
        if (!mem.read(base + RVA_ANOGS_ROOT_TABLE, current.data(),
                      current.size() * sizeof(uint64_t)) ||
            current != expected) {
            root_table_patched_ = false;
        }
    }
    if (root_cache_patched_) {
        uint8_t ready = 0;
        uint8_t result = 1;
        std::vector<uint8_t> evidence(ANOGS_ROOT_EVIDENCE_LEN, 1);
        if (!mem.read(base + RVA_ANOGS_ROOT_READY, &ready, 1) || ready != 1 ||
            !mem.read(base + RVA_ANOGS_ROOT_RESULT, &result, 1) || result != 0 ||
            !mem.read(base + RVA_ANOGS_ROOT_EVIDENCE, evidence.data(), evidence.size()) ||
            std::any_of(evidence.begin(), evidence.end(), [](uint8_t b) { return b != 0; })) {
            root_cache_patched_ = false;
        }
    }

    // Redirect every native root callback (all 14 libanogs root-check
    // entry points, including the uncached ones) to a verified zero-return
    // thunk. No code bytes are modified.
    if (!root_table_patched_ && thunk_rva != 0) {
        root_thunk_rva_ = thunk_rva;
        const std::vector<uint64_t> table = build_root_check_table(base, thunk_rva);
        std::vector<uint8_t> bytes(table.size() * sizeof(uint64_t));
        std::memcpy(bytes.data(), table.data(), bytes.size());
        if (write_if_different(mem, base + RVA_ANOGS_ROOT_TABLE, bytes.data(),
                               bytes.size())) {
            root_table_patched_ = true;
            newly += " anogs:root-table=false";
        }
    }

    // Force libanogs' cached root-check result to false and clear evidence
    // while leaving its telemetry and upload paths untouched.
    if (!root_cache_patched_) {
        bool ok = write_if_different(mem, base + RVA_ANOGS_ROOT_READY, &one, 1) &&
                  write_if_different(mem, base + RVA_ANOGS_ROOT_RESULT, &zero, 1);
        std::vector<uint8_t> evidence(ANOGS_ROOT_EVIDENCE_LEN, 0);
        ok = write_if_different(mem, base + RVA_ANOGS_ROOT_EVIDENCE, evidence.data(),
                                evidence.size()) && ok;
        if (ok) {
            root_cache_patched_ = true;
            newly += " anogs:root-cache=false";
        }
    }
    if (root_cache_patched_) {
        uint64_t ctx = 0;
        if (mem.read_u64(base + RVA_ANOGS_ROOT_CTX_PTR, ctx) && is_user_ptr(ctx)) {
            write_if_different(mem, ctx + OFF_ANOGS_ROOT_CTX_RESULT, &zero, 1);
            write_if_different(mem, ctx + OFF_ANOGS_ROOT_CTX_READY, &one, 1);
        }
    }

    // Neutralize libanogs' native check-result objects as they are lazily
    // created. Verify the vtable before touching an object so a changed layout
    // or unrelated allocation is left alone.
    static_assert(ANOGS_CHECK_OBJECT_COUNT <= 32, "check mask overflow");
    uint32_t check_mask = 0;
    for (size_t i = 0; i < ANOGS_CHECK_OBJECT_COUNT; ++i) {
        const NativeCheckObject &obj = ANOGS_CHECK_OBJECTS[i];
        uint64_t ptr = 0;
        if (!mem.read_u64(base + obj.global_rva, ptr) || !is_user_ptr(ptr)) {
            continue;
        }
        uint64_t vtable = 0;
        if (!mem.read_u64(ptr, vtable) || vtable != base + obj.vtable_rva) {
            continue;
        }
        bool ok = true;
        if (obj.result_off != 0) {
            ok = write_if_different(mem, ptr + obj.result_off, &zero, 1) && ok;
        }
        if (obj.bitmask_off != 0) {
            const uint8_t bits[4] = {0, 0, 0, 0};
            ok = write_if_different(mem, ptr + obj.bitmask_off, bits, sizeof(bits)) &&
                 ok;
        }
        if (obj.evidence_len != 0) {
            std::vector<uint8_t> evidence(obj.evidence_len, 0);
            ok = write_if_different(mem, ptr + obj.evidence_off, evidence.data(),
                                    evidence.size()) &&
                 ok;
        }
        // Set has-run last so a racing reader never sees the old result.
        ok = write_if_different(mem, ptr + obj.ready_off, &one, 1) && ok;
        if (ok) {
            check_mask |= (1u << i);
            if ((check_objects_mask_ & (1u << i)) == 0) {
                newly += " anogs:check-object[" + std::to_string(i) + "]=clean";
            }
        }
    }
    check_objects_mask_ = check_mask;
    return root_table_patched_ && root_cache_patched_;
}

bool AntiCheatPatcher::apply_anort(ProcessMem &mem, std::string &newly) {
    const uint64_t base = libanort_base_;
    if (base == 0) {
        return false;
    }
    const bool ok =
        write_if_different(mem, base + RVA_ANORT_SIG_OK_A, &ANORT_SIG_OK_VALUE, 1) &&
        write_if_different(mem, base + RVA_ANORT_SIG_OK_B, &ANORT_SIG_OK_VALUE, 1);
    if (ok && !anort_patched_) {
        anort_patched_ = true;
        newly += " anort:sig=clean";
    }
    uint8_t monitor = 0;
    if (!anort_monitor_logged_ && mem.read_u8(base + RVA_ANORT_HOOK_MONITOR, monitor) &&
        monitor != 0) {
        anort_monitor_logged_ = true;
        newly += " anort:hook-monitor=" + std::to_string(monitor);
    }
    return ok;
}

std::string AntiCheatPatcher::apply(ProcessMem &mem) {
    ++attempts_;
    ensure_bases(mem);

    std::string newly;
    const bool anogs_ok = apply_anogs(mem, newly);
    const bool anort_ok = apply_anort(mem, newly);

    if (!newly.empty()) {
        if (!active_logged_) {
            active_logged_ = true;
            return "[anticheat] bypass active (anogs+anort):" + newly;
        }
        return "[anticheat] patched:" + newly;
    }
    if (!failure_logged_ && attempts_ >= 100 &&
        (!libanogs_verified_ || !anogs_ok || !anort_ok)) {
        failure_logged_ = true;
        char anogs_text[32];
        char anort_text[32];
        std::snprintf(anogs_text, sizeof(anogs_text), "0x%llX",
                      static_cast<unsigned long long>(libanogs_base_));
        std::snprintf(anort_text, sizeof(anort_text), "0x%llX",
                      static_cast<unsigned long long>(libanort_base_));
        return std::string("[anticheat] incomplete (anogs=") + anogs_text +
               (anogs_ok ? " ok" : " fail") + ", anort=" + anort_text +
               (anort_ok ? " ok" : " fail") + "): table=" +
               (root_table_patched_ ? "ok" : "fail") +
               " cache=" + (root_cache_patched_ ? "ok" : "fail") +
               " checks=" + std::to_string(check_objects_patched()) + "/" +
               std::to_string(ANOGS_CHECK_OBJECT_COUNT);
    }
    return {};
}

} // namespace esp
