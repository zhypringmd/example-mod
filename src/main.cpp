
#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(ZepyroMenu, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto sprite = ButtonSprite::create(
            "ZGDH",
            45,
            true,
            "goldFont.fnt",
            "GJ_button_01.png",
            30.f,
            0.7f
        );

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(ZepyroMenu::openMenu)
        );

        auto menu = CCMenu::create();
        menu->addChild(button);

        menu->setPosition(
            winSize.width - 55.f,
            winSize.height - 45.f
        );

        this->addChild(menu, 999);

        return true;
    }

    void openMenu(CCObject*) {
        FLAlertLayer::create(
            "ZepyroGDHack",
            "ZepyroGDHack is loaded!",
            "Close"
        )->show();
    }
};
