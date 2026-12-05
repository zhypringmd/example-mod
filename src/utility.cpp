// Quality of life: Instant Respawn, Auto Retry, Auto Checkpoint, Replay Loop,
// and the keybinds for Quick Restart, Quick Exit, Copy Level ID and Copy
// Level Name.
#include "zgd.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/EndLevelLayer.hpp>
#include <Geode/binding/PauseLayer.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <string>

using namespace geode::prelude;

namespace {
    bool enabled(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    bool s_wasPlaying = false; // a macro was playing on the last frame
    float s_loopTimer = 0.f;   // seconds until the replay restarts

    template <class Layer>
    void placeCheckpoint(Layer* layer) {
        if constexpr (requires { layer->markCheckpoint(); }) {
            layer->markCheckpoint();
        }
        else if constexpr (requires { layer->storeCheckpoint(layer->createCheckpoint()); }) {
            layer->storeCheckpoint(layer->createCheckpoint());
        }
    }

    void restartReplay() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!PlayLayer::get() || !scene) return;

        // Close the end screen, then play the selected macro again
        if (auto end = scene->getChildByType<EndLevelLayer>(0))
            end->removeFromParentAndCleanup(true);
        zgd::bot::play();
    }

    void quickExit() {
        auto layer = PlayLayer::get();
        auto scene = CCDirector::get()->getRunningScene();
        if (!layer || !scene) return;

        if (auto pause = scene->getChildByType<PauseLayer>(0)) {
            pause->onQuit(nullptr);
            return;
        }

        // Open the pause menu first, then press its Exit button next frame
        layer->pauseGame(false);
        queueInMainThread([] {
            auto current = CCDirector::get()->getRunningScene();
            if (!current) return;
            if (auto pause = current->getChildByType<PauseLayer>(0)) pause->onQuit(nullptr);
        });
    }

    void copyToClipboard(std::string const& text, char const* what) {
        utils::clipboard::write(text);
        Notification::create(fmt::format("Copied {}", what), NotificationIcon::Success)->show();
    }
}

class $modify(ZgdUtilityLayer, PlayLayer) {
    struct Fields {
        float checkpointTimer = 0.f;
        float deadTime = 0.f;
        bool respawnQueued = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        s_wasPlaying = zgd::bot::mode() == zgd::bot::Mode::Playing && !zgd::bot::waiting();

        auto fields = m_fields.self();
        bool alive = m_player1 && !m_player1->m_isDead;

        // "Auto Checkpoint": practice mode only, every few seconds while alive
        if (enabled("auto-checkpoint") && m_isPracticeMode && alive) {
            fields->checkpointTimer += dt;
            auto interval = static_cast<float>(Mod::get()->getSettingValue<int64_t>("auto-checkpoint-seconds"));
            if (fields->checkpointTimer >= std::max(interval, 1.f)) {
                fields->checkpointTimer = 0.f;
                placeCheckpoint(this);
            }
        }
        else {
            fields->checkpointTimer = 0.f;
        }

        // "Instant Respawn" restarts right away, "Auto Retry" after a second
        if (alive) {
            fields->deadTime = 0.f;
            fields->respawnQueued = false;
        }
        else if (m_player1 && !fields->respawnQueued) {
            fields->deadTime += dt;
            bool instant = enabled("instant-respawn");
            bool retry = enabled("auto-retry") && fields->deadTime >= 1.f;

            if (instant || retry) {
                fields->respawnQueued = true;
                queueInMainThread([self = Ref(this)] {
                    if (PlayLayer::get() == self.data() && self->m_player1 && self->m_player1->m_isDead)
                        self->resetLevel();
                });
            }
        }
    }

    void levelComplete() {
        PlayLayer::levelComplete();

        // "Replay Loop": when a macro finishes playing, start it again
        if (enabled("replay-loop") && s_wasPlaying) s_loopTimer = 2.f;
    }

    void onQuit() {
        s_loopTimer = 0.f;
        PlayLayer::onQuit();
    }
};

class $modify(ZgdLoopScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);

        if (s_loopTimer > 0.f) {
            s_loopTimer -= dt;
            if (s_loopTimer <= 0.f) {
                s_loopTimer = 0.f;
                restartReplay();
            }
        }
    }
};

$on_mod(Loaded) {
    listenForKeybindSettingPresses("quick-restart-key", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) zgd::restartLevel();
    });
    listenForKeybindSettingPresses("quick-exit-key", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat) quickExit();
    });
    listenForKeybindSettingPresses("copy-level-id-key", [](Keybind const&, bool down, bool repeat, double) {
        auto layer = PlayLayer::get();
        if (down && !repeat && layer && layer->m_level)
            copyToClipboard(std::to_string(layer->m_level->m_levelID.value()), "level ID");
    });
    listenForKeybindSettingPresses("copy-level-name-key", [](Keybind const&, bool down, bool repeat, double) {
        auto layer = PlayLayer::get();
        if (down && !repeat && layer && layer->m_level)
            copyToClipboard(std::string(layer->m_level->m_levelName), "level name");
    });
}
