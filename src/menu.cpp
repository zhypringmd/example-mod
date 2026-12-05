#include "menu.hpp"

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
#include <vector>

using namespace geode::prelude;

namespace {

enum class Category {
    Cosmetics,
    Player,
    Performance,
    Hitboxes,
    Replay,
    Recorder,
    AdvPlayer,
    AdvReplay,
    Analysis,
    Visuals,
    Automation,
    Statistics,
    Count
};

constexpr std::array<char const*, static_cast<size_t>(Category::Count)> CATEGORY_NAMES = {
    "Cosmetics",
    "Player Hacks",
    "Performance",
    "Hitboxes",
    "Replay Bot",
    "Recorder",
    "Adv. Player",
    "Adv. Replay",
    "Level Analysis",
    "Visuals",
    "Automation",
    "Statistics",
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

    {"Replay Bot", "replay-bot", Category::Replay},

    {"Internal Recorder", "internal-recorder", Category::Recorder},
    {"Internal Renderer", "internal-renderer", Category::Recorder},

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

// Layout (in popup coordinates, origin at the bottom-left corner)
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
        this->addPanel({CONTENT_CENTER, 126.f}, {CONTENT_RIGHT - CONTENT_LEFT, 168.f});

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

    // These buttons live in m_buttonMenu, which is never rebuilt, so their
    // callbacks can safely rebuild the feature list.
    void createBottomBar() {
        auto arrow = [this](bool flipped, int direction) {
            auto sprite = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
            sprite->setFlipX(flipped);
            sprite->setScale(.45f);
            return CCMenuItemExt::createSpriteExtra(sprite, [this, direction](auto) {
                m_page += direction;
                this->refresh();
            });
        };

        m_prev = arrow(false, -1);
        m_prev->setPosition({155.f, BOTTOM_Y});
        m_buttonMenu->addChild(m_prev);

        m_pageLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_pageLabel->setPosition({195.f, BOTTOM_Y});
        m_mainLayer->addChild(m_pageLabel, 5);

        m_next = arrow(true, 1);
        m_next->setPosition({235.f, BOTTOM_Y});
        m_buttonMenu->addChild(m_next);

        auto offSprite = ButtonSprite::create(
            "Turn All Off", "goldFont.fnt", "GJ_button_06.png", .8f
        );
        offSprite->setScale(.6f);
        m_allOff = CCMenuItemExt::createSpriteExtra(offSprite, [this](auto) {
            this->turnOffShown();
        });
        m_allOff->setPosition({325.f, BOTTOM_Y});
        m_buttonMenu->addChild(m_allOff);

        auto gearSprite = CCSprite::createWithSpriteFrameName("GJ_optionsBtn_001.png");
        gearSprite->setScale(.4f);
        auto gear = CCMenuItemExt::createSpriteExtra(gearSprite, [](auto) {
            openSettingsPopup(Mod::get(), false);
        });
        gear->setPosition({405.f, BOTTOM_Y});
        m_buttonMenu->addChild(gear);
    }

    std::vector<Feature const*> visibleFeatures() const {
        std::vector<Feature const*> result;

        for (auto const& feature : FEATURES) {
            bool matches = m_query.empty()
                ? static_cast<int>(feature.category) == m_category
                : utils::string::contains(utils::string::toLower(feature.name), m_query);

            if (matches)
                result.push_back(&feature);
        }

        return result;
    }

    void selectCategory(int category) {
        m_category = category;
        m_page = 0;
        m_query.clear();
        m_search->setString("");
        m_search->defocus();
        Mod::get()->setSavedValue<int>("last-category", category);
        this->refresh();
    }

    void refresh() {
        if (m_content)
            m_content->removeFromParent();

        m_content = CCNode::create();
        m_mainLayer->addChild(m_content, 6);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        m_content->addChild(menu);

        auto shown = this->visibleFeatures();
        int total = static_cast<int>(shown.size());
        int pages = std::max(1, (total + ROWS_PER_PAGE - 1) / ROWS_PER_PAGE);
        m_page = std::clamp(m_page, 0, pages - 1);

        int first = m_page * ROWS_PER_PAGE;
        int last = std::min(total, first + ROWS_PER_PAGE);

        for (int i = first; i < last; i++) {
            this->addRow(menu, *shown[i], i - first);
        }

        if (total == 0) {
            auto empty = CCLabelBMFont::create("No features found", "bigFont.fnt");
            empty->setScale(.4f);
            empty->setOpacity(150);
            empty->setPosition({CONTENT_CENTER, 126.f});
            m_content->addChild(empty);
        }

        bool paged = pages > 1;
        m_prev->setVisible(paged && m_page > 0);
        m_next->setVisible(paged && m_page < pages - 1);
        m_pageLabel->setVisible(paged);
        m_pageLabel->setString(fmt::format("{}/{}", m_page + 1, pages).c_str());
        m_pageLabel->setScale(.4f);

        bool hasToggles = std::any_of(shown.begin(), shown.end(), [](Feature const* f) {
            return f->kind == Kind::Toggle;
        });
        m_allOff->setVisible(hasToggles);

        // Highlight the active tab (none while searching)
        for (int i = 0; i < static_cast<int>(m_tabs.size()); i++) {
            bool active = m_query.empty() && i == m_category;
            m_tabs[i]->updateBGImage(active ? "GJ_button_02.png" : "GJ_button_04.png");
        }

        this->updateCounter();
    }

    void addRow(CCMenu* menu, Feature const& feature, int row) {
        float y = ROW_TOP - row * ROW_STEP;

        auto label = CCLabelBMFont::create(feature.name, "bigFont.fnt");
        label->setAnchorPoint({0.f, .5f});
        label->setPosition({CONTENT_LEFT + 12.f, y});
        label->limitLabelWidth(148.f, .4f, .1f);
        m_content->addChild(label);

        // While searching, show which category each result belongs to
        if (!m_query.empty()) {
            auto tag = CCLabelBMFont::create(
                CATEGORY_NAMES[static_cast<size_t>(feature.category)], "chatFont.fnt"
            );
            tag->setAnchorPoint({1.f, .5f});
            tag->setPosition({CONTENT_RIGHT - 45.f, y});
            tag->setOpacity(130);
            tag->limitLabelWidth(70.f, .5f, .1f);
            m_content->addChild(tag);
        }

        if (feature.kind == Kind::Number) {
            this->addNumberInput(feature, y);
            return;
        }

        std::string key = feature.setting;
        auto toggle = CCMenuItemExt::createTogglerWithStandardSprites(
            .55f,
            [this, key](CCMenuItemToggler* sender) {
                // isToggled() still holds the old state inside the callback
                Mod::get()->setSettingValue<bool>(key, !sender->isToggled());
                this->updateCounter();
            }
        );
        toggle->toggle(Mod::get()->getSettingValue<bool>(key));
        toggle->setPosition({CONTENT_RIGHT - 20.f, y});
        menu->addChild(toggle);
    }

    void addNumberInput(Feature const& feature, float y) {
        std::string key = feature.setting;

        auto input = TextInput::create(90.f, "0");
        input->setCommonFilter(CommonFilter::Uint);
        input->setMaxCharCount(5);
        input->setScale(.6f);
        input->setPosition({CONTENT_RIGHT - 38.f, y});
        input->setString(utils::numToString(Mod::get()->getSettingValue<int64_t>(key)));
        input->setCallback([key](std::string const& text) {
            auto value = utils::numFromString<int64_t>(text);
            if (value.isOk() && value.unwrap() > 0)
                Mod::get()->setSettingValue<int64_t>(key, value.unwrap());
        });
        m_content->addChild(input);
    }

    // Affects every toggle in the current category or search, across all pages
    void turnOffShown() {
        for (auto feature : this->visibleFeatures()) {
            if (feature->kind == Kind::Toggle)
                Mod::get()->setSettingValue<bool>(feature->setting, false);
        }
        this->refresh();
    }

    void updateCounter() {
        int enabled = 0;

        for (auto const& feature : FEATURES) {
            if (feature.kind == Kind::Toggle &&
                Mod::get()->getSettingValue<bool>(feature.setting))
                enabled++;
        }

        m_counter->setString(fmt::format("{} enabled", enabled).c_str());
        m_counter->limitLabelWidth(110.f, .5f, .1f);
    }

public:
    static ZepyroPopup* create() {
        auto ret = new ZepyroPopup();

        if (ret->init()) {
            ret->autorelease();
            return ret;
        }

        delete ret;
        return nullptr;
    }

    void close() {
        this->onClose(nullptr);
    }
};

} // namespace

void zepyroToggleMenu() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene)
        return;

    if (auto open = scene->getChildByID("menu"_spr)) {
        static_cast<ZepyroPopup*>(open)->close();
        return;
    }

    // Don't leave the level running behind the menu
    if (auto playLayer = PlayLayer::get(); playLayer && !playLayer->m_isPaused) {
        playLayer->pauseGame(false);
    }

    if (auto popup = ZepyroPopup::create())
        popup->show();
}
