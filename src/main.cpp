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
            auto text = response.string().unwrapOr("The server returned an empty answer.");
            self->setAnswer(text);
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

class $modify(GDAILayer, CCLayer) {
    struct Fields {
        GDChatPanel* panel = nullptr;
        bool installed = false;
    };

    void onEnter() {
        CCLayer::onEnter();

        if (m_fields->installed) return;
        auto scene = CCDirector::get()->getRunningScene();
        if (!scene || this->getParent() != scene) return;

        auto win = CCDirector::get()->getWinSize();

        // Try both bundled icon resources. Do not mark this layer as installed
        // until the icon and menu have actually been created, so a later scene
        // entry can retry instead of permanently losing the button.
        auto sprite = CCSprite::create("gd-ai-logo.png");
        if (!sprite) sprite = CCSprite::create("gd-ai.png");
        if (!sprite) {
            log::warn("GD AI icon could not be loaded; will retry on the next menu entry");
            return;
        }
        sprite->setScale(.58f);
        sprite->setVisible(true);

        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(GDAILayer::onToggleGDAI)
        );
        button->setID("gd-ai-open-button"_spr);

        auto menu = CCMenu::createWithItem(button);
        menu->setID("gd-ai-menu-button"_spr);
        menu->setPosition({0.f, 0.f});
        button->setPosition({win.width - 27.f, win.height - 27.f});
        this->addChild(menu, 1000);
        m_fields->installed = true;

        m_fields->panel = GDChatPanel::create();
        if (m_fields->panel) {
            m_fields->panel->setPosition({
                (win.width - 300.f) / 2.f,
                (win.height - 230.f) / 2.f
            });
            m_fields->panel->setVisible(false);
            this->addChild(m_fields->panel, 1001);
        }
    }

    void onToggleGDAI(CCObject*) {
        if (m_fields->panel)
            m_fields->panel->setVisible(!m_fields->panel->isVisible());
    }
};
