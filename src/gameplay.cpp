// Game hooks behind the menu toggles
#include "zgd.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/HardStreak.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/HardStreak.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/RingObject.hpp>

#include <algorithm>
#include <cmath>
#include <deque>
#include <string>

using namespace geode::prelude;

namespace {
    bool enabled(char const* key) {
        return Mod::get()->getSettingValue<bool>(key);
    }

    // Session statistics (reset when the game restarts)
    int s_attempts = 0;
    int s_completions = 0;
    std::deque<int> s_history;

    ccColor3B rainbow(float time) {
        auto channel = [time](float offset) {
            return static_cast<GLubyte>(127.5f + 127.5f * std::sin(time * 3.f + offset));
        };
        return {channel(0.f), channel(2.094f), channel(4.188f)};
    }

    void outline(CCDrawNode* node, CCRect const& rect) {
        ccColor4F color = {1.f, .85f, 0.f, .6f};
        CCPoint a = {rect.getMinX(), rect.getMinY()};
        CCPoint b = {rect.getMaxX(), rect.getMinY()};
        CCPoint c = {rect.getMaxX(), rect.getMaxY()};
        CCPoint d = {rect.getMinX(), rect.getMaxY()};
        node->drawSegment(a, b, .25f, color);
        node->drawSegment(b, c, .25f, color);
        node->drawSegment(c, d, .25f, color);
        node->drawSegment(d, a, .25f, color);
    }
}

class $modify(ZgdPlayLayer, PlayLayer) {
    struct Fields {
        CCLabelBMFont* hud = nullptr;
        CCDrawNode* trail = nullptr;
        int trailPoints = 0;
        int inputs = 0;
        std::deque<double> presses; // times of recent presses, for CPS
        bool cheated = false;
        bool dead = false;
        bool hitboxesOn = false;
        float time = 0.f;
    };

