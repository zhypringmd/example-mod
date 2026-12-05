#include "menu.hpp"
#include "zgd.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/TextInput.hpp>

#include <algorithm>
#include <array>
#include <string>
#include <string_view>
#include <vector>

using namespace geode::prelude;

namespace {

enum class Category {
    Cosmetics, Player, Performance, Hitboxes,
    Replay, Recorder, AdvPlayer, AdvReplay,
    Analysis, Visuals, Automation, Statistics, Count
};

constexpr std::array<char const*, static_cast<size_t>(Category::Count)> CATEGORY_NAMES = {
    "Cosmetics", "Player Hacks", "Performance", "Hitboxes",
    "Replay Bot", "Recorder", "Adv. Player", "Adv. Replay",
    "Level Analysis", "Visuals", "Automation", "Statistics",
};

enum class Kind { Toggle, Number };

struct Feature {
    char const* name;
    char const* setting;
    Category category;
    Kind kind = Kind::Toggle;
};

constexpr Feature FEATURES[] = {
    {"2.1 Wave Trail", "wave-trail", Category::Cosmetics},
    {"No Effects", "no-effects", Category::Cosmetics},
    {"No Orb Rings", "no-orb-rings", Category::Cosmetics},

    {"Noclip", "noclip", Category::Player},
    {"Start Position", "start-position", Category::Player},

    {"Visual FPS", "visual-fps", Category::Performance, Kind::Number},
    {"Physics FPS", "physics-fps", Category::Performance, Kind::Number},
    {"TPS", "tps", Category::Performance, Kind::Number},

    {"Show Hitboxes", "show-hitboxes", Category::Hitboxes},
    {"Hitbox Trail", "hitbox-trail", Category::Hitboxes},

    {"Dual Player Control", "dual-player-control", Category::AdvPlayer},
    {"Independent P1/P2 Settings", "independent-player-settings", Category::AdvPlayer},
    {"Custom Hitbox Size", "custom-hitbox-size", Category::AdvPlayer},
    {"Player Position Lock", "player-position-lock", Category::AdvPlayer},
    {"Player Teleport", "player-teleport", Category::AdvPlayer},
    {"Custom Jump Height", "custom-jump-height", Category::AdvPlayer},
    {"Custom Dash Distance", "custom-dash-distance", Category::AdvPlayer},

    {"Slow-motion Replay", "slow-motion-replay", Category::AdvReplay},
    {"Reverse Replay", "reverse-replay", Category::AdvReplay},
    {"Replay Ghost", "replay-ghost", Category::AdvReplay},
    {"Ghost Comparison", "ghost-comparison", Category::AdvReplay},
    {"Input Heatmap", "input-heatmap", Category::AdvReplay},
    {"Replay Bookmarks", "replay-bookmarks", Category::AdvReplay},
    {"Auto Best Replay", "auto-best-replay", Category::AdvReplay},

    {"Difficulty Analyzer", "difficulty-analyzer", Category::Analysis},
    {"Frame Inspection", "frame-level-inspection", Category::Analysis},
    {"Object Inspector", "object-selection-inspector", Category::Analysis},
    {"Trigger History", "trigger-history", Category::Analysis},
    {"Collision Prediction", "collision-prediction", Category::Analysis},
    {"Route Visualization", "route-visualization", Category::Analysis},
    {"Safe Path Finder", "safe-path-finder", Category::Analysis},

    {"Camera Zoom", "custom-camera-zoom", Category::Visuals},
    {"Camera Position", "camera-position-control", Category::Visuals},
    {"Camera Lock", "camera-lock", Category::Visuals},
    {"Custom Player Colors", "custom-player-colors", Category::Visuals},
    {"RGB Trail", "rgb-trail", Category::Visuals},
    {"Custom Death Screen", "custom-death-screen", Category::Visuals},
    {"Custom Pause Screen", "custom-pause-screen", Category::Visuals},
    {"Visual Presets", "visual-presets", Category::Visuals},

    {"Auto Practice Attempts", "auto-practice-attempts", Category::Automation},
    {"Auto Record Success", "auto-record-success", Category::Automation},
    {"Auto Save Replay", "auto-save-replay", Category::Automation},
    {"Auto Screenshot", "auto-screenshot-completion", Category::Automation},
    {"Auto Restart on Death", "auto-restart-death", Category::Automation},
    {"Scheduled Rendering", "scheduled-rendering", Category::Automation},

    {"Accuracy Calculator", "accuracy-calculator", Category::Statistics},
    {"Inputs per Attempt", "inputs-per-attempt", Category::Statistics},
    {"Average CPS", "average-cps", Category::Statistics},
    {"Best Segment Time", "best-segment-time", Category::Statistics},
    {"Progress History", "progress-history", Category::Statistics},
    {"Session Comparison", "session-comparison", Category::Statistics},
    {"Completion Rate", "completion-rate", Category::Statistics},
};

constexpr std::array<std::string_view, 16> READY = {
    "wave-trail", "no-effects", "no-orb-rings", "noclip",
    "show-hitboxes", "hitbox-trail", "slow-motion-replay",
    "frame-level-inspection", "rgb-trail", "auto-record-success",
    "auto-practice-attempts", "auto-restart-death",
    "inputs-per-attempt", "average-cps", "progress-history",
    "completion-rate",
};

bool isReady(Feature const& feature) {
    return std::find(READY.begin(), READY.end(), feature.setting) != READY.end();
}

constexpr float POPUP_WIDTH = 430.f;
constexpr float POPUP_HEIGHT = 280.f;
constexpr float SIDEBAR_X = 70.f;
constexpr float SIDEBAR_TOP = 211.f;
constexpr float SIDEBAR_STEP = 17.5f;
constexpr float CONTENT_LEFT = 140.f;
constexpr float CONTENT_RIGHT = 420.f;
constexpr float CONTENT_CENTER = (CONTENT_LEFT + CONTENT_RIGHT) / 2.f;
constexpr float ROW_TOP = 200.f;
constexpr float ROW_STEP = 21.f;
constexpr float BOTTOM_Y = 23.f;
constexpr int ROWS_PER_PAGE = 8;

class ZepyroPopup : public Popup {
protected:
    int m_category = 0;
    int m_page = 0;
    std::string m_query;

