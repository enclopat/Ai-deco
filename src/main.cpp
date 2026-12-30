#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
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


class RatedLevelsPanel : public CCNode {
public:
    bool init(LevelEditorLayer* layer) {
        if (!CCNode::init()) return false;
        m_layer = layer;
        setContentSize({210.f, 210.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({210.f, 210.f}); bg->setPosition({105.f,105.f}); addChild(bg);
        auto title = CCLabelBMFont::create("RATED LEVELS", "goldFont.fnt");
        title->setScale(.48f); title->setPosition({105.f,190.f}); addChild(title);
        m_levelLabel = CCLabelBMFont::create("Current level", "bigFont.fnt");
        m_levelLabel->setScale(.32f); m_levelLabel->setPosition({105.f,166.f}); addChild(m_levelLabel);
        auto menu=CCMenu::create(); menu->setPosition({0,0}); addChild(menu);
        auto add=[&](char const* text,float x,float y,SEL_MenuHandler fn){
            auto s=ButtonSprite::create(text,"goldFont.fnt","GJ_button_01.png",.43f);
            auto b=CCMenuItemSpriteExtra::create(s,this,fn); b->setPosition({x,y}); menu->addChild(b);
        };
        add("Difficulty",52,130,menu_selector(RatedLevelsPanel::cycleDifficulty));
        add("Stars",158,130,menu_selector(RatedLevelsPanel::cycleStars));
        add("Type",52,92,menu_selector(RatedLevelsPanel::cycleType));
        add("Save Rating",158,92,menu_selector(RatedLevelsPanel::saveRating));
        add("Close",105,35,menu_selector(RatedLevelsPanel::closePanel));
        m_info=CCLabelBMFont::create("", "bigFont.fnt"); m_info->setScale(.34f); m_info->setPosition({105,62}); addChild(m_info);
        updateLabels();
        return true;
    }
    static RatedLevelsPanel* create(LevelEditorLayer* layer) {
        auto p=new RatedLevelsPanel();
        if(p && p->init(layer)){p->autorelease();return p;}
        CC_SAFE_DELETE(p); return nullptr;
    }
    void cycleDifficulty(CCObject*) { m_difficulty=(m_difficulty+1)%10; updateLabels(); }
    void cycleStars(CCObject*) { m_stars=m_stars>=10?1:m_stars+1; updateLabels(); }
    void cycleType(CCObject*) { m_type=!m_type; updateLabels(); }
    void saveRating(CCObject*) {
        if (!m_layer || !m_layer->m_level) {
            Notification::create("Open a level in the editor first", NotificationIcon::Warning)->show(); return;
        }
        auto name=m_layer->m_level->m_levelName;
        if(name.empty()) name="Untitled";
        std::string key="rated-level-"+name;
        std::string value=std::to_string(m_difficulty)+"|"+std::to_string(m_stars)+"|"+(m_type?"Layout":"Decorated");
        Mod::get()->setSavedValue<std::string>(key,value);
        Notification::create("Your rating was saved on this device", NotificationIcon::Success)->show();
        updateLabels();
    }
    void closePanel(CCObject*) { setVisible(false); }
private:
    LevelEditorLayer* m_layer=nullptr;
    CCLabelBMFont* m_levelLabel=nullptr;
    CCLabelBMFont* m_info=nullptr;
    int m_difficulty=0;
    int m_stars=1;
    bool m_type=false;
    void updateLabels() {
        static char const* diffs[]={"Easy","Normal","Hard","Harder","Insane","Easy Demon","Medium Demon","Hard Demon","Insane Demon","Extreme Demon"};
        if(m_info) {
            auto s=std::string(diffs[m_difficulty])+"  |  "+std::to_string(m_stars)+" Stars\n"+(m_type?"Layout":"Decorated");
            m_info->setString(s.c_str());
        }
        if(m_levelLabel && m_layer && m_layer->m_level) {
            auto n=m_layer->m_level->m_levelName;
            m_levelLabel->setString(n.empty()?"Untitled level":n.c_str());
        }
    }
};

class $modify(AIDecoEditorUI, EditorUI) {
    struct Fields { AIDecoPanel* m_panel = nullptr; RatedLevelsPanel* m_ratedPanel = nullptr; };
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
        auto ratedSpr = ButtonSprite::create("Rated Levels", "goldFont.fnt", "GJ_button_02.png", .43f);
        auto ratedBtn = CCMenuItemSpriteExtra::create(ratedSpr, this, menu_selector(AIDecoEditorUI::onRatedToggle));
        ratedBtn->setPosition({win.width - 62.f, win.height * .55f - 42.f}); menu->addChild(ratedBtn);
        m_fields->m_ratedPanel = RatedLevelsPanel::create(editorLayer);
        m_fields->m_ratedPanel->setPosition({win.width - 150.f, win.height * .55f - 105.f});
        m_fields->m_ratedPanel->setVisible(false); addChild(m_fields->m_ratedPanel, 102);
        return true;
    }
    void onAIDecoToggle(CCObject*) {
        if (m_fields->m_ratedPanel) m_fields->m_ratedPanel->setVisible(false);
        if (m_fields->m_panel) m_fields->m_panel->setVisible(!m_fields->m_panel->isVisible());
    }
    void onRatedToggle(CCObject*) {
        if (m_fields->m_panel) m_fields->m_panel->setVisible(false);
        if (m_fields->m_ratedPanel) m_fields->m_ratedPanel->setVisible(!m_fields->m_ratedPanel->isVisible());
    }
};


class $modify(AIDecoCreatorLayer, CreatorLayer) {
    bool init() {
        if (!CreatorLayer::init()) return false;

        auto menu = this->getChildByID("creator-buttons-menu");
        if (!menu) return true;

        auto featured = menu->getChildByID("featured-button");
        if (!featured) return true;

        // Make room immediately to the right of Featured by shifting the
        // remaining buttons on that row one grid slot to the right.
        auto featuredPos = featured->getPosition();
        for (auto id : {"lists-button", "paths-button", "map-packs-button", "search-button"}) {
            if (auto item = menu->getChildByID(id)) {
                auto pos = item->getPosition();
                if (std::abs(pos.y - featuredPos.y) < 2.f) {
                    item->setPositionX(pos.x + 190.f);
                }
            }
        }

        auto sprite = ButtonSprite::create("Rated Levels", "goldFont.fnt", "GJ_button_01.png", .48f);
        // Add a large star badge above the label so the tile has a visible icon.
        auto ratedIcon = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        if (ratedIcon) {
            ratedIcon->setScale(.72f);
            ratedIcon->setPosition({sprite->getContentSize().width / 2.f,
                                    sprite->getContentSize().height + 34.f});
            sprite->addChild(ratedIcon, 5);
        }
        auto button = CCMenuItemSpriteExtra::create(
            sprite, this, menu_selector(AIDecoCreatorLayer::onRatedLevels)
        );
        button->setID("rated-levels-button"_spr);
        button->setPosition({featuredPos.x + 190.f, featuredPos.y});
        menu->addChild(button);
        return true;
    }

