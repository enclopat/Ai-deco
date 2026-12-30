#include <Geode/Geode.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class $modify(AIDecoMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        auto menu = this->getChildByID("bottom-menu");
        if (!menu) {
            log::warn("AI Deco: bottom-menu was not found");
            return true;
        }

        auto sprite = CCSprite::createWithSpriteFrameName("GJ_likeBtn_001.png");
        if (!sprite) {
            log::warn("AI Deco: button sprite was not found");
            return true;
        }

        auto button = CCMenuItemSpriteExtra::create(
            sprite,
            this,
            menu_selector(AIDecoMenuLayer::onAIDeco)
        );
        button->setID("ai-deco-button"_spr);
        menu->addChild(button);
        menu->updateLayout();

        return true;
    }

    void onAIDeco(CCObject*) {
        FLAlertLayer::create(
            "AI Deco",
            "AI Deco Android test build is installed. Editor decoration tools are not implemented yet.",
            "OK"
        )->show();
    }
};
