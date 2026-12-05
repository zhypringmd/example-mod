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

// Only these have game code behind them; the rest show as "Soon"
constexpr std::array<std::string_view, 16> READY = {
    "wave-trail",
    "no-effects",
    "no-orb-rings",
    "noclip",
    "show-hitboxes",
    "hitbox-trail",
    "slow-motion-replay",
    "frame-level-inspection",
    "rgb-trail",
    "auto-record-success",
    "auto-practice-attempts",
    "auto-restart-death",
    "inputs-per-attempt",
    "average-cps",
    "progress-history",
    "completion-rate",
};

bool isReady(Feature const& feature) {
    return std::find(READY.begin(), READY.end(), feature.setting) != READY.end();
}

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

        if (m_query.empty() && m_category == static_cast<int>(Category::Replay)) {
            this->buildReplay(menu);
            this->finishPanel();
            return;
        }
        if (m_query.empty() && m_category == static_cast<int>(Category::Recorder)) {
            this->buildRecorder(menu);
            this->finishPanel();
            return;
        }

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
            return f->kind == Kind::Toggle && isReady(*f);
        });
        m_allOff->setVisible(hasToggles);

        this->highlightTabs();
        this->updateCounter();
    }

    void highlightTabs() {
        // Highlight the active tab (none while searching)
        for (int i = 0; i < static_cast<int>(m_tabs.size()); i++) {
            bool active = m_query.empty() && i == m_category;
            m_tabs[i]->updateBGImage(active ? "GJ_button_02.png" : "GJ_button_04.png");
        }
    }

    // Shared ending for the Replay and Recorder panels
    void finishPanel() {
        m_prev->setVisible(false);
        m_next->setVisible(false);
        m_pageLabel->setVisible(false);
        m_allOff->setVisible(false);
        this->highlightTabs();
        this->updateCounter();
    }

    // Rebuilding or closing inside a button's own callback would delete that
    // button while it is still running, so do it on the next frame
    void later(geode::Function<void(ZepyroPopup*)> action) {
        queueInMainThread([self = Ref(this), action = std::move(action)]() mutable {
            if (self->getParent()) action(self.data());
        });
    }

    // Closes the menu (and the pause menu stays), then runs the action
    void closeThen(void (*action)()) {
        this->later([action](ZepyroPopup* popup) {
            popup->close();
            action();
        });
    }

    void addText(std::string const& text, CCPoint position, float width, float scale = .4f) {
        auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
        label->limitLabelWidth(width, scale, .1f);
        label->setPosition(position);
        m_content->addChild(label);
    }

    void addButton(
        CCMenu* menu, char const* text, char const* background, CCPoint position,
        geode::Function<void(CCMenuItemSpriteExtra*)> callback
    ) {
        auto sprite = ButtonSprite::create(text, "goldFont.fnt", background, .8f);
        sprite->setScale(.65f);
        auto button = CCMenuItemExt::createSpriteExtra(sprite, std::move(callback));
        button->setPosition(position);
        menu->addChild(button);
    }

    void buildReplay(CCMenu* menu) {
        bool idle = zgd::bot::mode() == zgd::bot::Mode::Idle;
        this->addText(zgd::bot::status(), {CONTENT_CENTER, 195.f}, 260.f);

        this->addButton(menu, "Record", "GJ_button_06.png", {CONTENT_CENTER - 90.f, 165.f}, [this](auto) {
            this->closeThen(&zgd::bot::record);
        });
        this->addButton(menu, "Play", "GJ_button_01.png", {CONTENT_CENTER, 165.f}, [this](auto) {
            this->closeThen(&zgd::bot::play);
        });
        this->addButton(menu, idle ? "Stop" : "Stop / Save", "GJ_button_04.png", {CONTENT_CENTER + 90.f, 165.f}, [this](auto) {
            zgd::bot::stop();
            this->later([](ZepyroPopup* popup) { popup->refresh(); });
        });

        auto name = zgd::bot::selected();
        this->addText("Macro to play", {CONTENT_CENTER, 135.f}, 200.f, .3f);
        this->addText(name.empty() ? "None yet" : name, {CONTENT_CENTER, 117.f}, 200.f);

        if (!name.empty()) {
            auto change = [this](int direction) {
                return [this, direction](CCMenuItemSpriteExtra*) {
                    zgd::bot::cycle(direction);
                    this->later([](ZepyroPopup* popup) { popup->refresh(); });
                };
            };
            this->addButton(menu, "<", "GJ_button_05.png", {CONTENT_LEFT + 18.f, 117.f}, change(-1));
            this->addButton(menu, ">", "GJ_button_05.png", {CONTENT_RIGHT - 18.f, 117.f}, change(1));
        }

        for (auto const& feature : FEATURES) {
            if (std::string_view(feature.setting) == "slow-motion-replay")
                this->addRow(menu, feature, 6);
        }
    }

    // One quality row: label, then a button that cycles through the choices
    void addChoice(
        CCMenu* menu, char const* title, char const* key, std::vector<int64_t> choices,
        int64_t fallback, char const* suffix, float y
    ) {
        auto value = Mod::get()->getSavedValue<int64_t>(key, fallback);
        this->addText(title, {CONTENT_LEFT + 60.f, y}, 100.f);

        auto text = fmt::format("{}{}", value, suffix);
        std::string savedKey = key;
        this->addButton(menu, text.c_str(), "GJ_button_05.png", {CONTENT_RIGHT - 55.f, y},
            [this, savedKey, choices, value](auto) {
                auto it = std::find(choices.begin(), choices.end(), value);
                size_t next = it == choices.end() ? 0 : (it - choices.begin() + 1) % choices.size();
                Mod::get()->setSavedValue<int64_t>(savedKey, choices[next]);
                this->later([](ZepyroPopup* popup) { popup->refresh(); });
            });
    }

    void buildRecorder(CCMenu* menu) {
        this->addText(zgd::video::status(), {CONTENT_CENTER, 197.f}, 260.f);

        this->addChoice(menu, "Resolution", "video-height", {720, 1080, 1440, 2160}, 2160, "p", 168.f);
        this->addChoice(menu, "FPS", "video-fps", {30, 60, 120, 240}, 60, " FPS", 140.f);
        this->addChoice(menu, "Bitrate", "video-mbps", {12, 25, 50, 100}, 100, " Mbps", 112.f);

        if (zgd::video::active()) {
            this->addButton(menu, "Stop Recording", "GJ_button_06.png", {CONTENT_CENTER, 75.f}, [this](auto) {
                zgd::video::stop();
                this->later([](ZepyroPopup* popup) { popup->refresh(); });
            });
        }
        else {
            this->addButton(menu, "Start Recording", "GJ_button_01.png", {CONTENT_CENTER - 68.f, 75.f}, [this](auto) {
                this->closeThen(&zgd::video::start);
            });
            // Plays the selected macro and renders it at full speed
            this->addButton(menu, "Render Macro", "GJ_button_02.png", {CONTENT_CENTER + 72.f, 75.f}, [this](auto) {
                this->closeThen([] {
                    zgd::bot::play();
                    if (zgd::bot::mode() == zgd::bot::Mode::Playing) zgd::video::start();
                });
            });
        }

        this->addText("2160p is 4K. Video only, no audio.", {CONTENT_CENTER, 50.f}, 250.f, .3f);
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

        if (!isReady(feature)) {
            label->setOpacity(100);
            auto soon = CCLabelBMFont::create("Soon"