    CCNode* m_content = nullptr;
    TextInput* m_search = nullptr;
    CCLabelBMFont* m_counter = nullptr;
    CCLabelBMFont* m_pageLabel = nullptr;
    CCMenuItemSpriteExtra* m_prev = nullptr;
    CCMenuItemSpriteExtra* m_next = nullptr;
    CCMenuItemSpriteExtra* m_allOff = nullptr;
    std::vector<ButtonSprite*> m_tabs;

    bool init() {
        if (!Popup::init(POPUP_WIDTH, POPUP_HEIGHT))
            return false;

        this->setID("menu"_spr);
        this->setTitle("ZepyroGDHack");

        m_category = std::clamp(
            Mod::get()->getSavedValue<int>("last-category", 0),
            0, static_cast<int>(Category::Count) - 1
        );

        this->addPanel({SIDEBAR_X, 115.f}, {120.f, 212.f});
        this->addPanel({CONTENT_CENTER, 126.f},
            {CONTENT_RIGHT - CONTENT_LEFT, 168.f});

        this->createSidebar();
        this->createSearch();
        this->createBottomBar();
        this->refresh();

        return true;
    }

    void addPanel(CCPoint position, CCSize size) {
        auto panel = NineSlice::create("square02b_001.png");
        panel->setScaleMultiplier(.4f);
        panel->setContentSize(size);
        panel->setColor({0, 0, 0});
        panel->setOpacity(80);
        panel->setAnchorPoint({.5f, .5f});
        panel->setPosition(position);
        m_mainLayer->addChild(panel);
    }

    void createSidebar() {
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_mainLayer->addChild(menu, 5);

        for (int i = 0; i < static_cast<int>(Category::Count); i++) {
            auto sprite = ButtonSprite::create(
                CATEGORY_NAMES[i], 190, true, "bigFont.fnt",
                "GJ_button_04.png", 30.f, .6f
            );
            sprite->setScale(.55f);

            auto tab = CCMenuItemExt::createSpriteExtra(sprite, [this, i](auto) {
                this->selectCategory(i);
            });

            tab->setPosition({SIDEBAR_X, SIDEBAR_TOP - i * SIDEBAR_STEP});
            menu->addChild(tab);
            m_tabs.push_back(sprite);
        }

        m_counter = CCLabelBMFont::create("", "goldFont.fnt");
        m_counter->setPosition({SIDEBAR_X, 233.f});
        m_mainLayer->addChild(m_counter, 5);
    }

    void createSearch() {
        m_search = TextInput::create(350.f, "Search all features...");
        m_search->setCommonFilter(CommonFilter::Any);
        m_search->setMaxCharCount(30);
        m_search->setScale(.8f);
        m_search->setPosition({CONTENT_CENTER, 230.f});

        m_search->setCallback([this](std::string const& text) {
            m_query = utils::string::toLower(text);
            m_page = 0;
            this->refresh();
        });

        m_mainLayer->addChild(m_search, 5);
    }