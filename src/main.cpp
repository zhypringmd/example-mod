#include "menu.hpp"

#include <Geode/Geode.hpp>
#include <Geode/loader/SettingV3.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>

using namespace geode::prelude;

namespace {
    CircleButtonSprite* createMenuButtonSprite(CircleBaseSize size) {
        auto label = CCLabelBMFont::create("ZGD", "bigFont.fnt");
        return CircleButtonSprite::create(label, CircleBaseColor::Green, size);
    }
}

class $modify(ZepyroMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init())
            return false;

        // Join the game's own bottom row so it never overlaps other buttons
        if (auto menu = this->getChildByID("bottom-menu")) {
            auto button = CCMenuItemExt::createSpriteExtra(
                createMenuButtonSprite(CircleBaseSize::MediumAlt),
                [](auto) { zepyroToggleMenu(); }
            );
            button->setID("open-button"_spr);
            menu->addChild(button);
            menu->updateLayout();
        }

        return true;
    }
};

class $modify(ZepyroPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();

        auto button = CCMenuItemExt::createSpriteExtra(
            createMenuButtonSprite(CircleBaseSize::Small),
            [](auto) { zepyroToggleMenu(); }
        );
        button->setID("open-button"_spr);

        auto winSize = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("open-menu"_spr);
        menu->setPosition({0.f, 0.f});
        button->setPosition({25.f, winSize.height - 25.f});
        menu->addChild(button);
        this->addChild(menu, 10);
    }
};

$on_mod(Loaded) {
    listenForKeybindSettingPresses("menu-keybind", [](Keybind const&, bool down, bool repeat, double) {
        if (down && !repeat)
            zepyroToggleMenu();
    });
}
