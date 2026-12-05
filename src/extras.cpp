// Extra toggles: Camera Lock, Auto Screenshot on Completion, Auto Save Replay,
// Route Visualization, Best Segment Time and Session Comparison.
//
// Kept in its own file so any one of them is easy to remove if needed.
#include "zgd.hpp"

#include <Geode/Geode.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <string>

using namespace geode::prelude;

namespace {
    bool enabled(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    // Session results (reset when the game restarts)
    float s_bestSeconds = 0.f;
    int s_bestPercent = 0;
    int s_lastPercent = -1;

    // Seconds until the completion screenshot is taken (0 = none pending)
    float s_shotTimer = 0.f;

    void takeScreenshot() {
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene) return;

        auto size = CCDirector::get()->getWinSizeInPixels();
        auto texture = CCRenderTexture::create(
            static_cast<int>(size.width), static_cast<int>(size.height)
        );
        if (!texture) return;

        texture->begin();
        scene->visit();
        texture->end();

        auto image = texture->newCCImage(true);
        if (!image) return;

        auto dir = Mod::get()->getSaveDir() / "screenshots";
        (void) file::createDirectoryAll(dir);

        auto seconds = std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count();
        auto path = dir / fmt::format("zgd_{}.png", seconds);

        bool saved = image->saveToFile(path.string().c_str(), true);
        image->release();

        Notification::create(
            saved ? "Screenshot saved" : "Could not save the screenshot",
            saved ? NotificationIcon::Success : NotificationIcon::Error
        )->show();
    }
}

// "Camera Lock": the camera stops following the player during an attempt
class $modify(ZgdCameraLayer, GJBaseGameLayer) {
    void updateCamera(float dt) {
        auto playLayer = PlayLayer::get();
        bool inLevel = playLayer && static_cast<GJBaseGameLayer*>(playLayer) == this;

        // Still update at the very start so every attempt begins in the right place
        if (inLevel && enabled("camera-lock") && m_gameState.m_currentProgress > 0) return;
        GJBaseGameLayer::updateCamera(dt);
    }
};

class $modify(ZgdExtrasPlayLayer, PlayLayer) {
    struct Fields {
        CCDrawNode* route = nullptr;
        CCPoint lastPoint = {0.f, 0.f};
        bool hasLastPoint = false;
        int routePoints = 0;

        CCLabelBMFont* hud = nullptr;
        float attemptTime = 0.f;
        bool attemptEnded = false;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        // "Auto Save Replay": record every attempt, saved when the level is left
        if (enabled("auto-save-replay") && !enabled("auto-record-success")) {
            queueInMainThread([self = Ref(this)] {
                if (PlayLayer::get() == self.data() && zgd::bot::mode() == zgd::bot::Mode::Idle)
                    zgd::bot::record();
            });
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        auto fields = m_fields.self();
        fields->attemptTime = 0.f;
        fields->attemptEnded = false;
        fields->hasLastPoint = false;
        fields->routePoints = 0;
        if (fields->route) fields->route->clear();
    }

    void levelComplete() {
        PlayLayer::levelComplete();

        // Wait a moment so the end screen is visible in the picture
        if (enabled("auto-screenshot-completion")) s_shotTimer = 1.5f;
    }

    void onQuit() {
        s_shotTimer = 0.f;
        PlayLayer::onQuit();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        this->updateRoute();
        this->updateResults(dt);
    }

    // "Route Visualization": draws the path the player has taken this attempt
    void updateRoute() {
        auto fields = m_fields.self();

        if (!enabled("route-visualization") || !m_player1 || !m_objectLayer) {
            if (fields->route) fields->route->clear();
            fields->hasLastPoint = false;
            fields->routePoints = 0;
            return;
        }
        // Keep the route on screen after a death; the next attempt clears it
        if (m_player1->m_isDead) return;

        if (!fields->route) {
            fields->route = CCDrawNode::create();
            m_objectLayer->addChild(fields->route, 1000);
        }

        auto position = m_player1->getPosition();
        if (fields->hasLastPoint) {
            ccColor4F color = {0.f, 1.f, .5f, .8f};
            fields->route->drawSegment(fields->lastPoint, position, .6f, color);
        }
        fields->lastPoint = position;
        fields->hasLastPoint = true;

        // Keep the node from growing without limit on long levels
        if (++fields->routePoints > 3000) {
            fields->route->clear();
            fields->routePoints = 0;
            fields->hasLastPoint = false;
        }
    }

    // "Best Segment Time" and "Session Comparison"
    void updateResults(float dt) {
        auto fields = m_fields.self();
        if (!m_player1) return;

        int percent = static_cast<int>(this->getCurrentPercent());

        if (m_player1->m_isDead) {
            if (!fields->attemptEnded) {
                fields->attemptEnded = true;
                s_bestSeconds = std::max(s_bestSeconds, fields->attemptTime);
                s_bestPercent = std::max(s_bestPercent, percent);
                s_lastPercent = percent;
            }
        }
        else if (!fields->attemptEnded) {
            fields->attemptTime += dt;
        }

        std::string text;
        if (enabled("best-segment-time"))
            text += fmt::format("Best time: {:.1f}s\n", std::max(s_bestSeconds, fields->attemptTime));
        if (enabled("session-comparison")) {
            text += fmt::format("Now: {}%\n", percent);
            if (s_lastPercent >= 0) text += fmt::format("Last: {}%\n", s_lastPercent);
            text += fmt::format("Best: {}%\n", std::max(s_bestPercent, percent));
        }

        if (!fields->hud) {
            if (text.empty()) return;
            auto winSize = CCDirector::get()->getWinSize();
            fields->hud = CCLabelBMFont::create("", "bigFont.fnt");
            fields->hud->setAnchorPoint({1.f, 1.f});
            fields->hud->setScale(.3f);
            fields->hud->setOpacity(170);
            fields->hud->setPosition({winSize.width - 5.f, winSize.height - 45.f});
            this->addChild(fields->hud, 1000);
        }
        fields->hud->setString(text.c_str());
    }
};

// Counts down to the completion screenshot
class $modify(ZgdShotScheduler, CCScheduler) {
    void update(float dt) {
        CCScheduler::update(dt);

        if (s_shotTimer > 0.f) {
            s_shotTimer -= dt;
            if (s_shotTimer <= 0.f) {
                s_shotTimer = 0.f;
                takeScreenshot();
            }
        }
    }
};
