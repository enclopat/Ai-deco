#include <Geode/Geode.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <algorithm>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class EncloHacksPanel : public CCNode {
public:
    bool init() {
        if (!CCNode::init()) return false;
        setContentSize({270.f, 220.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({270.f, 220.f});
        bg->setPosition({135.f, 110.f});
        addChild(bg);
        auto title = CCLabelBMFont::create("ENCLO HACKS", "goldFont.fnt");
        title->setPosition({135.f, 196.f}); title->setScale(.65f); addChild(title);
        auto sub = CCLabelBMFont::create("have over 100+ hacks!", "bigFont.fnt");
        sub->setPosition({135.f, 173.f}); sub->setScale(.38f); addChild(sub);
        auto label = CCLabelBMFont::create("Disable Screen Shake", "bigFont.fnt");
        label->setAnchorPoint({0.f, .5f}); label->setPosition({25.f, 125.f}); label->setScale(.48f); addChild(label);
        auto toggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(EncloHacksPanel::onShake), .8f);
        toggle->setPosition({225.f, 125.f});
        toggle->toggle(Mod::get()->getSettingValue<bool>("disable-shake"));
        auto menu = CCMenu::create(); menu->setPosition({0.f, 0.f}); menu->addChild(toggle); addChild(menu);
        auto noclipLabel = CCLabelBMFont::create("Noclip", "bigFont.fnt");
        noclipLabel->setAnchorPoint({0.f, .5f}); noclipLabel->setPosition({25.f, 85.f});
        noclipLabel->setScale(.55f); noclipLabel->setColor(ccc3(255, 65, 65)); addChild(noclipLabel);
        auto noclipToggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(EncloHacksPanel::onNoclip), .8f);
        noclipToggle->setPosition({225.f, 85.f}); noclipToggle->toggle(Mod::get()->getSettingValue<bool>("noclip"));
        menu->addChild(noclipToggle);
        auto note = CCLabelBMFont::create("Red = cheat hack", "chatFont.fnt");
        note->setPosition({135.f, 52.f}); note->setScale(.42f); addChild(note);
        auto closeMenu = CCMenu::create(); closeMenu->setPosition({0.f, 0.f});
        auto close = CCMenuItemSpriteExtra::create(ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_06.png", .65f), this, menu_selector(EncloHacksPanel::onClose));
        close->setPosition({135.f, 23.f}); closeMenu->addChild(close); addChild(closeMenu);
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
        Mod::get()->setSettingValue<bool>("noclip", static_cast<CCMenuItemToggler*>(sender)->isToggled());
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
    };
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip")) return;
        PlayLayer::destroyPlayer(player, object);
    }
    void shakeCamera(float duration, float strength, float interval) {
        if (Mod::get()->getSettingValue<bool>("disable-shake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }
    void onEnter() {
        PlayLayer::onEnter();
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
            m_fields->panel->setPosition({(win.width - 270.f) / 2.f, (win.height - 220.f) / 2.f});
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
    void onExit() {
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
