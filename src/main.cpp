#include <Geode/Geode.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <algorithm>
#include <string>
#include <vector>

using namespace geode::prelude;

namespace {
    bool safeModeEnabled() {
        return Mod::get()->getSettingValue<bool>("safe-mode");
    }

    void disableCheatSettings() {
        Mod::get()->setSettingValue<bool>("noclip", false);
        Mod::get()->setSettingValue<bool>("icon-hack", false);
        Mod::get()->setSettingValue<bool>("jump-hack", false);
        Mod::get()->setSettingValue<bool>("auto-collect-coins", false);
        Mod::get()->setSettingValue<bool>("custom-reward", false);
    }

    bool isCoinObject(GameObject* object) {
        return object && (
            object->m_objectType == GameObjectType::UserCoin ||
            object->m_objectType == GameObjectType::SecretCoin
        );
    }
}

class EncloHacksPanel : public CCNode {
protected:
    CCMenuItemToggler* m_noclipToggle = nullptr;
    CCMenuItemToggler* m_iconHackToggle = nullptr;
    CCMenuItemToggler* m_jumpHackToggle = nullptr;
    CCMenuItemToggler* m_autoCoinsToggle = nullptr;
    CCMenuItemToggler* m_rewardToggle = nullptr;

    void setCheatToggle(char const* key, CCObject* sender, CCMenuItemToggler* toggle) {
        bool enabled = static_cast<CCMenuItemToggler*>(sender)->isToggled();
        if (enabled && safeModeEnabled()) {
            enabled = false;
            if (toggle) toggle->toggle(false);
        }
        Mod::get()->setSettingValue<bool>(key, enabled);
    }

public:
    bool init() {
        if (!CCNode::init()) return false;

        constexpr float panelWidth = 280.f;
        constexpr float panelHeight = 470.f;
        setContentSize({panelWidth, panelHeight});

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        if (!bg) return false;
        bg->setContentSize({panelWidth, panelHeight});
        bg->setPosition({panelWidth * .5f, panelHeight * .5f});
        addChild(bg);

        auto title = CCLabelBMFont::create("ENCLO HACKS", "goldFont.fnt");
        title->setPosition({panelWidth * .5f, 438.f});
        title->setScale(.68f);
        addChild(title);

        auto sub = CCLabelBMFont::create("have over 100+ hacks!", "bigFont.fnt");
        sub->setPosition({panelWidth * .5f, 416.f});
        sub->setScale(.39f);
        addChild(sub);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        addChild(menu);

        auto addToggle = [&](char const* text, float y, bool value, SEL_MenuHandler handler, bool red = false) -> CCMenuItemToggler* {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            if (label) {
                label->setAnchorPoint({0.f, .5f});
                label->setPosition({18.f, y});
                label->setScale(.39f);
                if (red) label->setColor(ccc3(255, 65, 65));
                addChild(label);
            }

            auto toggle = CCMenuItemToggler::createWithStandardSprites(this, handler, .72f);
            if (!toggle) return nullptr;
            toggle->setPosition({248.f, y});
            toggle->toggle(value);
            menu->addChild(toggle);
            return toggle;
        };

        addToggle("Safe Mode", 385.f, Mod::get()->getSettingValue<bool>("safe-mode"), menu_selector(EncloHacksPanel::onSafeMode));
        addToggle("Auto Safe Mode", 352.f, Mod::get()->getSettingValue<bool>("auto-safe-mode"), menu_selector(EncloHacksPanel::onAutoSafeMode));
        addToggle("Hitbox Trail", 319.f, Mod::get()->getSettingValue<bool>("hitbox-trail"), menu_selector(EncloHacksPanel::onHitboxTrail));
        addToggle("Disable Screen Shake", 286.f, Mod::get()->getSettingValue<bool>("disable-shake"), menu_selector(EncloHacksPanel::onShake));
        m_noclipToggle = addToggle("Noclip", 253.f, Mod::get()->getSettingValue<bool>("noclip"), menu_selector(EncloHacksPanel::onNoclip), true);
        m_iconHackToggle = addToggle("Icon Hack", 220.f, Mod::get()->getSettingValue<bool>("icon-hack"), menu_selector(EncloHacksPanel::onIconHack), true);
        m_jumpHackToggle = addToggle("Jump Hack", 187.f, Mod::get()->getSettingValue<bool>("jump-hack"), menu_selector(EncloHacksPanel::onJumpHack), true);
        m_autoCoinsToggle = addToggle("Auto Collect Coins", 154.f, Mod::get()->getSettingValue<bool>("auto-collect-coins"), menu_selector(EncloHacksPanel::onAutoCoins), true);
        addToggle("Coins Tracer", 121.f, Mod::get()->getSettingValue<bool>("coins-tracer"), menu_selector(EncloHacksPanel::onCoinsTracer));
        m_rewardToggle = addToggle("Custom Reward", 88.f, Mod::get()->getSettingValue<bool>("custom-reward"), menu_selector(EncloHacksPanel::onCustomReward), true);

        auto note = CCLabelBMFont::create("Red = cheat hack", "chatFont.fnt");
        if (note) {
            note->setPosition({panelWidth * .5f, 61.f});
            note->setScale(.39f);
            addChild(note);
        }

        auto rewardNote = CCLabelBMFont::create("Reward amounts: Geode mod settings", "chatFont.fnt");
        if (rewardNote) {
            rewardNote->setPosition({panelWidth * .5f, 43.f});
            rewardNote->setScale(.32f);
            addChild(rewardNote);
        }

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({0.f, 0.f});
        auto close = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_06.png", .58f),
            this,
            menu_selector(EncloHacksPanel::onClose)
        );
        close->setPosition({panelWidth * .5f, 15.f});
        closeMenu->addChild(close);
        addChild(closeMenu);

