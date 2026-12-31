#include <Geode/Geode.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <algorithm>
#include <vector>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class EncloHacksPanel : public CCNode {
public:
    bool init() {
        if (!CCNode::init()) return false;
        setContentSize({270.f, 300.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({270.f, 300.f});
        bg->setPosition({135.f, 150.f});
        addChild(bg);
        auto title = CCLabelBMFont::create("ENCLO HACKS", "goldFont.fnt");
        title->setPosition({135.f, 270.f}); title->setScale(.65f); addChild(title);
        auto sub = CCLabelBMFont::create("have over 100+ hacks!", "bigFont.fnt");
        sub->setPosition({135.f, 248.f}); sub->setScale(.38f); addChild(sub);
        auto menu = CCMenu::create(); menu->setPosition({0.f, 0.f}); addChild(menu);

        auto addToggle = [&](char const* text, float y, bool value, SEL_MenuHandler handler, bool red = false) {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            label->setAnchorPoint({0.f, .5f});
            label->setPosition({22.f, y});
            label->setScale(.43f);
            if (red) label->setColor(ccc3(255, 65, 65));
            addChild(label);
            auto toggle = CCMenuItemToggler::createWithStandardSprites(this, handler, .72f);
            toggle->setPosition({235.f, y});
            toggle->toggle(value);
            menu->addChild(toggle);
        };

        addToggle("Safe Mode", 215.f, Mod::get()->getSettingValue<bool>("safe-mode"), menu_selector(EncloHacksPanel::onSafeMode));
        addToggle("Auto Safe Mode", 175.f, Mod::get()->getSettingValue<bool>("auto-safe-mode"), menu_selector(EncloHacksPanel::onAutoSafeMode));
        addToggle("Hitbox Trail", 135.f, Mod::get()->getSettingValue<bool>("hitbox-trail"), menu_selector(EncloHacksPanel::onHitboxTrail));
        addToggle("Disable Screen Shake", 95.f, Mod::get()->getSettingValue<bool>("disable-shake"), menu_selector(EncloHacksPanel::onShake));
        addToggle("Noclip", 55.f, Mod::get()->getSettingValue<bool>("noclip"), menu_selector(EncloHacksPanel::onNoclip), true);

        auto note = CCLabelBMFont::create("Red = cheat hack", "chatFont.fnt");
        note->setPosition({135.f, 30.f}); note->setScale(.38f); addChild(note);
        auto closeMenu = CCMenu::create(); closeMenu->setPosition({0.f, 0.f});
        auto close = CCMenuItemSpriteExtra::create(ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_06.png", .58f), this, menu_selector(EncloHacksPanel::onClose));
        close->setPosition({135.f, 5.f}); closeMenu->addChild(close); addChild(closeMenu);
        return true;
    }
    static EncloHacksPanel* create() {
        auto ret = new EncloHacksPanel();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
    void onShake(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("disable-shake", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }
    void onNoclip(CCObject* sender) {
        bool enabled = static_cast<CCMenuItemToggler*>(sender)->isToggled();
        if (Mod::get()->getSettingValue<bool>("safe-mode")) enabled = false;
        Mod::get()->setSettingValue<bool>("noclip", enabled);
    }
    void onSafeMode(CCObject* sender) {
        bool enabled = static_cast<CCMenuItemToggler*>(sender)->isToggled();
        Mod::get()->setSettingValue<bool>("safe-mode", enabled);
        if (enabled) Mod::get()->setSettingValue<bool>("noclip", false);
    }
    void onAutoSafeMode(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("auto-safe-mode", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }
    void onHitboxTrail(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("hitbox-trail", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }
    void onClose(CCObject*) { setVisible(false); }
};

// Floating gameplay control using real game sprites (rather than CCDrawNode).
// The hammer sprite is also used by the menu entry, so it is a known game asset.
class EncloFloatingButton : public CCNode, public CCTargetedTouchDelegate {
protected:
    EncloHacksPanel* m_panel = nullptr;
    bool m_touching = false;
    bool m_moved = false;
    CCPoint m_offset = CCPointZero;

public:
    bool init(EncloHacksPanel* panel) {
        if (!CCNode::init()) return false;
        m_panel = panel;
        // Build the standard Geode circular floating button, with the
        // Enclo emblem rendered inside its round base.
        auto icon = CircleButtonSprite::createWithSpriteFrameName(
            "enclo-button.png"_spr,
            0.72f,
            CircleBaseColor::DarkPurple,
            CircleBaseSize::Big
        );
        if (!icon) {
            log::error("Enclo floating button: could not load circle button sprite");
            return false;
        }

        icon->setScale(1.05f);
        auto visualSize = icon->getContentSize();
        setContentSize({visualSize.width * 1.05f, visualSize.height * 1.05f});
        setAnchorPoint({.5f, .5f});
        icon->setPosition({getContentSize().width * .5f, getContentSize().height * .5f});
        addChild(icon, 1);
        return true;
    }
    static EncloFloatingButton* create(EncloHacksPanel* panel) {
        auto ret = new EncloFloatingButton();
        if (ret && ret->init(panel)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
    void onEnter() override {
        CCNode::onEnter();
        CCDirector::get()->getTouchDispatcher()->addTargetedDelegate(this, -128, true);
    }
    void onExit() override {
        CCDirector::get()->getTouchDispatcher()->removeDelegate(this);
        CCNode::onExit();
    }
    bool ccTouchBegan(CCTouch* touch, CCEvent*) override {
        if (!isVisible() || !isRunning()) return false;
        auto local = convertTouchToNodeSpace(touch);
        if (!CCRect(0.f, 0.f, getContentSize().width, getContentSize().height).containsPoint(local)) return false;
        m_touching = true;
        m_moved = false;
        auto parentPoint = getParent()->convertToNodeSpace(touch->getLocation());
        m_offset = parentPoint - getPosition();
        return true;
    }
    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_touching) return;
        auto parentPoint = getParent()->convertToNodeSpace(touch->getLocation());
        auto next = parentPoint - m_offset;
        auto parentSize = getParent()->getContentSize();
        auto halfW = getContentSize().width * .5f;
        auto halfH = getContentSize().height * .5f;
        next.x = std::clamp(next.x, halfW, parentSize.width - halfW);
        next.y = std::clamp(next.y, halfH, parentSize.height - halfH);
        if (next.getDistanceSq(getPosition()) > 9.f) m_moved = true;
        setPosition(next);
    }
    void ccTouchEnded(CCTouch*, CCEvent*) override {
        if (!m_touching) return;
        m_touching = false;
        if (!m_moved && m_panel) m_panel->setVisible(!m_panel->isVisible());
    }
    void ccTouchCancelled(CCTouch*, CCEvent*) override { m_touching = false; }
};
class $modify(EncloPlayLayer, PlayLayer) {
    struct Fields {
        EncloHacksPanel* panel = nullptr;
        EncloFloatingButton* button = nullptr;
        CCNode* overlayScene = nullptr;
        bool added = false;
        CCDrawNode* trail = nullptr;
        std::vector<CCPoint> trailPoints;
    };
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip") && !Mod::get()->getSettingValue<bool>("safe-mode")) return;
        PlayLayer::destroyPlayer(player, object);
    }
    void shakeCamera(float duration, float strength, float interval) {
        if (Mod::get()->getSettingValue<bool>("disable-shake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }
    void onEnter() {
        PlayLayer::onEnter();
        if (Mod::get()->getSettingValue<bool>("auto-safe-mode")) {
            Mod::get()->setSettingValue<bool>("safe-mode", true);
            Mod::get()->setSettingValue<bool>("noclip", false);
        }
        if (m_fields->added) return;
        auto director = CCDirector::get();
        auto win = director->getWinSize();

        // Attach the floating control to the full-screen scene, not PlayLayer.
        // PlayLayer can use a transformed gameplay coordinate space, which can
        // place an otherwise valid button off-screen on mobile.
        CCNode* scene = director->getRunningScene();
        if (!scene) scene = this->getParent();
        if (!scene) {
            log::error("Enclo Hacks: no scene available for floating button");
            return;
        }
        m_fields->overlayScene = scene;

        m_fields->panel = EncloHacksPanel::create();
        if (m_fields->panel) {
            m_fields->panel->setPosition({(win.width - 270.f) / 2.f, (win.height - 300.f) / 2.f});
            m_fields->panel->setVisible(false);
            scene->addChild(m_fields->panel, 10001);
        }

        m_fields->button = EncloFloatingButton::create(m_fields->panel);
        if (m_fields->button) {
            auto buttonSize = m_fields->button->getContentSize();
            m_fields->button->setPosition({
                win.width - buttonSize.width * .5f - 12.f,
                win.height * .5f
            });
            scene->addChild(m_fields->button, 10002);
            log::info("Enclo Hacks: floating circular button attached to gameplay scene");
        } else {
            log::error("Enclo Hacks: floating button could not be created");
        }
        m_fields->added = m_fields->button != nullptr;
    }
    void update(float dt) {
        PlayLayer::update(dt);
        if (!m_fields->overlayScene) return;
        bool enabled = Mod::get()->getSettingValue<bool>("hitbox-trail");
        if (!enabled) {
            if (m_fields->trail) m_fields->trail->clear();
            m_fields->trailPoints.clear();
            return;
        }
        if (!m_fields->trail) {
            m_fields->trail = CCDrawNode::create();
            if (m_fields->trail) m_fields->overlayScene->addChild(m_fields->trail, 10000);
        }
        if (!m_fields->trail || !m_player1) return;
        auto worldPos = m_player1->getParent()->convertToWorldSpace(m_player1->getPosition());
        auto scenePos = m_fields->overlayScene->convertToNodeSpace(worldPos);
        if (m_fields->trailPoints.empty() || scenePos.getDistanceSq(m_fields->trailPoints.back()) > 16.f) {
            m_fields->trailPoints.push_back(scenePos);
            if (m_fields->trailPoints.size() > 24) m_fields->trailPoints.erase(m_fields->trailPoints.begin());
        }
        m_fields->trail->clear();
        for (size_t i = 0; i < m_fields->trailPoints.size(); ++i) {
            float alpha = 0.12f + 0.55f * (static_cast<float>(i + 1) / m_fields->trailPoints.size());
            m_fields->trail->drawDot(m_fields->trailPoints[i], 5.f, ccc4f(0.65f, 0.25f, 1.f, alpha));
        }
    }
    void onExit() {
        if (m_fields->trail) { m_fields->trail->removeFromParentAndCleanup(true); m_fields->trail = nullptr; }
        m_fields->trailPoints.clear();
        if (m_fields->button) {
            m_fields->button->removeFromParentAndCleanup(true);
            m_fields->button = nullptr;
        }
        if (m_fields->panel) {
            m_fields->panel->removeFromParentAndCleanup(true);
            m_fields->panel = nullptr;
        }
        m_fields->overlayScene = nullptr;
        m_fields->added = false;
        PlayLayer::onExit();
    }
};

class $modify(EncloMenuLayer, MenuLayer) {
    struct Fields { bool added = false; EncloHacksPanel* panel = nullptr; };
    void onEnter() {
        MenuLayer::onEnter();
        if (m_fields->added) return;
        auto win = CCDirector::get()->getWinSize();
        auto icon = CCSprite::create("enclo-button.png"_spr);
        if (!icon) return;
        icon->setScale(.22f);
        auto button = CCMenuItemSpriteExtra::create(icon, this, menu_selector(EncloMenuLayer::onOpenHacks));
        button->setID("enclo-hacks-open"_spr);
        auto menu = CCMenu::createWithItem(button); menu->setPosition({0.f, 0.f});
        button->setPosition({win.width - 28.f, win.height - 65.f}); addChild(menu, 1000);
        m_fields->panel = EncloHacksPanel::create();
        if (m_fields->panel) {
            m_fields->panel->setPosition({(win.width - 270.f) / 2.f, (win.height - 190.f) / 2.f});
            m_fields->panel->setVisible(false); addChild(m_fields->panel, 1001);
        }
        m_fields->added = true;
    }
    void onOpenHacks(CCObject*) { if (m_fields->panel) m_fields->panel->setVisible(!m_fields->panel->isVisible()); }
};
