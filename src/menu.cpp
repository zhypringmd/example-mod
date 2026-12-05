
#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace {

struct Feature {
    const char* name;
    const char* setting;
    int category;
};

// These are settings that currently exist in your mod.json.
static Feature features[] = {
    {"2.1 Wave Trail", "wave-trail", 0},
    {"No Effects", "no-effects", 0},
    {"No Orb Rings", "no-orb-rings", 0},

    {"Noclip", "noclip", 1},
    {"Start Position", "start-position", 1},

    {"Show Hitboxes", "show-hitboxes", 3},
    {"Hitbox Trail", "hitbox-trail", 3},

    {"Replay Bot", "replay-bot", 4},

    {"Internal Recorder", "internal-recorder", 5},
    {"Internal Renderer", "internal-renderer", 5},

    {"Dual Player Control", "dual-player-control", 15},
    {"Independent Player Settings", "independent-player-settings", 15},
    {"Custom Hitbox Size", "custom-hitbox-size", 15},
    {"Player Position Lock", "player-position-lock", 15},
    {"Player Teleport", "player-teleport", 15},
    {"Custom Jump Height", "custom-jump-height", 15},
    {"Custom Dash Distance", "custom-dash-distance", 15},

    {"Slow-motion Replay", "slow-motion-replay", 16},
    {"Reverse Replay", "reverse-replay", 16},
    {"Replay Ghost", "replay-ghost", 16},
    {"Ghost Comparison", "ghost-comparison", 16},
    {"Input Heatmap", "input-heatmap", 16},
    {"Replay Bookmarks", "replay-bookmarks", 16},
    {"Auto Best Replay", "auto-best-replay", 16},

    {"Difficulty Analyzer", "difficulty-analyzer", 17},
    {"Frame Inspection", "frame-level-inspection", 17},
    {"Object Inspector", "object-selection-inspector", 17},
    {"Trigger History", "trigger-history", 17},
    {"Collision Prediction", "collision-prediction", 17},
    {"Route Visualization", "route-visualization", 17},
    {"Safe Path Finder", "safe-path-finder", 17},

    {"Camera Zoom", "custom-camera-zoom", 18},
    {"Camera Position", "camera-position-control", 18},
    {"Camera Lock", "camera-lock", 18},
    {"Custom Player Colors", "custom-player-colors", 18},
    {"RGB Trail", "rgb-trail", 18},
    {"Custom Death Screen", "custom-death-screen", 18},
    {"Custom Pause Screen", "custom-pause-screen", 18},
    {"Visual Presets", "visual-presets", 18},

    {"Auto Practice Attempts", "auto-practice-attempts", 19},
    {"Auto Record Success", "auto-record-success", 19},
    {"Auto Save Replay", "auto-save-replay", 19},
    {"Auto Screenshot", "auto-screenshot-completion", 19},
    {"Auto Restart on Death", "auto-restart-death", 19},
    {"Scheduled Rendering", "scheduled-rendering", 19},

    {"Accuracy Calculator", "accuracy-calculator", 20},
    {"Inputs per Attempt", "inputs-per-attempt", 20},
    {"Average CPS", "average-cps", 20},
    {"Best Segment Time", "best-segment-time", 20},
    {"Progress History", "progress-history", 20},
    {"Session Comparison", "session-comparison", 20},
    {"Completion Rate", "completion-rate", 20}
};

static const char* categories[] = {
    "Cosmetics",
    "Player Hacks",
    "Physics / Performance",
    "Hitbox Tools",
    "Botting / Replay",
    "Recorder / Renderer",
    "Level Tools",
    "HUD / Statistics",
    "Interface / QoL",
    "Creator Tools",
    "Audio Tools",
    "Developer Tools",
    "Community Tools",
    "Accessibility",
    "Practice Tools",
    "Advanced Player",
    "Advanced Replay",
    "Level Analysis",
    "Advanced Visuals",
    "Automation",
    "Advanced Statistics"
};

class ZepyroMenuController : public CCNode {
protected:
    FLAlertLayer* m_popup = nullptr;
    int m_category = 0;

