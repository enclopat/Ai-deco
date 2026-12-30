#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

class AIDecoPanel : public CCNode {
public:
    bool init(EditorUI* ui) {
        if (!CCNode::init()) return false;
        m_ui = ui;
        this->setContentSize({150.f, 112.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({150.f, 112.f});
        bg->setPosition({75.f, 56.f});
        this->addChild(bg);
        auto title = CCLabelBMFont::create("AI DECO 1.1", "goldFont.fnt");
        title->setScale(.42f);
        title->setPosition({75.f, 94.f});
        this->addChild(title);
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu);
        auto addButton = [&](char const* label, float y, SEL_MenuHandler handler) {
            auto spr = ButtonSprite::create(label, "goldFont.fnt", "GJ_button_01.png", .48f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, handler);
            btn->setPosition({75.f, y});
            menu->addChild(btn);
        };
        addButton("Add Glow", 68.f, menu_selector(AIDecoPanel::onGlow));
        addButton("Outlines", 40.f, menu_selector(AIDecoPanel::onOutlines));
        addButton("Close", 12.f, menu_selector(AIDecoPanel::onClose));
        return true;
    }
    static AIDecoPanel* create(EditorUI* ui) {
        auto ret = new AIDecoPanel();
        if (ret && ret->init(ui)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
    void onGlow(CCObject*) {
        auto selected = m_ui ? m_ui->getSelectedObjects() : nullptr;
        if (!selected || selected->count() == 0) {
            Notification::create("Select objects first", NotificationIcon::Warning)->show();
            return;
        }
        m_ui->createGlow();
        Notification::create("Glow created for selected objects", NotificationIcon::Success)->show();
    }
    void onOutlines(CCObject*) {
        auto selected = m_ui ? m_ui->getSelectedObjects() : nullptr;
        if (!selected || selected->count() == 0) {
            Notification::create("Select objects first", NotificationIcon::Warning)->show();
            return;
        }
        m_ui->createOutlines(selected);
        Notification::create("Outline decoration generated", NotificationIcon::Success)->show();
    }
    void onClose(CCObject*) { this->setVisible(false); }
private:
    EditorUI* m_ui = nullptr;
};

class $modify(AIDecoEditorUI, EditorUI) {
    struct Fields { AIDecoPanel* m_panel = nullptr; };
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("ai-deco-editor-menu"_spr);
        menu->setPosition({0.f, 0.f});
        this->addChild(menu, 100);
        auto spr = ButtonSprite::create("AI Deco", "goldFont.fnt", "GJ_button_01.png", .48f);
        auto button = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(AIDecoEditorUI::onAIDecoToggle)
        );
        button->setPosition({win.width - 42.f, win.height * .55f});
        button->setID("ai-deco-tab"_spr);
        menu->addChild(button);
        m_fields->m_panel = AIDecoPanel::create(this);
        m_fields->m_panel->setPosition({win.width - 117.f, win.height * .55f - 65.f});
        m_fields->m_panel->setVisible(false);
        this->addChild(m_fields->m_panel, 101);
        return true;
    }
    void onAIDecoToggle(CCObject*) {
        if (m_fields->m_panel) m_fields->m_panel->setVisible(!m_fields->m_panel->isVisible());
    }
};
