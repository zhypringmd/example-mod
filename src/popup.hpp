#pragma once

#include "features.hpp"

#include <Geode/Geode.hpp>
#include <Geode/binding/ButtonSprite.hpp>
#include <Geode/binding/CCMenuItemToggler.hpp>
#include <Geode/binding/PlayLayer.hpp>
#include <Geode/ui/GeodeUI.hpp>
#include <Geode/ui/NineSlice.hpp>
#include <Geode/ui/TextInput.hpp>

#include <functional>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace zepyro {

// Layout (in popup coordinates, origin at the bottom-left corner)
inline constexpr float POPUP_WIDTH = 430.f;
inline constexpr float POPUP_HEIGHT = 280.f;
inline constexpr float SIDEBAR_X = 70.f;
inline constexpr float SIDEBAR_TOP = 211.f;
inline constexpr float SIDEBAR_STEP = 17.5f;
inline constexpr float CONTENT_LEFT = 140.f;
inline constexpr float CONTENT_RIGHT = 420.f;
inline constexpr float CONTENT_CENTER = (CONTENT_LEFT + CONTENT_RIGHT) / 2.f;
inline constexpr float ROW_TOP = 200.f;
inline constexpr float ROW_STEP = 21.f;
inline constexpr float BOTTOM_Y = 23.f;
inline constexpr int ROWS_PER_PAGE = 8;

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

    // menu.cpp
    bool init();
    void addPanel(CCPoint position, CCSize size);
    void createSidebar();
    void createSearch();
    void createBottomBar();
    std::vector<Feature const*> visibleFeatures() const;
    void selectCategory(int category);
    void refresh();
    void highlightTabs();
    void finishPanel();

    // panels.cpp
    void addText(std::string const& text, CCPoint position, float width, float scale = .4f);
    void addButton(
        CCMenu* menu, char const* text, char const* background, CCPoint position,
        geode::Function<void(CCMenuItemSpriteExtra*)> callback
    );
    void buildReplay(CCMenu* menu);
    void addChoice(
        CCMenu* menu, char const* title, char const* key, std::vector<int64_t> choices,
        int64_t fallback, char const* suffix, float y
    );
    void buildRecorder(CCMenu* menu);
    void addRow(CCMenu* menu, Feature const& feature, int row);
    void turnOffShown();
    void updateCounter();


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

} // namespace zepyro