    void setupHasCompleted() {
        PlayLayer::setupHasCompleted();

        if (enabled("auto-practice-attempts")) {
            queueInMainThread([self = Ref(this)] {
                if (PlayLayer::get() == self.data() && !self->m_isPracticeMode)
                    self->togglePracticeMode(true);
            });
        }

        // "Auto Record Successful Runs": record quietly, saved on completion
        if (enabled("auto-record-success") && zgd::bot::mode() == zgd::bot::Mode::Idle) {
            queueInMainThread([self = Ref(this)] {
                if (PlayLayer::get() == self.data() && zgd::bot::mode() == zgd::bot::Mode::Idle) {
                    zgd::bot::recordSuccessOnly();
                }
            });
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();

        auto fields = m_fields.self();
        fields->inputs = 0;
        fields->presses.clear();
        fields->dead = false;
        fields->trailPoints = 0;
        if (fields->trail) fields->trail->clear();

        // A checkpoint respawn keeps the attempt marked as assisted
        if (m_gameState.m_currentProgress == 0) fields->cheated = false;
        s_attempts++;
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        // The game's anticheat spike must still work normally
        bool anticheat = object == m_anticheatSpike;

        if (!anticheat && enabled("noclip")) {
            m_fields->cheated = true;
            return;
        }

        bool testMode = m_isTestMode;
        if (m_fields->cheated) m_isTestMode = true; // don't save progress
        PlayLayer::destroyPlayer(player, object);
        m_isTestMode = testMode;

        auto fields = m_fields.self();
        if (anticheat || fields->dead || !m_player1 || !m_player1->m_isDead) return;
        fields->dead = true;

        s_history.push_back(static_cast<int>(this->getCurrentPercent()));
        if (s_history.size() > 5) s_history.pop_front();

        if (enabled("auto-restart-death")) {
            queueInMainThread([self = Ref(this)] {
                if (PlayLayer::get() == self.data() && self->m_player1->m_isDead)
                    self->resetLevel();
            });
        }
    }

    void levelComplete() {
        bool testMode = m_isTestMode;
        if (m_fields->cheated) m_isTestMode = true; // don't save the completion
        else if (!m_isPracticeMode && !testMode) s_completions++;
        PlayLayer::levelComplete();
        m_isTestMode = testMode;

        zgd::video::levelCompleted();
    }

    void onQuit() {
        zgd::video::levelClosed();
        PlayLayer::onQuit();
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto fields = m_fields.self();
        fields->time += dt;

        if (zgd::bot::mode() == zgd::bot::Mode::Playing && !zgd::bot::waiting())
            fields->cheated = true;

        this->updateHitboxes();
        this->updateTrail();
        this->updateColors();
        this->updateHud();
    }

    void updateHitboxes() {
        if (!m_debugDrawNode) return;

        if (enabled("show-hitboxes")) {
            m_isDebugDrawEnabled = true;
            this->updateDebugDraw();
            m_debugDrawNode->setVisible(true);
            m_fields->hitboxesOn = true;
        }
        else if (m_fields->hitboxesOn) {
            m_isDebugDrawEnabled = false;
            m_debugDrawNode->clear();
            m_debugDrawNode->setVisible(false);
            m_fields->hitboxesOn = false;
        }
    }

    void updateTrail() {
        auto fields = m_fields.self();

        if (!enabled("hitbox-trail")) {
            if (fields->trail) fields->trail->clear();
            fields->trailPoints = 0;
            return;
        }
        if (!m_player1 || m_player1->m_isDead || !m_objectLayer) return;

        if (!fields->trail) {
            fields->trail = CCDrawNode::create();
            m_objectLayer->addChild(fields->trail, 1000);
        }
        // Keep the node from growing without limit on long levels
        if (fields->trailPoints++ > 1500) {
            fields->trail->clear();
            fields->trailPoints = 0;
        }

        outline(fields->trail, m_player1->getObjectRect());
        if (m_gameState.m_isDualMode && m_player2)
            outline(fields->trail, m_player2->getObjectRect());
    }

    void updateColors() {
        if (!enabled("rgb-trail")) return;

        auto color = rainbow(m_fields->time);
        for (auto player : {m_player1, m_player2}) {
            if (!player) continue;
            if (player->m_regularTrail) player->m_regularTrail->tintWithColor(color);
            if (player->m_waveTrail) player->m_waveTrail->setColor(color);
        }
    }

    void updateHud() {
        auto fields = m_fields.self();
        std::string text;

        if (enabled("inputs-per-attempt"))
            text += fmt::format("Inputs: {}\n", fields->inputs);
        if (enabled("average-cps")) {
            while (!fields->presses.empty() && fields->presses.front() < fields->time - 1.f)
                fields->presses.pop_front();
            text += fmt::format("CPS: {}\n", fields->presses.size());
        }
        if (enabled("completion-rate"))
            text += fmt::format("Completed: {}/{}\n", s_completions, s_attempts);
        if (enabled("progress-history") && !s_history.empty()) {
            text += "Last:";
            for (int percent : s_history) text += fmt::format(" {}%", percent);
            text += "\n";
        }
        if (enabled("frame-level-inspection"))
            text += fmt::format("Tick: {}\n", m_gameState.m_currentProgress);

        // Never let an assisted attempt look like a normal one
        if (fields->cheated) text += "ASSISTED\n";

        if (!fields->hud) {
            if (text.empty()) return;
            auto winSize = CCDirector::get()->getWinSize();
            fields->hud = CCLabelBMFont::create("", "bigFont.fnt");
            fields->hud->setAnchorPoint({0.f, 1.f});
            fields->hud->setScale(.3f);
            fields->hud->setOpacity(170);
            fields->hud->setPosition({5.f, winSize.height - 45.f});
            this->addChild(fields->hud, 1000);
        }
        fields->hud->setString(text.c_str());
    }

    void countPress() {
        auto fields = m_fields.self();
        fields->inputs++;
        fields->presses.push_back(fields->time);
    }
};

class $modify(ZgdInputLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);

        auto layer = PlayLayer::get();
        if (down && button == 1 && layer && static_cast<GJBaseGameLayer*>(layer) == this)
            static_cast<ZgdPlayLayer*>(layer)->countPress();
    }
};

class $modify(ZgdPlayerObject, PlayerObject) {
    // "No Effects"
    void spawnCircle() {
        if (!enabled("no-effects")) PlayerObject::spawnCircle();
    }
    void spawnDualCircle() {
        if (!enabled("no-effects")) PlayerObject::spawnDualCircle();
    }
    void spawnScaleCircle() {
        if (!enabled("no-effects")) PlayerObject::spawnScaleCircle();
    }
    void spawnPortalCircle(ccColor3B color, float startRadius) {
        if (!enabled("no-effects")) PlayerObject::spawnPortalCircle(color, startRadius);
    }
    void playSpawnEffect() {
        if (!enabled("no-effects")) PlayerObject::playSpawnEffect();
    }
};

class $modify(ZgdRingObject, RingObject) {
    void spawnCircle() {
        if (!enabled("no-orb-rings")) RingObject::spawnCircle();
    }
};

// "2.1 Wave Trail": a wave trail that doesn't pulse with the music
class $modify(ZgdHardStreak, HardStreak) {
    void updateStroke(float dt) {
        if (enabled("wave-trail")) m_pulseSize = 1.f;
        HardStreak::updateStroke(dt);
    }
};