    CCMenu* m_featureMenu = nullptr;
    CCLabelBMFont* m_categoryLabel = nullptr;

public:
    static ZepyroMenuController* create(FLAlertLayer* popup) {
        auto ret = new ZepyroMenuController();

        if (ret && ret->init(popup)) {
            ret->autorelease();
            return ret;
        }

        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(FLAlertLayer* popup) {
        if (!CCNode::init())
            return false;

        m_popup = popup;
        this->setContentSize(popup->getContentSize());

        auto size = popup->getContentSize();

        // Category title
        m_categoryLabel = CCLabelBMFont::create(
            categories[m_category],
            "goldFont.fnt"
        );

        m_categoryLabel->setScale(0.65f);
        m_categoryLabel->setPosition(
            size.width * 0.5f,
            size.height * 0.72f
        );

        this->addChild(m_categoryLabel, 2);

        // Previous category
        auto prevSprite = ButtonSprite::create(
            "<",
            30,
            true,
            "goldFont.fnt",
            "GJ_button_05.png",
            25.f,
            0.7f
        );

        auto prev = CCMenuItemSpriteExtra::create(
            prevSprite,
            this,
            menu_selector(ZepyroMenuController::previousCategory)
        );

        // Next category
        auto nextSprite = ButtonSprite::create(
            ">",
            30,
            true,
            "goldFont.fnt",
            "GJ_button_05.png",
            25.f,
            0.7f
        );

        auto next = CCMenuItemSpriteExtra::create(
            nextSprite,
            this,
            menu_selector(ZepyroMenuController::nextCategory)
        );

        auto navigation = CCMenu::create();
        navigation->addChild(prev);
        navigation->addChild(next);

        prev->setPosition(-65.f, 0.f);
        next->setPosition(65.f, 0.f);

        navigation->setPosition(
            size.width * 0.5f,
            size.height * 0.61f
        );

        this->addChild(navigation, 2);

        this->refreshFeatures();
        return true;
    }

    void previousCategory(CCObject*) {
        m_category = (m_category + 20) % 21;
        refreshCategory();
    }

    void nextCategory(CCObject*) {
        m_category = (m_category + 1) % 21;
        refreshCategory();
    }

    void refreshCategory() {
        m_categoryLabel->setString(categories[m_category]);
        refreshFeatures();
    }

    void refreshFeatures() {
        if (m_featureMenu) {
            m_featureMenu->removeFromParentAndCleanup(true);
            m_featureMenu = nullptr;
        }

        m_featureMenu = CCMenu::create();
        m_featureMenu->setPosition(
            this->getContentSize().width * 0.5f,
            this->getContentSize().height * 0.43f
        );

        int row = 0;
        int found = 0;

        for (int i = 0; i < sizeof(features) / sizeof(Feature); i++) {
            if (features[i].category != m_category)
                continue;

            found++;

            auto toggle = CCMenuItemToggler::createWithStandardSprites(
                this,
                menu_selector(ZepyroMenuController::onToggle),
                0.65f
            );

            if (!toggle)
                continue;

            toggle->setTag(i);

            bool enabled = Mod::get()->getSettingValue<bool>(
                features[i].setting
            );

            toggle->setToggleState(enabled);
            toggle->setPosition(105.f, -row * 25.f);

            auto label = CCLabelBMFont::create(
                features[i].name,
                "bigFont.fnt"
            );

            label->setScale(0.34f);
            label->setAnchorPoint({0.f, 0.5f});
            label->setPosition(-125.f, -row * 25.f);

            m_featureMenu->addChild(toggle);
            m_featureMenu->addChild(label);

            row++;
        }

        if (found == 0) {
            auto empty = CCLabelBMFont::create(
                "No settings added to this category yet",
                "bigFont.fnt"
            );

            empty->setScale(0.34f);
            empty->setPosition(0.f, 0.f);
            m_featureMenu->addChild(empty);
        }

        this->addChild(m_featureMenu, 3);
    }

    void onToggle(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        int index = toggle->getTag();

        if (index < 0 ||
            index >= static_cast<int>(sizeof(features) / sizeof(Feature)))
            return;

        const char* key = features[index].setting;

        bool current = Mod::get()->getSettingValue<bool>(key);

        Mod::get()->setSettingValue<bool>(key, !current);
    }
};

} // namespace

void zepyroShowMenu() {
    auto popup = FLAlertLayer::create(
        "ZepyroGDHack",
        "Select a category and change its settings.",
        "Close"
    );

    if (!popup)
        return;

    auto controller = ZepyroMenuController::create(popup);

    if (controller)
        popup->addChild(controller, 10);

    popup->show();
}
