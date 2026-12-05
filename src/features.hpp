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
    {"2.1 Wave Trail", "wave-trail", Category::Cosmetics},
    {"No Effects", "no-effects", Category::Cosmetics},
    {"No Orb Rings", "no-orb-rings", Category::Cosmetics},

    {"Noclip", "noclip", Category::Player},
    {"Start Position", "start-position", Category::Player},

    {"Visual FPS", "visual-fps", Category::Performance, Kind::Number},
    {"Physics FPS", "physics-fps", Category::Performance, Kind::Number},
    {"TPS", "tps", Category::Performance, Kind::Number},

    {"Show Hitboxes", "show-hitboxes", Category::Hitboxes},
    {"Hitbox Trail", "hitbox-trail", Category::Hitboxes},



    {"Dual Player Control", "dual-player-control", Category::AdvPlayer},
    {"Independent P1/P2 Settings", "independent-player-settings", Category::AdvPlayer},
    {"Custom Hitbox Size", "custom-hitbox-size", Category::AdvPlayer},
    {"Player Position Lock", "player-position-lock", Category::AdvPlayer},
    {"Player Teleport", "player-teleport", Category::AdvPlayer},
    {"Custom Jump Height", "custom-jump-height", Category::AdvPlayer},
    {"Custom Dash Distance", "custom-dash-distance", Category::AdvPlayer},

    {"Slow-motion Replay", "slow-motion-replay", Category::AdvReplay},
    {"Reverse Replay", "reverse-replay", Category::AdvReplay},
    {"Replay Ghost", "replay-ghost", Category::AdvReplay},
    {"Ghost Comparison", "ghost-comparison", Category::AdvReplay},
    {"Input Heatmap", "input-heatmap", Category::AdvReplay},
    {"Replay Bookmarks", "replay-bookmarks", Category::AdvReplay},
    {"Auto Best Replay", "auto-best-replay", Category::AdvReplay},

    {"Difficulty Analyzer", "difficulty-analyzer", Category::Analysis},
    {"Frame Inspection", "frame-level-inspection", Category::Analysis},
    {"Object Inspector", "object-selection-inspector", Category::Analysis},
    {"Trigger History", "trigger-history", Category::Analysis},
    {"Collision Prediction", "collision-prediction", Category::Analysis},
    {"Route Visualization", "route-visualization", Category::Analysis},
    {"Safe Path Finder", "safe-path-finder", Category::Analysis},

    {"Camera Zoom", "custom-camera-zoom", Category::Visuals},
    {"Camera Position", "camera-position-control", Category::Visuals},
    {"Camera Lock", "camera-lock", Category::Visuals},
    {"Custom Player Colors", "custom-player-colors", Category::Visuals},
    {"RGB Trail", "rgb-trail", Category::Visuals},
    {"Custom Death Screen", "custom-death-screen", Category::Visuals},
    {"Custom Pause Screen", "custom-pause-screen", Category::Visuals},
    {"Visual Presets", "visual-presets", Category::Visuals},

    {"Auto Practice Attempts", "auto-practice-attempts", Category::Automation},
    {"Auto Record Success", "auto-record-success", Category::Automation},
    {"Auto Save Replay", "auto-save-replay", Category::Automation},
    {"Auto Screenshot", "auto-screenshot-completion", Category::Automation},
    {"Auto Restart on Death", "auto-restart-death", Category::Automation},
    {"Scheduled Rendering", "scheduled-rendering", Category::Automation},

    {"Accuracy Calculator", "accuracy-calculator", Category::Statistics},
    {"Inputs per Attempt", "inputs-per-attempt", Category::Statistics},
    {"Average CPS", "average-cps", Category::Statistics},
    {"Best Segment Time", "best-segment-time", Category::Statistics},
    {"Progress History", "progress-history", Category::Statistics},
    {"Session Comparison", "session-comparison", Category::Statistics},
    {"Completion Rate", "completion-rate", Category::Statistics},
};

// Only these have game code behind them; the rest show as "Soon"
inline constexpr std::array<std::string_view, 22> READY = {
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
};

inline bool isReady(Feature const& feature) {
    return std::find(READY.begin(), READY.end(), feature.setting) != READY.end();
}

} // namespace zepyro
