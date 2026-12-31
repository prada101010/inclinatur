#pragma once

#include <atomic>
#include <cstdint>

namespace esp {

struct EspOptions {
    std::atomic<bool> esp_enabled{true};
    std::atomic<bool> show_box{true};
    std::atomic<bool> show_name{true};
    std::atomic<bool> show_health{true};
    std::atomic<bool> show_distance{true};
    std::atomic<bool> show_weapon{true};
    std::atomic<bool> show_alert{true};
    std::atomic<bool> visible_only{false};
    std::atomic<bool> ignore_knockdown{true};
    std::atomic<bool> esp_ignore_morse{false};
    std::atomic<bool> esp_ignore_wukong{false};
    std::atomic<bool> esp_ignore_orion{false};
    std::atomic<bool> silent_aim{false};
    std::atomic<float> aim_max_correction{60.0f};
    std::atomic<float> aim_max_speed{1200.0f};
    std::atomic<float> aim_camera_follow{0.85f};
    std::atomic<float> aim_jitter_deg{0.35f};
    std::atomic<bool> show_fov{false};
    std::atomic<bool> aim_ignore_knockdown{true};
    std::atomic<bool> aim_ignore_morse{true};
    std::atomic<bool> aim_ignore_wukong{true};
    std::atomic<bool> aim_ignore_orion{true};
    std::atomic<float> aim_fov{60.0f};
    std::atomic<int> aim_part{0};
    std::atomic<bool> no_spread{false};
    std::atomic<bool> no_recoil{false};
    std::atomic<bool> aim_collider{false};
    std::atomic<bool> sniper_aim_assist{false};
};

int run_overlay(int forced_pid, EspOptions &options);

} // namespace esp
