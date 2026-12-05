// On-screen info (bottom-left): attempts, level timer, FPS, TPS, level ID and
// object count. Each line has its own toggle.
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <string>

using namespace geode::prelude;

namespace {
    bool enabled(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }
}

class $modify(ZgdOverlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* label = nullptr;
        int attempts = 0;
        float levelTime = 0.f;
        float fps = 0.f;
        float tps = 0.f;
        float window = 0.f;
        int windowStart = 0;
    };

    void resetLevel() {
        PlayLayer::resetLevel();

        auto fields = m_fields.self();
        int progress = static_cast<int>(m_gameState.m_currentProgress);

        // A checkpoint respawn is not a new attempt
        if (progress == 0) {
            fields->attempts++;
            fields->levelTime = 0.f;
        }
        fields->window = 0.f;
        fields->windowStart = progress;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        this->updateOverlay(dt);
    }

    void updateOverlay(float dt) {
        auto fields = m_fields.self();

        if (dt > 0.f) {
            float now = 1.f / dt;
            fields->fps = fields->fps <= 0.f ? now : fields->fps * .9f + now * .1f;
        }
        if (m_player1 && !m_player1->m_isDead) fields->levelTime += dt;

        // Physics ticks per real second, measured over half a second
        fields->window += dt;
        if (fields->window >= .5f) {
            int progress = static_cast<int>(m_gameState.m_currentProgress);
            fields->tps = progress >= fields->windowStart
                ? static_cast<float>(progress - fields->windowStart) / fields->window
                : 0.f;
            fields->windowStart = progress;
            fields->window = 0.f;
        }

        std::string text;
        if (enabled("show-attempts"))
            text += fmt::format("Attempt {}\n", fields->attempts);
        if (enabled("level-timer")) {
            int minutes = static_cast<int>(fields->levelTime) / 60;
            float seconds = fields->levelTime - static_cast<float>(minutes * 60);
            text += fmt::format("Time {}:{:05.2f}\n", minutes, seconds);
        }
        if (enabled("fps-counter"))
            text += fmt::format("FPS {:.0f}\n", fields->fps);
        if (enabled("tps-counter"))
            text += fmt::format("TPS {:.0f}\n", fields->tps);
        if (enabled("show-level-id") && m_level)
            text += fmt::format("ID {}\n", m_level->m_levelID.value());
        if (enabled("show-object-count") && m_level)
            text += fmt::format("Objects {}\n", m_level->m_objectCount.value());

        if (!fields->label) {
            if (text.empty()) return;
            fields->label = CCLabelBMFont::create("", "bigFont.fnt");
            fields->label->setAnchorPoint({0.f, 0.f});
            fields->label->setScale(.3f);
            fields->label->setOpacity(170);
            fields->label->setPosition({5.f, 5.f});
            this->addChild(fields->label, 1000);
        }
        fields->label->setString(text.c_str());
    }
};
