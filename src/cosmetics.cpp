
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace ZepyroCosmetics {

    bool waveTrailEnabled() {
        return Mod::get()->getSettingValue<bool>(
            "wave-trail"
        );
    }

    bool noEffectsEnabled() {
        return Mod::get()->getSettingValue<bool>(
            "no-effects"
        );
    }

    bool noOrbRingsEnabled() {
        return Mod::get()->getSettingValue<bool>(
            "no-orb-rings"
        );
    }

    bool hitboxTrailEnabled() {
        return Mod::get()->getSettingValue<bool>(
            "hitbox-trail"
        );
    }

}
