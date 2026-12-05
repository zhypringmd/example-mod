// Hide Ground / Background / Progress Bar / Pause Button, Level Progress Bar,
// Accurate Percentage and No Death Effect.
#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>

#include <algorithm>

using namespace geode::prelude;

namespace {
    bool enabled(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    // These helpers are templates on purpose: if a game member is missing in
    // some SDK version, the matching line is skipped instead of breaking the build.
    template <class Layer>
    void setGroundHidden(Layer* layer, bool hide) {
        if constexpr (requires { layer->m_groundLayer; }) {
            if (layer->m_groundLayer) layer->m_groundLayer->setVisible(!hide);
        }
        if constexpr (requires { layer->m_groundLayer2; }) {
            if (layer->m_groundLayer2) layer->m_groundLayer2->setVisible(!hide);
        }
    }

    template <class Layer>
    void setBackgroundHidden(Layer* layer, bool hide) {
        if constexpr (requires { layer->m_background; }) {
            if (layer->m_background) layer->m_background->setVisible(!hide);
        }
    }

    template <class Layer>
    void setProgressVisible(Layer* layer, bool visible) {
        if constexpr (requires { layer->m_progressBar; }) {
            if (layer->m_progressBar) layer->m_progressBar->setVisible(visible);
        }
        if constexpr (requires { layer->m_percentageLabel; }) {
            if (layer->m_percentageLabel) layer->m_percentageLabel->setVisible(visible);
        }
    }

    template <class Layer>
    void setPauseHidden(Layer* layer, bool hide) {
        if constexpr (requires { layer->m_uiLayer->m_pauseBtn; }) {
            if (layer->m_uiLayer && layer->m_uiLayer->m_pauseBtn)
                layer->m_uiLayer->m_pauseBtn->setVisible(!hide);
        }
    }

    template <class Layer>
    void setPercentageText(Layer* layer, float percent) {
        if constexpr (requires { layer->m_percentageLabel->setString("0"); }) {
            if (layer->m_percentageLabel)
                layer->m_percentageLabel->setString(fmt::format("{:.2f}%", percent).c_str());
        }
    }
}

class $modify(ZgdVisualsLayer, PlayLayer) {
    struct Fields {
        bool hidGround = false;
        bool hidBackground = false;
        bool hidProgress = false;
        bool hidPause = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto fields = m_fields.self();

        // Applied every frame while on (the game may re-show things), and once
        // more when switched off so everything comes back
        bool ground = enabled("hide-ground");
        if (ground || fields->hidGround) setGroundHidden(this, ground);
        fields->hidGround = ground;

        bool background = enabled("hide-background");
        if (background || fields->hidBackground) setBackgroundHidden(this, background);
        fields->hidBackground = background;

        bool pause = enabled("hide-pause-button");
        if (pause || fields->hidPause) setPauseHidden(this, pause);
        fields->hidPause = pause;

        // Hide Progress Bar wins over Level Progress Bar
        bool hideProgress = enabled("hide-progress-bar");
        if (hideProgress) {
            setProgressVisible(this, false);
        }
        else if (enabled("level-progress-bar")) {
            setProgressVisible(this, true);
        }
        else if (fields->hidProgress) {
            setProgressVisible(this, true);
        }
        fields->hidProgress = hideProgress;

        // "Accurate Percentage": two decimals instead of a whole number
        if (enabled("accurate-percentage")) {
            float percent = std::clamp(this->getCurrentPercent(), 0.f, 100.f);
            setPercentageText(this, percent);
        }
    }
};

// "No Death Effect"
class $modify(ZgdDeathEffectPlayer, PlayerObject) {
    void playDeathEffect() {
        if (!enabled("no-death-effect")) PlayerObject::playDeathEffect();
    }
};
