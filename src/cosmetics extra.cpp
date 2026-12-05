// Cosmetic toggles: Classic Wave Trail, No Wave Effects, No Particles,
// Custom Trail Color, Custom Trail Opacity and Icon Unlock.
//
// Kept in its own file so any one of them is easy to remove if needed.
#include <Geode/Geode.hpp>
#include <Geode/binding/HardStreak.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <cstdint>

using namespace geode::prelude;

namespace {
    bool enabled(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    // Templates on purpose: if a member is missing in some SDK version the
    // line is skipped instead of breaking the build.
    template <class Node>
    void setNodeOpacity(Node* node, uint8_t opacity) {
        if constexpr (requires { node->setOpacity(opacity); }) {
            if (node) node->setOpacity(opacity);
        }
    }

    template <class Streak>
    void makeSolid(Streak* streak) {
        if constexpr (requires { streak->m_isSolid; }) {
            streak->m_isSolid = true;
        }
    }
}

// "Classic Wave Trail": a flat, solid wave line that does not pulse
// "No Wave Effects": hides the wave trail completely
class $modify(ZgdWaveLook, HardStreak) {
    struct Fields {
        bool hidden = false;
    };

    void updateStroke(float dt) {
        auto fields = m_fields.self();

        if (enabled("no-wave-effects")) {
            this->setVisible(false);
            fields->hidden = true;
        }
        else if (fields->hidden) {
            this->setVisible(true);
            fields->hidden = false;
        }

        if (enabled("classic-wave-trail")) {
            m_pulseSize = 1.f;
            makeSolid(this);
        }

        HardStreak::updateStroke(dt);
    }
};

// "Custom Trail Color" and "Custom Trail Opacity": colors and opacity are
// set in the mod settings (gear button in the menu). Rainbow Trail wins
// over Custom Trail Color when both are on.
class $modify(ZgdTrailLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        bool useColor = enabled("custom-trail-color") && !enabled("rgb-trail");
        bool useOpacity = enabled("custom-trail-opacity");
        if (!useColor && !useOpacity) return;

        auto first = Mod::get()->getSettingValue<ccColor3B>("trail-color-p1");
        auto second = Mod::get()->getSettingValue<ccColor3B>("trail-color-p2");
        auto percent = std::clamp<int64_t>(Mod::get()->getSettingValue<int64_t>("trail-opacity"), 0, 100);
        auto opacity = static_cast<uint8_t>(percent * 255 / 100);

        int index = 0;
        for (auto player : {m_player1, m_player2}) {
            auto color = index++ == 0 ? first : second;
            if (!player) continue;

            if (useColor) {
                if (player->m_regularTrail) player->m_regularTrail->tintWithColor(color);
                if (player->m_waveTrail) player->m_waveTrail->setColor(color);
            }
            if (useOpacity) {
                setNodeOpacity(player->m_regularTrail, opacity);
                setNodeOpacity(player->m_waveTrail, opacity);
            }
        }
    }
};

// "No Particles": particle systems are not drawn while a level is open
class $modify(ZgdNoParticles, CCParticleSystemQuad) {
    void draw() {
        if (enabled("no-particles") && PlayLayer::get()) return;
        CCParticleSystemQuad::draw();
    }
};

// "Icon Unlock": every icon and color shows as unlocked on this device
class $modify(ZgdIconUnlock, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        return enabled("icon-unlock") || GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        return enabled("icon-unlock") || GameManager::isColorUnlocked(id, type);
    }
};
