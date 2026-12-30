#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <unordered_map>

using namespace geode::prelude;

class AIDecoPanel : public CCNode {
public:
    bool init(EditorUI* ui) {
        if (!CCNode::init()) return false;
        m_ui = ui;
        setContentSize({196.f, 250.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({196.f, 250.f});
        bg->setPosition({98.f, 125.f});
        addChild(bg);

        auto title = CCLabelBMFont::create("AI DECO", "goldFont.fnt");
        title->setScale(.5f); title->setPosition({98.f, 230.f}); addChild(title);
        auto hint = CCLabelBMFont::create("Choose a style, preview, then apply", "bigFont.fnt");
        hint->setScale(.23f); hint->setPosition({98.f, 210.f}); addChild(hint);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f}); addChild(menu);
        auto addButton = [&](char const* label, float x, float y, SEL_MenuHandler handler) {
            auto spr = ButtonSprite::create(label, "goldFont.fnt", "GJ_button_01.png", .46f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, handler);
            btn->setPosition({x, y}); menu->addChild(btn);
        };
        addButton("Modern", 49.f, 177.f, menu_selector(AIDecoPanel::onModern));
        addButton("Glow", 147.f, 177.f, menu_selector(AIDecoPanel::onGlowStyle));
        addButton("Cyber", 49.f, 145.f, menu_selector(AIDecoPanel::onCyber));
        addButton("Hell", 147.f, 145.f, menu_selector(AIDecoPanel::onHell));
        addButton("Realistic", 49.f, 113.f, menu_selector(AIDecoPanel::onRealistic));
        addButton("Minimal", 147.f, 113.f, menu_selector(AIDecoPanel::onMinimal));
        addButton("Intensity", 49.f, 78.f, menu_selector(AIDecoPanel::onIntensity));
        addButton("Preview", 147.f, 78.f, menu_selector(AIDecoPanel::onPreview));
        addButton("Apply", 49.f, 43.f, menu_selector(AIDecoPanel::onApply));
        addButton("Undo", 147.f, 43.f, menu_selector(AIDecoPanel::onUndo));
        addButton("Outline", 49.f, 12.f, menu_selector(AIDecoPanel::onOutlines));
        addButton("Close", 147.f, 12.f, menu_selector(AIDecoPanel::onClose));
        return true;
    }

    static AIDecoPanel* create(EditorUI* ui) {
        auto ret = new AIDecoPanel();
        if (ret && ret->init(ui)) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret); return nullptr;
    }

    void onModern(CCObject*) { setStyle(ccc3(80, 170, 255), false); }
    void onGlowStyle(CCObject*) { setStyle(ccc3(120, 210, 255), true); }
    void onCyber(CCObject*) { setStyle(ccc3(0, 245, 220), true); }
    void onHell(CCObject*) { setStyle(ccc3(255, 75, 35), true); }
    void onRealistic(CCObject*) { setStyle(ccc3(170, 145, 105), false); }
    void onMinimal(CCObject*) { setStyle(ccc3(220, 220, 220), false); }

    void onIntensity(CCObject*) {
        m_intensity = m_intensity >= 1.f ? .5f : (m_intensity >= .75f ? 1.f : .75f);
        auto label = m_intensity < .75f ? "Intensity: Low" :
                     (m_intensity < 1.f ? "Intensity: Medium" : "Intensity: High");
        Notification::create(label, NotificationIcon::Info)->show();
    }
    void onPreview(CCObject*) { applyStyle(true); }
    void onApply(CCObject*) {
        applyStyle(false);
        m_original.clear();
        m_previewed = false;
    }
    void onUndo(CCObject*) {
        if (m_original.empty()) {
            Notification::create("Nothing to undo", NotificationIcon::Warning)->show(); return;
        }
        for (auto const& entry : m_original) if (entry.first) entry.first->setColor(entry.second);
        m_original.clear(); m_previewed = false;
        Notification::create("Preview reverted", NotificationIcon::Success)->show();
    }
    void onOutlines(CCObject*) {
        auto selected = selectedObjects(); if (!selected) return;
        m_ui->createOutlines(selected);
        Notification::create("Outlines added", NotificationIcon::Success)->show();
    }
    void onClose(CCObject*) { setVisible(false); }

private:
    EditorUI* m_ui = nullptr;
    ccColor3B m_styleColor = ccc3(80, 170, 255);
    bool m_addGlow = false;
    bool m_previewed = false;
    float m_intensity = 1.f;
    std::unordered_map<GameObject*, ccColor3B> m_original;

    CCArray* selectedObjects() {
        auto selected = m_ui ? m_ui->getSelectedObjects() : nullptr;
        if (!selected || selected->count() == 0) {
            Notification::create("Select objects in the editor first", NotificationIcon::Warning)->show();
            return nullptr;
        }
        return selected;
    }
    void setStyle(ccColor3B color, bool glow) {
        m_styleColor = color; m_addGlow = glow;
        Notification::create("Style selected", NotificationIcon::Info)->show();
    }
    void applyStyle(bool preview) {
        auto selected = selectedObjects(); if (!selected) return;
        for (unsigned int i = 0; i < selected->count(); ++i) {
            auto obj = static_cast<GameObject*>(selected->objectAtIndex(i));
            if (!obj) continue;
            if (!m_original.count(obj)) m_original.emplace(obj, obj->getColor());
            auto scale = [this](GLubyte c) -> GLubyte {
                return static_cast<GLubyte>(std::min(255.f, c * m_intensity));
            };
            obj->setColor(ccc3(scale(m_styleColor.r), scale(m_styleColor.g), scale(m_styleColor.b)));
        }
        if (!preview && m_addGlow) m_ui->createGlow();
        m_previewed = preview;
        Notification::create(preview ? "Preview shown - Apply or Undo" : "Style applied",
                             NotificationIcon::Success)->show();
    }
};

class $modify(AIDecoEditorUI, EditorUI) {
    struct Fields { AIDecoPanel* m_panel = nullptr; };
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;
        auto win = CCDirector::get()->getWinSize();
        auto menu = CCMenu::create();
        menu->setID("ai-deco-editor-menu"_spr); menu->setPosition({0.f, 0.f});
        addChild(menu, 100);
        auto spr = ButtonSprite::create("AI Deco", "goldFont.fnt", "GJ_button_01.png", .48f);
        auto button = CCMenuItemSpriteExtra::create(spr, this, menu_selector(AIDecoEditorUI::onAIDecoToggle));
        button->setPosition({win.width - 42.f, win.height * .55f});
        button->setID("ai-deco-tab"_spr); menu->addChild(button);
        m_fields->m_panel = AIDecoPanel::create(this);
        m_fields->m_panel->setPosition({win.width - 141.f, win.height * .55f - 125.f});
        m_fields->m_panel->setVisible(false); addChild(m_fields->m_panel, 101);
        return true;
    }
    void onAIDecoToggle(CCObject*) {
        if (m_fields->m_panel) m_fields->m_panel->setVisible(!m_fields->m_panel->isVisible());
    }
};
