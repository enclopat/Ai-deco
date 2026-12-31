#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>

using namespace geode::prelude;

class EncloHacksPanel : public CCNode {
public:
    bool init() {
        if (!CCNode::init()) return false;
        setContentSize({270.f, 190.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({270.f, 190.f});
        bg->setPosition({135.f, 95.f});
        addChild(bg);
        auto title = CCLabelBMFont::create("ENCLO HACKS", "goldFont.fnt");
        title->setPosition({135.f, 166.f}); title->setScale(.65f); addChild(title);
        auto sub = CCLabelBMFont::create("have over 100+ hacks!", "bigFont.fnt");
        sub->setPosition({135.f, 143.f}); sub->setScale(.38f); addChild(sub);
        auto label = CCLabelBMFont::create("Disable Screen Shake", "bigFont.fnt");
        label->setAnchorPoint({0.f, .5f}); label->setPosition({25.f, 100.f}); label->setScale(.48f); addChild(label);
        auto toggle = CCMenuItemToggler::createWithStandardSprites(this, menu_selector(EncloHacksPanel::onShake), .8f);
        toggle->setPosition({225.f, 100.f});
        toggle->toggle(Mod::get()->getSettingValue<bool>("disable-shake"));
        auto menu = CCMenu::create(); menu->setPosition({0.f, 0.f}); menu->addChild(toggle); addChild(menu);
        auto note = CCLabelBMFont::create("More hacks are coming in updates.", "chatFont.fnt");
        note->setPosition({135.f, 65.f}); note->setScale(.42f); addChild(note);
        auto closeMenu = CCMenu::create(); closeMenu->setPosition({0.f, 0.f});
        auto close = CCMenuItemSpriteExtra::create(ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_06.png", .65f), this, menu_selector(EncloHacksPanel::onClose));
        close->setPosition({135.f, 25.f}); closeMenu->addChild(close); addChild(closeMenu);
        return true;
    }
    static EncloHacksPanel* create() {
        auto ret = new EncloHacksPanel();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }
    void onShake(CCObject* sender) {
        auto toggle = static_cast<CCMenuItemToggler*>(sender);
        Mod::get()->setSettingValue<bool>("disable-shake", toggle->isToggled());
    }
    void onClose(CCObject*) { setVisible(false); }
};

static CCNode* createEncloBall(CCObject* target, SEL_MenuHandler callback) {
    auto circle = CCDrawNode::create();
    circle->drawDot({22.f, 22.f}, 22.f, ccc4f(.12f, .12f, .16f, .92f));
    circle->drawDot({22.f, 22.f}, 19.f, ccc4f(.28f, .12f, .42f, 1.f));
    auto icon = CCSprite::create("GJ_hammerIcon_001.png");
    if (!icon) icon = CCSprite::create("GJ_infoIcon_001.png");
    if (icon) {
        icon->setPosition({22.f, 22.f});
        icon->setScale(.42f);
        circle->addChild(icon);
    }
    return CCMenuItemSpriteExtra::create(circle, target, callback);
}

class $modify(EncloPlayLayer, PlayLayer) {
    struct Fields { EncloHacksPanel* panel = nullptr; bool added = false; };
    void shakeCamera(float duration, float strength, float interval) {
        if (Mod::get()->getSettingValue<bool>("disable-shake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }
    void onEnter() {
        PlayLayer::onEnter();
        if (m_fields->added) return;
        auto win = CCDirector::get()->getWinSize();
        auto button = static_cast<CCMenuItem*>(createEncloBall(this, menu_selector(EncloPlayLayer::onOpenHacks)));
        button->setID("enclo-hacks-floating-ball"_spr);
        auto menu = CCMenu::createWithItem(button);
        menu->setPosition({0.f, 0.f});
        button->setPosition({win.width - 28.f, win.height - 75.f});
        addChild(menu, 10000);
        m_fields->panel = EncloHacksPanel::create();
        if (m_fields->panel) {
            m_fields->panel->setPosition({(win.width - 270.f) / 2.f, (win.height - 190.f) / 2.f});
            m_fields->panel->setVisible(false);
            addChild(m_fields->panel, 10001);
        }
        m_fields->added = true;
    }
    void onOpenHacks(CCObject*) {
        if (m_fields->panel) m_fields->panel->setVisible(!m_fields->panel->isVisible());
    }
};

class $modify(EncloMenuLayer, MenuLayer) {
    struct Fields { bool added = false; EncloHacksPanel* panel = nullptr; };
    void onEnter() {
        MenuLayer::onEnter();
        if (m_fields->added) return;
        auto win = CCDirector::get()->getWinSize();
        auto icon = CCSprite::create("GJ_hammerIcon_001.png");
        if (!icon) icon = CCSprite::create("GJ_play.png");
        if (!icon) return;
        icon->setScale(.55f);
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