        return true;
    }

    static EncloHacksPanel* create() {
        auto ret = new EncloHacksPanel();
        if (ret && ret->init()) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    void onSafeMode(CCObject* sender) {
        bool enabled = static_cast<CCMenuItemToggler*>(sender)->isToggled();
        Mod::get()->setSettingValue<bool>("safe-mode", enabled);
        if (enabled) {
            disableCheatSettings();
            if (m_noclipToggle) m_noclipToggle->toggle(false);
            if (m_iconHackToggle) m_iconHackToggle->toggle(false);
            if (m_jumpHackToggle) m_jumpHackToggle->toggle(false);
            if (m_autoCoinsToggle) m_autoCoinsToggle->toggle(false);
            if (m_rewardToggle) m_rewardToggle->toggle(false);
        }
    }

    void onAutoSafeMode(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("auto-safe-mode", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onHitboxTrail(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("hitbox-trail", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onShake(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("disable-shake", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onNoclip(CCObject* sender) {
        setCheatToggle("noclip", sender, m_noclipToggle);
    }

    void onIconHack(CCObject* sender) {
        setCheatToggle("icon-hack", sender, m_iconHackToggle);
    }

    void onJumpHack(CCObject* sender) {
        setCheatToggle("jump-hack", sender, m_jumpHackToggle);
    }

    void onAutoCoins(CCObject* sender) {
        setCheatToggle("auto-collect-coins", sender, m_autoCoinsToggle);
    }

    void onCoinsTracer(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("coins-tracer", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onCustomReward(CCObject* sender) {
        setCheatToggle("custom-reward", sender, m_rewardToggle);
    }

    void onClose(CCObject*) {
        setVisible(false);
    }
};

// The actual Geode circular button stays draggable and opens the panel.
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
        if (ret && ret->init(panel)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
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
        if (!isVisible() || !isRunning() || !getParent()) return false;
        auto local = convertTouchToNodeSpace(touch);
        if (!CCRect(0.f, 0.f, getContentSize().width, getContentSize().height).containsPoint(local)) return false;
        m_touching = true;
        m_moved = false;
        auto parentPoint = getParent()->convertToNodeSpace(touch->getLocation());
        m_offset = parentPoint - getPosition();
        return true;
    }

    void ccTouchMoved(CCTouch* touch, CCEvent*) override {
        if (!m_touching || !getParent()) return;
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

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_touching = false;
    }
};

class $modify(EncloPlayLayer, PlayLayer) {
    struct Fields {
        EncloHacksPanel* panel = nullptr;
        EncloFloatingButton* button = nullptr;
        CCNode* overlayScene = nullptr;
        CCDrawNode* hitboxTrail = nullptr;
        CCDrawNode* coinTracer = nullptr;
        std::vector<CCPoint> trailPoints;
        std::vector<EffectGameObject*> coins;
        bool added = false;
        bool jumpButtonHeld = false;
        bool customRewardGiven = false;
        bool autoSafeForced = false;
        bool previousSafeMode = false;
    };

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip") && !safeModeEnabled()) return;
        PlayLayer::destroyPlayer(player, object);
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (Mod::get()->getSettingValue<bool>("disable-shake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        bool isJumpInput = isPlayer1 && button == static_cast<int>(PlayerButton::Jump);
        bool newJumpPress = isJumpInput && down && !m_fields->jumpButtonHeld;
        if (isJumpInput) m_fields->jumpButtonHeld = down;

        PlayLayer::handleButton(down, button, isPlayer1);

        if (!newJumpPress ||
            !Mod::get()->getSettingValue<bool>("jump-hack") ||
            safeModeEnabled() ||
            !m_player1 ||
            m_player1->m_isOnGround) {
            return;
        }

        // Temporarily pass the grounded check so the game's own jump routine
        // performs the second jump; the original airborne state is restored.
        bool wasGrounded = m_player1->m_isOnGround;
        m_player1->m_isOnGround = true;
        m_player1->releaseButton(PlayerButton::Jump);
        m_player1->pushButton(PlayerButton::Jump);
        m_player1->m_isOnGround = wasGrounded;
    }

    void addObject(GameObject* object) {
        PlayLayer::addObject(object);
        if (!isCoinObject(object)) return;

        auto coin = typeinfo_cast<EffectGameObject*>(object);
        if (coin && std::find(m_fields->coins.begin(), m_fields->coins.end(), coin) == m_fields->coins.end()) {
            m_fields->coins.push_back(coin);
        }
    }

    void resetLevel() {
        PlayLayer::resetLevel();
        m_fields->customRewardGiven = false;
        m_fields->jumpButtonHeld = false;

        if (!Mod::get()->getSettingValue<bool>("auto-collect-coins") || safeModeEnabled()) return;

        for (auto coin : m_fields->coins) {
            if (!coin) continue;
            pickupItem(coin);
            destroyObject(coin);
        }
    }

    void levelComplete() {
        bool shouldAward =
            Mod::get()->getSettingValue<bool>("custom-reward") &&
            !safeModeEnabled() &&
            !m_isPracticeMode &&
            !m_isTestMode &&
            !m_fields->customRewardGiven;

        PlayLayer::levelComplete();

        if (!shouldAward) return;
        m_fields->customRewardGiven = true;

        auto stats = GameStatsManager::sharedState();
        if (!stats) return;

        auto addReward = [&](StatKey stat, char const* setting) {
            int amount = Mod::get()->getSettingValue<int>(setting);
            if (amount <= 0) return;
            auto key = std::to_string(static_cast<int>(stat));
            stats->incrementStat(key.c_str(), amount);
        };

        addReward(StatKey::Stars, "reward-stars");
        addReward(StatKey::Moons, "reward-moons");
        addReward(StatKey::Diamonds, "reward-diamonds");
        addReward(StatKey::Keys, "reward-keys");
    }

    void onEnter() {
        PlayLayer::onEnter();

        m_fields->previousSafeMode = safeModeEnabled();
        m_fields->autoSafeForced =
            Mod::get()->getSettingValue<bool>("auto-safe-mode") &&
            !m_fields->previousSafeMode;

        if (Mod::get()->getSettingValue<bool>("auto-safe-mode")) {
            Mod::get()->setSettingValue<bool>("safe-mode", true);
            disableCheatSettings();
        }

        if (m_fields->added) return;

        auto director = CCDirector::get();
        auto win = director->getWinSize();
        CCNode* scene = director->getRunningScene();
        if (!scene) scene = this->getParent();
        if (!scene) {
            log::error("Enclo Hacks: no scene available for floating button");
            return;
        }
        m_fields->overlayScene = scene;

        m_fields->panel = EncloHacksPanel::create();
        if (m_fields->panel) {
            m_fields->panel->setPosition({
                (win.width - 280.f) / 2.f,
                (win.height - 470.f) / 2.f
            });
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

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!m_player1 || !m_objectLayer) return;

        if (Mod::get()->getSettingValue<bool>("hitbox-trail")) {
            if (!m_fields->hitboxTrail) {
                m_fields->hitboxTrail = CCDrawNode::create();
                if (m_fields->hitboxTrail) m_objectLayer->addChild(m_fields->hitboxTrail, 1000);
            }

            if (m_fields->hitboxTrail) {
                auto pos = m_player1->getPosition();
                if (m_fields->trailPoints.empty() ||
                    pos.getDistanceSq(m_fields->trailPoints.back()) > 9.f) {
                    m_fields->trailPoints.push_back(pos);
                    if (m_fields->trailPoints.size() > 32) {
                        m_fields->trailPoints.erase(m_fields->trailPoints.begin());
                    }
                }

                m_fields->hitboxTrail->clear();
                for (size_t i = 1; i < m_fields->trailPoints.size(); ++i) {
                    float alpha = .12f + .65f *
                        (static_cast<float>(i) / static_cast<float>(m_fields->trailPoints.size()));
                    m_fields->hitboxTrail->drawSegment(
                        m_fields->trailPoints[i - 1],
                        m_fields->trailPoints[i],
                        3.f,
                        ccc4f(.65f, .25f, 1.f, alpha)
                    );
                }
                if (!m_fields->trailPoints.empty()) {
                    m_fields->hitboxTrail->drawDot(
                        m_fields->trailPoints.back(),
                        5.f,
                        ccc4f(.8f, .45f, 1.f, .95f)
                    );
                }
            }
        } else {
            m_fields->trailPoints.clear();
            if (m_fields->hitboxTrail) m_fields->hitboxTrail->clear();
        }

        if (Mod::get()->getSettingValue<bool>("coins-tracer")) {
            if (!m_fields->coinTracer) {
                m_fields->coinTracer = CCDrawNode::create();
                if (m_fields->coinTracer) m_objectLayer->addChild(m_fields->coinTracer, 999);
            }

            if (m_fields->coinTracer) {
                m_fields->coinTracer->clear();
                for (auto coin : m_fields->coins) {
                    if (!coin || coin->getOpacity() == 0 || coin->hasBeenActivated()) continue;
                    m_fields->coinTracer->drawSegment(
                        m_player1->getPosition(),
                        coin->getPosition(),
                        1.5f,
                        ccc4f(1.f, .2f, .2f, .9f)
                    );
                }
            }
        } else if (m_fields->coinTracer) {
            m_fields->coinTracer->clear();
        }
    }

    void onExit() {
        if (m_fields->hitboxTrail) {
            m_fields->hitboxTrail->removeFromParentAndCleanup(true);
            m_fields->hitboxTrail = nullptr;
        }
        if (m_fields->coinTracer) {
            m_fields->coinTracer->removeFromParentAndCleanup(true);
            m_fields->coinTracer = nullptr;
        }

        if (m_fields->button) {
            m_fields->button->removeFromParentAndCleanup(true);
            m_fields->button = nullptr;
        }
        if (m_fields->panel) {
            m_fields->panel->removeFromParentAndCleanup(true);
            m_fields->panel = nullptr;
        }

        m_fields->trailPoints.clear();
        m_fields->coins.clear();
        m_fields->overlayScene = nullptr;
        m_fields->added = false;

        PlayLayer::onExit();

        if (m_fields->autoSafeForced) {
            Mod::get()->setSettingValue<bool>("safe-mode", m_fields->previousSafeMode);
            m_fields->autoSafeForced = false;
        }
    }
};

class $modify(EncloGameManager, GameManager) {
    bool isIconUnlocked(int id, IconType type) {
        if (Mod::get()->getSettingValue<bool>("icon-hack") && !safeModeEnabled()) return true;
        return GameManager::isIconUnlocked(id, type);
    }

    bool isColorUnlocked(int id, UnlockType type) {
        if (Mod::get()->getSettingValue<bool>("icon-hack") && !safeModeEnabled()) return true;
        return GameManager::isColorUnlocked(id, type);
    }
};

class $modify(EncloMenuLayer, MenuLayer) {
    struct Fields {
        bool added = false;
        EncloHacksPanel* panel = nullptr;
    };

    void onEnter() {
        MenuLayer::onEnter();
        if (m_fields->added) return;

        auto win = CCDirector::get()->getWinSize();
        auto icon = CCSprite::create("enclo-button.png"_spr);
        if (!icon) return;
        icon->setScale(.22f);

        auto button = CCMenuItemSpriteExtra::create(
            icon, this, menu_selector(EncloMenuLayer::onOpenHacks)
        );
        button->setID("enclo-hacks-open"_spr);

        auto menu = CCMenu::createWithItem(button);
        menu->setPosition({0.f, 0.f});
        button->setPosition({win.width - 28.f, win.height - 65.f});
        addChild(menu, 1000);

        m_fields->panel = EncloHacksPanel::create();
        if (m_fields->panel) {
            m_fields->panel->setPosition({
                (win.width - 280.f) / 2.f,
                (win.height - 470.f) / 2.f
            });
            m_fields->panel->setVisible(false);
            addChild(m_fields->panel, 1001);
        }

        m_fields->added = true;
    }

    void onOpenHacks(CCObject*) {
        if (m_fields->panel) {
            m_fields->panel->setVisible(!m_fields->panel->isVisible());
        }
    }
};
