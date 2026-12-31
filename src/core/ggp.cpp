#include "core/ggp.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

namespace esp {

namespace {

constexpr uint32_t GGP_EMULATOR_STEPS = 2048;

constexpr uint64_t kFlagOffsets[] = {
    OFF_GGP_FLAG_A, OFF_GGP_FLAG_B, OFF_GGP_FLAG_C, OFF_GGP_FLAG_D,
    OFF_GGP_FLAG_E, OFF_GGP_FLAG_F, OFF_GGP_FLAG_G, OFF_GGP_FLAG_H,
    OFF_GGP_FLAG_I,
};

bool ggp_base_plausible(const ProcessMem &mem, uint64_t base) {
    if (!is_user_ptr(base) || (base & 7) != 0) {
        return false;
    }
    for (uint64_t off : kFlagOffsets) {
        uint8_t value = 0;
        if (!mem.read_u8(base + off, value) || value > 1) {
            return false;
        }
    }
    float f = 0.0f;
    if (!mem.read_f32(base + OFF_GGP_FLOAT_A, f) || !std::isfinite(f) ||
        !mem.read_f32(base + OFF_GGP_FLOAT_B, f) || !std::isfinite(f)) {
        return false;
    }
    return true;
}

} // namespace

bool read_ggp_state(const ProcessMem &mem, GgpSnapshot &out, std::string *err) {
    out = GgpSnapshot{};
    EmuOutcome emu;
    if (!call_method(mem, RVA_GGP_IS_DETECTED, {}, GGP_EMULATOR_STEPS, emu, err)) {
        return false;
    }
    out.detected = (emu.x0 & 1) != 0;

    std::map<uint64_t, int> votes;
    for (const auto &read : emu.reads) {
        uint64_t candidate = 0;
        if (read.size == 1) {
            for (uint64_t off : kFlagOffsets) {
                if (read.addr >= off) {
                    candidate = read.addr - off;
                    if (ggp_base_plausible(mem, candidate)) {
                        ++votes[candidate];
                    }
                }
            }
        } else if (read.size == 4) {
            for (uint64_t off : {OFF_GGP_COUNTER, OFF_GGP_STATE}) {
                if (read.addr >= off) {
                    candidate = read.addr - off;
                    if (ggp_base_plausible(mem, candidate)) {
                        ++votes[candidate];
                    }
                }
            }
        }
    }
    if (votes.empty()) {
        if (err) *err = "GGP static base not found in emulator reads";
        return false;
    }
    auto best = std::max_element(votes.begin(), votes.end(),
                                 [](const auto &a, const auto &b) { return a.second < b.second; });
    out.static_base = best->first;
    for (uint64_t off : kFlagOffsets) {
        uint8_t value = 0;
        if (mem.read_u8(out.static_base + off, value)) {
            out.flags.emplace_back(off, value);
        }
    }
    int32_t value = 0;
    if (mem.read_i32(out.static_base + OFF_GGP_COUNTER, value)) {
        out.counter = value;
    }
    if (mem.read_i32(out.static_base + OFF_GGP_STATE, value)) {
        out.state = value;
    }
    return true;
}

std::string format_ggp_state(const GgpSnapshot &ggp) {
    if (ggp.static_base == 0) {
        return "[ggp] unresolved";
    }
    std::string line = "[ggp] static=0x" + [&] {
        char buf[32];
        std::snprintf(buf, sizeof(buf), "%llX", static_cast<unsigned long long>(ggp.static_base));
        return std::string(buf);
    }();
    line += std::string(" detected=") +
            (ggp.detected ? (*ggp.detected ? "true" : "false") : "?");
    for (const auto &flag : ggp.flags) {
        if (flag.second != 0) {
            char buf[32];
            std::snprintf(buf, sizeof(buf), " +0x%llX=%u",
                          static_cast<unsigned long long>(flag.first), flag.second);
            line += buf;
        }
    }
    return line;
}

} // namespace esp
