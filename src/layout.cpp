// Show Layout: hides decoration objects and flattens the colors so the level
// can be judged as a layout. Objects that matter for gameplay stay visible.
//
// Kept in its own file: if it ever fails to build, delete this file and remove
// "show-layout" from READY in features.hpp.
#include <Geode/Geode.hpp>
#include <Geode/modify/GameObject.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

namespace {
    bool layoutOn() {
        return Mod::get()->getSettingValue<bool>("show-layout");
    }

    template <class Layer>
    void flattenColors(Layer* layer) {
        ccColor3B sky = {40, 125, 255};
        ccColor3B ground = {0, 90, 200};

        if constexpr (requires { layer->m_background; }) {
            if (layer->m_background) layer->m_background->setColor(sky);
        }
        if constexpr (requires { layer->m_groundLayer->updateGround01Color(ground); }) {
            if (layer->m_groundLayer) layer->m_groundLayer->updateGround01Color(ground);
        }
        if constexpr (requires { layer->m_groundLayer->updateGround02Color(ground); }) {
            if (layer->m_groundLayer) layer->m_groundLayer->updateGround02Color(ground);
        }
    }
}

// Decorations are never shown while Show Layout is on
class $modify(ZgdLayoutObject, GameObject) {
    void setVisible(bool visible) {
        if (visible && layoutOn() && m_objectType == GameObjectType::Decoration && PlayLayer::get())
            visible = false;
        GameObject::setVisible(visible);
    }
};

class $modify(ZgdLayoutLayer, PlayLayer) {
    struct Fields {
        bool wasOn = false;
    };

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        auto fields = m_fields.self();
        bool on = layoutOn();

        if (on) {
            flattenColors(this);

            // Objects that are already on screen when it is switched on
            if (!fields->wasOn && m_objects) {
                for (auto object : CCArrayExt<GameObject*>(m_objects)) {
                    if (object && object->m_objectType == GameObjectType::Decoration)
                        object->setVisible(false);
                }
            }
        }
        fields->wasOn = on;
    }
};
