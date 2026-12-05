
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace ZepyroGameplay {

    bool noclipEnabled() {
        return Mod::get()->getSettingValue<bool>("noclip");
    }

    bool startPositionEnabled() {
        return Mod::get()->getSettingValue<bool>("start-position");
    }

    bool showHitboxesEnabled() {
        return Mod::get()->getSettingValue<bool>("show-hitboxes");
    }

    bool dualPlayerEnabled() {
        return Mod::get()->getSettingValue<bool>("dual-player-control");
    }

    bool positionLockEnabled() {
        return Mod::get()->getSettingValue<bool>("player-position-lock");
    }

    bool autoRestartEnabled() {
        return Mod::get()->getSettingValue<bool>("auto-restart-death");
    }

}
