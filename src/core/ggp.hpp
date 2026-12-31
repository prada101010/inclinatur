#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "core/game.hpp"

namespace esp {

// RVAs in libil2cpp.so for ffantihack.DAPAGLLINEL (build 1.135.1).
constexpr uint64_t RVA_GGP_IS_DETECTED = 0x3E52514; // GPCNDKMBNMC()
constexpr uint64_t RVA_GGP_REPORT_INFO = 0x3E4F098; // FILJLLNLBLD(ReportGGPInfo)

// Static field offsets inside ffantihack.DAPAGLLINEL.
constexpr uint64_t OFF_GGP_FLAG_A = 0x00;
constexpr uint64_t OFF_GGP_FLAG_B = 0x01;
constexpr uint64_t OFF_GGP_COUNTER = 0x04;
constexpr uint64_t OFF_GGP_FLAG_C = 0x08;
constexpr uint64_t OFF_GGP_FLOAT_A = 0x48;
constexpr uint64_t OFF_GGP_FLAG_D = 0x58;
constexpr uint64_t OFF_GGP_FLAG_E = 0x59;
constexpr uint64_t OFF_GGP_FLAG_F = 0x5A;
constexpr uint64_t OFF_GGP_FLAG_G = 0x5B;
constexpr uint64_t OFF_GGP_FLAG_H = 0x5C;
constexpr uint64_t OFF_GGP_FLOAT_B = 0x64;
constexpr uint64_t OFF_GGP_FLAG_I = 0x68;
constexpr uint64_t OFF_GGP_STATE = 0x70;

struct GgpSnapshot {
    uint64_t static_base = 0;
    std::optional<bool> detected;
    std::vector<std::pair<uint64_t, uint8_t>> flags;
    std::optional<int32_t> counter;
    std::optional<int32_t> state;
};

// Read-only resolution of the managed GGP static block. Confirms the base via
// emulator read votes, then reports the live detection state without altering
// report channels or server-controlled enable flags.
bool read_ggp_state(const ProcessMem &mem, GgpSnapshot &out, std::string *err = nullptr);
std::string format_ggp_state(const GgpSnapshot &ggp);

} // namespace esp
