
 #include "popup.hpp"
#include "zgd.hpp"

#include <algorithm>

using namespace geode::prelude;

namespace zepyro {

void ZepyroPopup::addText(std::string const& text, CCPoint position, float width, float scale) {
    auto label = CCLabelBMFont::create(text.c_str(), "bigFont.fnt");
    label->limitLabelWidth(width, scale, .1f);
    label->setPosition(position);
    m_content->addChild(label);
}

void ZepyroPopup::addButton(
    CCMenu* menu, char const* text, char const* background, CCPoint position,
    geode::Function<void(CCMenuItemSpriteExtra*)> callback
) {
    auto sprite = ButtonSprite::create(text, "goldFont.fnt", background, .8f);
    sprite->setScale(.65f);
    auto button = CCMenuItemExt::createSpriteExtra(sprite, std::move(callback));
    button->setPosition(position);
    menu->addChild(button);
}

void ZepyroPopup::buildReplay(CCMenu* menu) {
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
        std::string_view key = feature.setting;
        if (key == "slow-motion-replay") this->addRow(menu, feature, 6);
        if (key == "replay-loop") this->addRow(menu, feature, 7);
    }
}

// One quality row: label, then a button that cycles through the choices
void ZepyroPopup::addChoice(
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

void ZepyroPopup::buildRecorder(CCMenu* menu) {
    this->addText(zgd::video::status(), {CONTENT_CENTER, 197.f}, 260.f);

    this->addChoice(menu, "Resolution", "video-height", {720, 1080, 1440, 2160}, 2160, "p", 176.f);
    this->addChoice(menu, "FPS", "video-fps", {30, 60, 120, 240}, 60, " FPS", 153.f);
    this->addChoice(menu, "Bitrate", "video-mbps", {12, 25, 50, 100}, 100, " Mbps", 130.f);

    // Lossless: no compression loss, very large .mkv files
    this->addText("Lossless", {CONTENT_LEFT + 60.f, 107.f}, 100.f);
    auto lossless = CCMenuItemExt::createTogglerWithStandardSprites(
        .55f,
        [](CCMenuItemToggler* sender) {
            // isToggled() still holds the old state inside the callback
            Mod::get()->setSettingValue<bool>("lossless-render", !sender->isToggled());
        }
    );
    lossless->toggle(Mod::get()->getSettingValue<bool>("lossless-render"));
    lossless->setPosition({CONTENT_RIGHT - 55.f, 107.f});
    menu->addChild(lossless);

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

    this->addText("2160p is 4K. Lossless makes huge files. Video only, no audio.", {CONTENT_CENTER, 50.f}, 250.f, .3f);
}

void ZepyroPopup::addRow(CCMenu* menu, Feature const& feature, int row) {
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
        auto soon = CCLabelBMFont::create("Soon", "bigFont.fnt");
        soon->setScale(.3f);
        soon->setOpacity(100);
        soon->setPosition({CONTENT_RIGHT - 22.f, y});
        m_content->addChild(soon);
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

// Affects every toggle in the current category or search, across all pages
void ZepyroPopup::turnOffShown() {
    for (auto feature : this->visibleFeatures()) {
        if (feature->kind == Kind::Toggle && isReady(*feature))
            Mod::get()->setSettingValue<bool>(feature->setting, false);
    }
    this->refresh();
}

void ZepyroPopup::updateCounter() {
    int enabled = 0;

    for (auto const& feature : FEATURES) {
        if (feature.kind == Kind::Toggle && isReady(feature) &&
            Mod::get()->getSettingValue<bool>(feature.setting))
            enabled++;
    }

    m_counter->setString(fmt::format("{} enabled", enabled).c_str());
    m_counter->limitLabelWidth(110.f, .5f, .1f);
}

} // namespace zepyro