    void onRatedLevels(CCObject*) {
        auto win = CCDirector::get()->getWinSize();
        auto panel = CCNode::create();
        panel->setID("rated-levels-hub"_spr);
        panel->setContentSize({300.f, 190.f});
        panel->setPosition({(win.width - 300.f) / 2.f, (win.height - 190.f) / 2.f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({300.f, 190.f}); bg->setPosition({150.f, 95.f}); panel->addChild(bg);
        auto title = CCLabelBMFont::create("RATED LEVELS", "goldFont.fnt");
        title->setScale(.65f); title->setPosition({150.f, 160.f}); panel->addChild(title);
        auto info = CCLabelBMFont::create("Your personal level rating hub", "bigFont.fnt");
        info->setScale(.38f); info->setPosition({150.f, 126.f}); panel->addChild(info);
        auto detail = CCLabelBMFont::create("Open a level page and tap the star button\nto rate it. Your ratings stay on this device.", "bigFont.fnt");
        detail->setScale(.34f); detail->setPosition({150.f, 91.f}); panel->addChild(detail);
        auto closeSpr = ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_01.png", .55f);
        auto close = CCMenuItemSpriteExtra::create(closeSpr, panel, menu_selector(AIDecoCreatorLayer::closeRatedHub));
        auto menu = CCMenu::createWithItem(close); menu->setPosition({150.f, 28.f}); panel->addChild(menu);
        addChild(panel, 999);
    }
    void closeRatedHub(CCObject* sender) {
        if (auto node = static_cast<CCNode*>(sender)->getParent()->getParent()) node->removeFromParent();
    }
};


class $modify(RatedLevelsInfoLayer, LevelInfoLayer) {
    struct Fields { CCNode* m_ratingMenu = nullptr; int m_diff = 0; int m_stars = 1; };
    bool init(GJGameLevel* level, bool challenge) {
        if (!LevelInfoLayer::init(level, challenge)) return false;
        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        addChild(menu, 90);
        auto icon = CCSprite::createWithSpriteFrameName("GJ_starBtn_001.png");
        if (!icon) icon = CCSprite::createWithSpriteFrameName("GJ_star_001.png");
        if (!icon) icon = CCSprite::create("GJ_starBtn_001.png");
        if (icon) {
            icon->setScale(.72f);
            auto button = CCMenuItemSpriteExtra::create(icon, this, menu_selector(RatedLevelsInfoLayer::onOpenRating));
            button->setPosition({CCDirector::get()->getWinSize().width * .09f,
                                 CCDirector::get()->getWinSize().height * .57f});
            button->setID("rated-levels-rate-button"_spr);
            menu->addChild(button);
        }
        return true;
    }
    void onOpenRating(CCObject*) {
        if (m_fields->m_ratingMenu) {
            m_fields->m_ratingMenu->setVisible(!m_fields->m_ratingMenu->isVisible());
            return;
        }
        auto win = CCDirector::get()->getWinSize();
        auto panel = CCNode::create();
        panel->setContentSize({220.f, 190.f});
        panel->setPosition({win.width * .08f, win.height * .35f});
        auto bg = CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({220.f, 190.f}); bg->setPosition({110.f,95.f}); panel->addChild(bg);
        auto title = CCLabelBMFont::create("RATE THIS LEVEL", "goldFont.fnt");
        title->setScale(.42f); title->setPosition({110.f,166.f}); panel->addChild(title);
        auto diff = CCLabelBMFont::create("Difficulty: Easy", "bigFont.fnt");
        diff->setScale(.34f); diff->setPosition({110.f,135.f}); diff->setID("rated-difficulty-label"); panel->addChild(diff);
        auto stars = CCLabelBMFont::create("Stars: 1", "bigFont.fnt");
        stars->setScale(.34f); stars->setPosition({110.f,107.f}); stars->setID("rated-stars-label"); panel->addChild(stars);
        auto menu = CCMenu::create(); menu->setPosition({0.f,0.f}); panel->addChild(menu);
        auto add = [&](char const* label, float x, float y, SEL_MenuHandler fn) {
            auto spr = ButtonSprite::create(label, "goldFont.fnt", "GJ_button_01.png", .38f);
            auto btn = CCMenuItemSpriteExtra::create(spr, this, fn); btn->setPosition({x,y}); menu->addChild(btn);
        };
        add("Difficulty", 55.f, 72.f, menu_selector(RatedLevelsInfoLayer::onCycleDifficulty));
        add("Stars", 165.f, 72.f, menu_selector(RatedLevelsInfoLayer::onCycleStars));
        add("Save", 55.f, 35.f, menu_selector(RatedLevelsInfoLayer::onSaveRating));
        add("Close", 165.f, 35.f, menu_selector(RatedLevelsInfoLayer::onCloseRating));
        addChild(panel, 100);
        m_fields->m_ratingMenu = panel;
    }
    void onCycleDifficulty(CCObject*) {
        m_fields->m_diff = (m_fields->m_diff + 1) % 10;
        static char const* names[] = {"Easy","Normal","Hard","Harder","Insane","Easy Demon","Medium Demon","Hard Demon","Insane Demon","Extreme Demon"};
        if (m_fields->m_ratingMenu) if (auto label = typeinfo_cast<CCLabelBMFont*>(m_fields->m_ratingMenu->getChildByID("rated-difficulty-label")))
            label->setString((std::string("Difficulty: ") + names[m_fields->m_diff]).c_str());
    }
    void onCycleStars(CCObject*) {
        m_fields->m_stars = m_fields->m_stars >= 10 ? 1 : m_fields->m_stars + 1;
        if (m_fields->m_ratingMenu) if (auto label = typeinfo_cast<CCLabelBMFont*>(m_fields->m_ratingMenu->getChildByID("rated-stars-label")))
            label->setString(("Stars: " + std::to_string(m_fields->m_stars)).c_str());
    }
    void onSaveRating(CCObject*) {
        if (!m_level) return;
        auto key = std::string("rated-level-") + m_level->m_levelName;
        static char const* names[] = {"Easy","Normal","Hard","Harder","Insane","Easy Demon","Medium Demon","Hard Demon","Insane Demon","Extreme Demon"};
        auto value = std::string(names[m_fields->m_diff]) + "|" + std::to_string(m_fields->m_stars);
        Mod::get()->setSavedValue<std::string>(key, value);
        Notification::create("Local rating saved", NotificationIcon::Success)->show();
    }
    void onCloseRating(CCObject*) {
        if (m_fields->m_ratingMenu) m_fields->m_ratingMenu->setVisible(false);
    }
};


class $modify(RatedLevelsRewardLayer, PlayLayer) {
    void levelComplete() {
        PlayLayer::levelComplete();
        if (!m_level) return;
        auto levelKey = m_level->m_levelName;
        auto key = std::string("rated-level-") + levelKey;
        auto rating = Mod::get()->getSavedValue<std::string>(key, "");
        if (rating.empty()) return;
        auto paidKey = std::string("circle-reward-claimed-") + levelKey;
        if (Mod::get()->getSavedValue<bool>(paidKey, false)) return;
        int difficulty = 0;
        auto split = rating.find('|');
        auto difficultyName = rating.substr(0, split);
        static char const* names[] = {"Easy","Normal","Hard","Harder","Insane","Easy Demon","Medium Demon","Hard Demon","Insane Demon","Extreme Demon"};
        for (int i = 0; i < 10; ++i) if (difficultyName == names[i]) difficulty = i;
        static int rewards[] = {10,15,20,30,40,50,60,75,90,100};
        int reward = rewards[difficulty];
        int balance = Mod::get()->getSavedValue<int>("circles", 0);
        Mod::get()->setSavedValue<int>("circles", balance + reward);
        Mod::get()->setSavedValue<bool>(paidKey, true);
        Notification::create((std::string("+") + std::to_string(reward) + " Circles!").c_str(), NotificationIcon::Success)->show();
    }
};
