
#include <Geode/Geode.hpp>
#include <cstdint>

using namespace geode::prelude;

namespace ZepyroPerformance {

    int64_t getVisualFPS() {
        return Mod::get()->getSettingValue<int64_t>(
            "visual-fps"
        );
    }

    int64_t getPhysicsFPS() {
        return Mod::get()->getSettingValue<int64_t>(
            "physics-fps"
        );
    }

    int64_t getTPS() {
        return Mod::get()->getSettingValue<int64_t>(
            "tps"
        );
    }

    bool validConfiguration() {
        return getVisualFPS() > 0 &&
               getPhysicsFPS() > 0 &&
               getTPS() > 0;
    }

}
