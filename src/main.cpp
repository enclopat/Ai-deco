#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>

using namespace geode::prelude;

// AI Deco 1.2 uses deterministic editor-side presets on selected objects.
class AIDecoPanel : public CCNode {
public:
    bool init(EditorUI* ui) {
        if (!CCNode::init()) return false;
        m_ui = ui;
        this->setContentSize({178.f, 196.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({178.f, 196.f});
        bg->setPosition({89.f, 98.f});
        this->addChild(bg);

        auto title = CCLabelBMFont::create("AI DECO", "goldFont.fnt");
        title->setScale(.48f);
        title->setPosition({89.f, 177.f});
        this->addChild(title);
        auto hint = CCLabelBMFont::create("Select objects, then choose a style", "bigFont.fnt");
        hint->setScale(.22f);
        hint->setPosition({89.f, 158.f});
        this->addChild(hint);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        this->addChild(menu);
        auto addButton = [&](char const* label, float x, float y, SEL_MenuHandler handler) {
            auto spr = ButtonSprite::create(label, "goldFont.fnt", "GJ_button_01.png", .46f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, handler);
            btn->setPosition({x, y});
            menu->addChild(btn);
        };
        addButton("Modern", 48.f, 126.f, menu_selector(AIDecoPanel::onModern));
        addButton("Glow", 132.f, 126.f, menu_selector(AIDecoPanel::onGlowStyle));
        addButton("Cyber", 48.f, 91.f, menu_selector(AIDecoPanel::onCyber));
        addButton("Hell", 132.f, 91.f, menu_selector(AIDecoPanel::onHell));
        addButton("Minimal", 48.f, 56.f, menu_selector(AIDecoPanel::onMinimal));
        addButton("Outline", 132.f, 56.f, menu_selector(AIDecoPanel::onOutlines));
        addButton("Close", 89.f, 20.f, menu_selector(AIDecoPanel::onClose));
        return true;
    }

    static AIDecoPanel* create(EditorUI* ui) {
        auto ret = new AIDecoPanel();
        if (ret && ret->init(ui)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void onModern(CCObject*) { applyPreset(ccc3(80, 170, 255), false); }
    void onGlowStyle(CCObject*) { applyPreset(ccc3(120, 210, 255), true); }
    void onCyber(CCObject*) { applyPreset(ccc3(0, 245, 220), true); }
    void onHell(CCObject*) { applyPreset(ccc3(255, 75, 35), true); }
    void onMinimal(CCObject*) { applyPreset(ccc3(220, 220, 220), false); }

    void onOutlines(CCObject*) {
        auto selected = selectedObjects();
        if (!selected) return;
        m_ui->createOutlines(selected);
        Notification::create("Outlines added", NotificationIcon::Success)->show();
    }
    void onClose(CCObject*) { this->setVisible(false); }

private:
    EditorUI* m_ui = nullptr;

    GameObjectArray* selectedObjects() {
        auto selected = m_ui ? m_ui->getSelectedObjects() : nullptr;
        if (!selected || selected->count() == 0) {
            Notification::create("Select objects in the editor first", NotificationIcon::Warning)->show();
            return nullptr;
        }
        return selected;
    }

    void applyPreset(ccColor3B tint, bool addGlow) {
        auto selected = selectedObjects();
        if (!selected) return;
        for (unsigned int i = 0; i < selected->count(); ++i) {
            auto obj = static_cast<GameObject*>(selected->objectAtIndex(i));
            if (obj) obj->setColor(tint);
        }
        if (addGlow) m_ui->createGlow();
        Notification::create(
            addGlow ? "Style colour and glow applied" : "Style colour applied",
            NotificationIcon::Success
        )->show();
    }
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
        m_fields->m_panel->setPosition({win.width - 131.f, win.height * .55f - 102.f});
        m_fields->m_panel->setVisible(false);
        this->addChild(m_fields->m_panel, 101);
        return true;
    }

    void onAIDecoToggle(CCObject*) {
        if (m_fields->m_panel) m_fields->m_panel->setVisible(!m_fields->m_panel->isVisible());
    }
};
