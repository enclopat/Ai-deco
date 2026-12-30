#include <Geode/Geode.hpp>
#include <Geode/modify/CCLayer.hpp>
#include <Geode/utils/web.hpp>

using namespace geode::prelude;

class GDChatPanel : public CCNode, public TextInputDelegate {
public:
    bool init() {
        if (!CCNode::init()) return false;
        setContentSize({300.f, 230.f});

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({300.f, 230.f});
        bg->setPosition({150.f, 115.f});
        addChild(bg);

        auto title = CCLabelBMFont::create("GD AI", "goldFont.fnt");
        title->setPosition({150.f, 207.f});
        title->setScale(.7f);
        addChild(title);

        auto hint = CCLabelBMFont::create("Ask about Geometry Dash", "bigFont.fnt");
        hint->setPosition({150.f, 184.f});
        hint->setScale(.38f);
        addChild(hint);

        m_input = CCTextInputNode::create(260.f, 30.f, "Type your question...", "bigFont.fnt");
        m_input->setPosition({150.f, 148.f});
        m_input->setDelegate(this);
        addChild(m_input);

        m_answer = CCLabelBMFont::create("GD AI answers appear here.", "chatFont.fnt");
        m_answer->setPosition({150.f, 95.f});
        m_answer->setScale(.42f);
        m_answer->setWidth(270.f);
        m_answer->setAlignment(kCCTextAlignmentCenter);
        addChild(m_answer);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        addChild(menu);

        auto sendSprite = ButtonSprite::create("Ask", "goldFont.fnt", "GJ_button_01.png", .65f);
        auto send = CCMenuItemSpriteExtra::create(sendSprite, this, menu_selector(GDChatPanel::onAsk));
        send->setPosition({105.f, 25.f});
        menu->addChild(send);

        auto closeSprite = ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_06.png", .65f);
        auto close = CCMenuItemSpriteExtra::create(closeSprite, this, menu_selector(GDChatPanel::onClose));
        close->setPosition({205.f, 25.f});
        menu->addChild(close);
        return true;
    }

    static GDChatPanel* create() {
        auto ret = new GDChatPanel();
        if (ret && ret->init()) { ret->autorelease(); return ret; }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void textChanged(CCTextInputNode* input) override {}

    void onAsk(CCObject*) {
        auto question = m_input ? m_input->getString() : "";
        if (question.empty()) {
            setAnswer("Type a question first.");
            return;
        }

        auto endpoint = Mod::get()->getSettingValue<std::string>("server-url");
        if (endpoint.empty()) {
            setAnswer("Setup needed: add your secure AI Server URL in GD AI settings.");
            return;
        }

        setAnswer("Thinking...");
        matjson::Value body = matjson::Value::object();
        body["question"] = question;
        body["game"] = "Geometry Dash";
        body["client"] = "GD AI";

        auto request = web::WebRequest()
            .header("Content-Type", "application/json")
            .bodyJSON(body);

        Ref<GDChatPanel> self(this);
        async::spawn(request.post(endpoint), [self](web::WebResponse response) {
            if (!self) return;
            if (!response.ok()) {
                self->setAnswer("The AI server returned an error. Check the server URL and try again.");
                return;
            }
            auto answer = response.string().unwrapOr("The server returned an empty answer.");
            self->setAnswer(answer);
        });
    }

    void onClose(CCObject*) { setVisible(false); }

private:
    CCTextInputNode* m_input = nullptr;
    CCLabelBMFont* m_answer = nullptr;

    void setAnswer(std::string const& text) {
        if (m_answer) m_answer->setString(text.c_str());
    }
};

// Adds the small GD AI shortcut to menu layers that contain a real multi-button menu.
class $modify(GDAIAllMenus, CCLayer) {
    void onEnter() {
        CCLayer::onEnter();

        if (getChildByID("gd-ai-shortcut-menu"_spr)) return;

        bool hasMenu = false;
        auto children = getChildren();
        if (children) {
            for (unsigned int i = 0; i < children->count(); i++) {
                auto node = typeinfo_cast<CCMenu*>(children->objectAtIndex(i));
                if (node && node->getChildrenCount() >= 2) {
                    hasMenu = true;
                    break;
                }
            }
        }
        if (!hasMenu) return;

        auto iconPath = Mod::get()->getResourcesDir() / "gd-ai.png";
        auto icon = CCSprite::create(iconPath.string().c_str());
        if (!icon) {
            log::warn("GD AI icon resource could not be loaded");
            return;
        }

        auto menu = CCMenu::create();
        menu->setID("gd-ai-shortcut-menu"_spr);
        menu->setPosition({0.f, 0.f});
        addChild(menu, 999);

        auto button = CCMenuItemSpriteExtra::create(
            icon, this, menu_selector(GDAIAllMenus::onToggleGDAI)
        );
        button->setScale(.24f);
        auto win = CCDirector::get()->getWinSize();
        button->setPosition({win.width - 32.f, win.height - 32.f});
        menu->addChild(button);

        auto panel = GDChatPanel::create();
        if (panel) {
            panel->setID("gd-ai-chat-panel"_spr);
            panel->setPosition({
                (win.width - 300.f) / 2.f,
                (win.height - 230.f) / 2.f
            });
            panel->setVisible(false);
            addChild(panel, 1000);
        }
    }

    void onToggleGDAI(CCObject*) {
        auto panel = getChildByID("gd-ai-chat-panel"_spr);
        if (panel) panel->setVisible(!panel->isVisible());
    }
};
