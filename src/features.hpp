 
#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <string_view>

namespace zepyro {

enum class Category {
    Cosmetics,
    Player,
    Performance,
    Hitboxes,
    Replay,
    Recorder,
    AdvPlayer,
    AdvReplay,
    Analysis,
    Visuals,
    Automation,
    Statistics,
    Count
};

inline constexpr std::array<char const*, static_cast<size_t>(Category::Count)> CATEGORY_NAMES = {
    "Cosmetics",
    "Player Hacks",
    "Performance",
    "Hitboxes",
    "Replay Bot",
    "Recorder",
    "Adv. Player",
    "Adv. Replay",
    "Level Analysis",
    "Visuals",
    "Automation",
    "Statistics",
};

enum class Kind { Toggle, Number };

struct Feature {
    char const* name;
    char const* setting;
    Category category;
    Kind kind = Kind::Toggle;
};

inline constexpr Feature FEATURES[] = {
    // COSMETICS
    {"2.1 Wave Trail", "wave-trail", Category::Cosmetics},
    {"Classic Wave Trail", "classic-wave-trail", Category::Cosmetics},
    {"Hitbox Trail", "hitbox-trail", Category::Cosmetics},
    {"No Wave Effects", "no-wave-effects", Category::Cosmetics},
    {"No Particles", "no-particles", Category::Cosmetics},
    {"No Orb Effects", "no-orb-rings", Category::Cosmetics},
    {"Custom Trail Color", "custom-trail-color", Category::Cosmetics},
    {"Custom Trail Opacity", "custom-trail-opacity", Category::Cosmetics},
    {"Rainbow Trail", "rgb-trail", Category::Cosmetics},
    {"Icon Unlock", "icon-unlock", Category::Cosmetics},
    {"No Death Effect", "no-death-effect", Category::Cosmetics},

    // PLAYER
    {"Noclip", "noclip", Category::Player},
    {"Instant Respawn", "instant-respawn", Category::Player},
    {"Auto Retry", "auto-retry", Category::Player},
    {"Auto Checkpoint", "auto-checkpoint", Category::Player},
    {"Start Position Helper", "start-position", Category::Player},
    {"Show Player Trajectory", "show-trajectory", Category::Player},

    // PERFORMANCE
    {"Level Progress Bar", "level-progress-bar", Category::Performance},
    {"Accurate Percentage", "accurate-percentage", Category::Performance},
    {"FPS Counter", "fps-counter", Category::Performance},
    {"TPS Counter", "tps-counter", Category::Performance},
    {"Show Attempts", "show-attempts", Category::Statistics},
    {"Level Timer", "level-timer", Category::Statistics},
    {"Show Level ID", "show-level-id", Category::Statistics},
    {"Show Object Count", "show-object-count", Category::Statistics},

    // HITBOXES
    {"Show Hitboxes", "show-hitboxes", Category::Hitboxes},
    {"Block Hitbox", "block-hitbox", Category::Hitboxes},
    {"Rotation Hitbox", "rotation-hitbox", Category::Hitboxes},
    {"Player Core Hitbox", "player-core-hitbox", Category::Hitboxes},
    {"Hitbox Trail", "hitbox-trail", Category::Hitboxes},

    // REPLAY
    {"TPS Bypass", "replay-tps-bypass", Category::Replay},
    {"Speedhack", "replay-speedhack", Category::Replay},
    {"Stepper", "replay-stepper", Category::Replay},
    {"Backstepper", "replay-backstepper", Category::Replay},
    {"Replay Browser", "replay-browser", Category::Replay},
    {"Save Replay", "save-replay", Category::Replay},
    {"Replay Loop", "replay-loop", Category::Replay},

    // RECORDER
    {"Lossless Replay Rendering", "lossless-render", Category::Recorder},

    // LEVEL ANALYSIS
    {"Pathfinder", "safe-path-finder", Category::Analysis},

    // VISUALS
    {"Disable Shaders", "disable-shaders", Category::Visuals},
    {"Camera Lock", "camera-lock", Category::Visuals},
    {"Show Layout", "show-layout", Category::Visuals},
    {"Hide Ground", "hide-ground", Category::Visuals},
    {"Hide Background", "hide-background", Category::Visuals},
    {"Hide Progress Bar", "hide-progress-bar", Category::Visuals},
    {"Hide Pause Button", "hide-pause-button", Category::Visuals},

    // EXISTING FEATURES
    {"No Effects", "no-effects", Category::Cosmetics},
    {"No Orb Rings", "no-orb-rings", Category::Cosmetics},
    {"Visual FPS", "visual-fps", Category::Performance, Kind::Number},
    {"Physics FPS", "physics-fps", Category::Performance, Kind::Number},
    {"TPS", "tps", Category::Performance, Kind::Number},
    {"Auto Practice Attempts", "auto-practice-attempts", Category::Automation},
    {"Auto Record Success", "auto-record-success", Category::Automation},
    {"Auto Save Replay", "auto-save-replay", Category::Automation},
    {"Auto Screenshot", "auto-screenshot-completion", Category::Automation},
    {"Auto Restart on Death", "auto-restart-death", Category::Automation},
    {"Frame Inspection", "frame-level-inspection", Category::Analysis},
    {"Route Visualization", "route-visualization", Category::Analysis},
    {"Inputs per Attempt", "inputs-per-attempt", Category::Statistics},
    {"Average CPS", "average-cps", Category::Statistics},
    {"Best Segment Time", "best-segment-time", Category::Statistics},
    {"Progress History", "progress-history", Category::Statistics},
    {"Session Comparison", "session-comparison", Category::Statistics},
    {"Completion Rate", "completion-rate", Category::Statistics},
};

// Existing working features only.
// New features stay marked Soon until their actual game hooks are implemented.
inline constexpr std::array<std::string_view, 47> READY = {
    "wave-trail",
    "no-effects",
    "no-orb-rings",
    "noclip",
    "show-hitboxes",
    "hitbox-trail",
    "slow-motion-replay",
    "frame-level-inspection",
    "rgb-trail",
    "auto-record-success",
    "auto-practice-attempts",
    "auto-restart-death",
    "inputs-per-attempt",
    "average-cps",
    "progress-history",
    "completion-rate",
    "camera-lock",
    "auto-screenshot-completion",
    "auto-save-replay",
    "route-visualization",
    "best-segment-time",
    "session-comparison",
    "classic-wave-trail",
    "no-wave-effects",
    "no-particles",
    "custom-trail-color",
    "custom-trail-opacity",
    "icon-unlock",
    "fps-counter",
    "level-progress-bar",
    "accurate-percentage",
    "instant-respawn",
    "auto-retry",
    "auto-checkpoint",
    "lossless-render",
    "show-attempts",
    "level-timer",
    "tps-counter",
    "show-level-id",
    "show-object-count",
    "show-layout",
    "hide-ground",
    "hide-background",
    "hide-progress-bar",
    "hide-pause-button",
    "no-death-effect",
    "replay-loop",
};

inline bool isReady(Feature const& feature) {
    return std::find(
        READY.begin(),
        READY.end(),
        feature.setting
    ) != READY.end();
}

} // namespace zepyro
