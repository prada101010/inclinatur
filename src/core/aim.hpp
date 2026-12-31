#pragma once

#include <chrono>
#include <optional>
#include <vector>

#include "core/game.hpp"

namespace esp {

constexpr uint64_t RVA_GET_LAST_START_FIRE_TIME = 0x7216510;
constexpr uint64_t RVA_GET_IS_PREPARE_ATTACK = 0x721EDAC;
constexpr uint64_t OFF_AIM_COUNT = 0x5C4;
constexpr uint64_t OFF_NEXT_FIRE_ACTION_FROM_AUX_BUTTON = 0x688;
constexpr uint64_t OFF_CALL_SET_AIM_ROTATION_COUNT = 0x890;
constexpr uint64_t OFF_LAST_SMART_FIRE_TIME = 0xEB8;
constexpr uint64_t OFF_IS_LAST_SMART_FIRE = 0xEBC;
constexpr uint64_t OFF_LAST_FIRE_BTN_DOWN_TIME = 0x19F4;
constexpr uint64_t OFF_LAST_START_FIRE_TIME = 0x3F4;
constexpr uint64_t OFF_IS_PREPARE_ATTACK = 0x8C8;

using FireClock = std::chrono::steady_clock;

struct FireSnapshot {
    std::optional<float> last_fire_btn_down_time;
    std::optional<float> last_smart_fire_time;
    std::optional<bool> is_last_smart_fire;
    std::optional<uint32_t> aim_count;
    std::optional<uint32_t> call_set_aim_rotation_count;
    std::optional<bool> next_fire_action_from_aux_button;
    std::optional<float> last_start_fire_time;
    std::optional<bool> is_prepare_attack;

    static FireSnapshot capture(const ProcessMem &mem, uint64_t local);
};

struct FireDelta {
    std::vector<const char *> changed;
    bool prepare_attack = false;

    bool empty() const { return changed.empty() && !prepare_attack; }
};

FireDelta diff_fire(const FireSnapshot &prev, const FireSnapshot &cur);

class FireTracker {
public:
    explicit FireTracker(std::chrono::milliseconds hold = std::chrono::milliseconds(120));

    bool update(const FireSnapshot &snap, FireClock::time_point now);
    bool armed(FireClock::time_point now) const;
    void reset();
    bool has_prev() const { return prev_.has_value(); }
    const FireDelta &last_delta() const { return last_delta_; }

private:
    std::optional<FireSnapshot> prev_;
    std::optional<FireClock::time_point> armed_until_;
    std::chrono::milliseconds hold_;
    FireDelta last_delta_;
};

struct AimTarget {
    uint64_t player = 0;
    Vec3 position;
    Quat rotation;
    float angle_rad = 0.0f;
    float distance = 0.0f;
    std::optional<HeadHandle> handle;
};

struct AimEntityFilter {
    bool ignore_knockdown = true;
    bool ignore_morse = true;
    bool ignore_wukong = true;
    bool ignore_orion = true;
};

// Silent aim: the enemy must be visible and not knocked down; skill filters are configurable.
bool aim_entity_eligible(const EspEntity &entity, const AimEntityFilter &filter = {});

// Selects a visible (fail-closed), alive, non-team, non-knocked enemy honoring
// the skill filters (Morse/Wukong/Orion) with the smallest angle from the
// current aim direction at the chosen hit part.
// Team check and visible check are always on; knockdown/skill filters are configurable.
std::optional<AimTarget> select_aim_target(const ProcessMem &mem, TransformReader &reader,
                                           const std::vector<EspEntity> &entities,
                                           const Vec3 &origin, const Quat &aim, float fov_deg,
                                           HitPart part, const AimEntityFilter &filter = {});

struct SilentAimConfig {
    // Maximum angle between the crosshair (camera) and bullet direction when firing.
    float max_correction_deg = 60.0f;
    // Maximum bullet-direction tracking speed while the target moves during a burst.
    float max_angular_speed_deg_s = 1200.0f;
    // Fraction of the correction applied to the camera/crosshair. 0 keeps the
    // crosshair fixed (pure silent aim), 1 moves the camera fully onto the target.
    float camera_follow = 0.6f;
};

// Silent aim: the fire rotation (CurrentAimRotation) is directed at the target
// whenever firing, while the camera/crosshair can follow part or all of the
// correction according to camera_follow. Does not touch lock objects, bitarrays,
// or any other state; both rotations are restored when the shot ends.
class SilentAimWriter {
public:
    void configure(const SilentAimConfig &cfg) { config_ = cfg; }
    bool apply(WritableMemory &mem, uint64_t local, const Quat &desired,
               std::chrono::microseconds dt);
    void release(WritableMemory &mem, uint64_t local);
    void reset();
    bool active() const { return original_.has_value(); }
    bool wrote_once() const { return wrote_once_; }
    float last_correction_deg() const { return last_correction_deg_; }
    bool crosshair_pinned() const { return original_camera_.has_value(); }

private:
    std::optional<Quat> original_;
    std::optional<Quat> original_camera_;
    std::optional<Quat> anchor_;
    std::optional<Quat> written_;
    std::optional<Quat> written_camera_;
    float last_correction_deg_ = 0.0f;
    bool wrote_once_ = false;
    SilentAimConfig config_;
};

} // namespace esp
