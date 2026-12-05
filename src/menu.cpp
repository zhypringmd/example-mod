 #include "menu.hpp"
#include "popup.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace zepyro {

bool ZepyroPopup::init() {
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

void ZepyroPopup::addPanel(CCPoint position, CCSize size) {
    auto panel = NineSlice::create("square02b_001.png");
    panel->setScaleMultiplier(.4f);
    panel->setContentSize(size);
    panel->setColor({0, 0, 0});
    panel->setOpacity(80);
    panel->setAnchorPoint({.5f, .5f});
    panel->setPosition(position);
    m_mainLayer->addChild(panel);
}

void ZepyroPopup::createSidebar() {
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

void ZepyroPopup::createSearch() {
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
void ZepyroPopup::createBottomBar() {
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

std::vector<Feature const*> ZepyroPopup::visibleFeatures() const {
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

void ZepyroPopup::selectCategory(int category) {
    m_category = category;
    m_page = 0;
    m_query.clear();
    m_search->setString("");
    m_search->defocus();
    Mod::get()->setSavedValue<int>("last-category", category);
    this->refresh();
}

void ZepyroPopup::refresh() {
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

void ZepyroPopup::highlightTabs() {
    // Highlight the active tab (none while searching)
    for (int i = 0; i < static_cast<int>(m_tabs.size()); i++) {
        bool active = m_query.empty() && i == m_category;
        m_tabs[i]->updateBGImage(active ? "GJ_button_02.png" : "GJ_button_04.png");
    }
}

// Shared ending for the Replay and Recorder panels
void ZepyroPopup::finishPanel() {
    m_prev->setVisible(false);
    m_next->setVisible(false);
    m_pageLabel->setVisible(false);
    m_allOff->setVisible(false);
    this->highlightTabs();
    this->updateCounter();
}

} // namespace zepyro

void zepyroToggleMenu() {
    auto scene = CCDirector::get()->getRunningScene();
    if (!scene)
        return;

    if (auto open = scene->getChildByID("menu"_spr)) {
        static_cast<zepyro::ZepyroPopup*>(open)->close();
        return;
    }

    // Don't leave the level running behind the menu
    if (auto playLayer = PlayLayer::get(); playLayer && !playLayer->m_isPaused) {
        playLayer->pauseGame(false);
    }

    if (auto popup = zepyro::ZepyroPopup::create())
        popup->show();
}
