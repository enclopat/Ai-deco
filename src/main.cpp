#include <Geode/Geode.hpp>
#include <Geode/ui/BasedButtonSprite.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCScheduler.hpp>
#include <cmath>
#include <algorithm>
#include <string>
#include <vector>
#include <deque>
#include <cstdio>

using namespace geode::prelude;

namespace {
    int g_frameStepsQueued = 0;
    int64_t g_autoLastProgress = -1;
    int g_autoClickTicks = 0;
    int g_autoHoldTicks = 0;
    bool g_frameAudioFrozen = false;

    void queueFrameStep() {
        g_frameStepsQueued = std::min(g_frameStepsQueued + 1, 8);
    }

    void setFrameAudioFrozen(bool frozen) {
        if (frozen == g_frameAudioFrozen) return;
        auto audio = FMODAudioEngine::get();
        if (!audio || !audio->m_globalChannel) return;
        audio->m_globalChannel->setPaused(frozen);
        g_frameAudioFrozen = frozen;
    }

    ccColor3B rainbowColor(float hue) {
        hue = std::fmod(hue, 1.f);
        if (hue < 0.f) hue += 1.f;
        float h = hue * 6.f;
        int sector = static_cast<int>(h);
        float f = h - static_cast<float>(sector);
        float p = 0.f, q = 1.f - f, t = f;
        float r = 1.f, g = 0.f, b = 0.f;
        switch (sector % 6) {
            case 0: r = 1.f; g = t; b = p; break;
            case 1: r = q; g = 1.f; b = p; break;
            case 2: r = p; g = 1.f; b = t; break;
            case 3: r = p; g = q; b = 1.f; break;
            case 4: r = t; g = p; b = 1.f; break;
            default: r = 1.f; g = p; b = q; break;
        }
        return {
            static_cast<GLubyte>(r * 255.f),
            static_cast<GLubyte>(g * 255.f),
            static_cast<GLubyte>(b * 255.f)
        };
    }

    bool safeModeEnabled() {
        return Mod::get()->getSettingValue<bool>("safe-mode");
    }

    void disableCheatSettings() {
        Mod::get()->setSettingValue<bool>("noclip", false);
        Mod::get()->setSettingValue<bool>("icon-hack", false);
        Mod::get()->setSettingValue<bool>("jump-hack", false);
        Mod::get()->setSettingValue<bool>("super-jump", false);
        Mod::get()->setSettingValue<bool>("auto-collect-coins", false);
        Mod::get()->setSettingValue<bool>("custom-reward", false);
        Mod::get()->setSettingValue<bool>("speedhack", false);
        Mod::get()->setSettingValue<bool>("auto-clicker", false);
        Mod::get()->setSettingValue<bool>("frame-stepper", false);
    }

    bool isCoinObject(GameObject* object) {
        return object && (
            object->m_objectType == GameObjectType::UserCoin ||
            object->m_objectType == GameObjectType::SecretCoin
        );
    }
}



class EncloFloatingButton;

class EncloHacksPanel : public CCNode {
protected:
    CCMenuItemToggler* m_noclipToggle = nullptr;
    CCMenuItemToggler* m_iconHackToggle = nullptr;
    CCMenuItemToggler* m_jumpHackToggle = nullptr;
    CCMenuItemToggler* m_superJumpToggle = nullptr;
    CCMenuItemToggler* m_autoRetryToggle = nullptr;
    CCMenuItemToggler* m_autoCoinsToggle = nullptr;
    CCMenuItemToggler* m_rewardToggle = nullptr;
    CCMenuItemToggler* m_speedHackToggle = nullptr;
    CCMenuItemToggler* m_autoClickerToggle = nullptr;
    CCMenuItemToggler* m_frameStepperToggle = nullptr;
    PlayLayer* m_playLayer = nullptr;
    EncloFloatingButton* m_floatingButton = nullptr;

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

        // Wide, short, two-column layout: easier to use on a phone in landscape.
        constexpr float panelWidth = 560.f;
        constexpr float panelHeight = 340.f;
        setContentSize({panelWidth, panelHeight});

        auto bg = CCScale9Sprite::create("GJ_square01.png");
        if (!bg) return false;
        bg->setContentSize({panelWidth, panelHeight});
        bg->setPosition({panelWidth * .5f, panelHeight * .5f});
        addChild(bg);

        auto title = CCLabelBMFont::create("ENCLO HACKS", "goldFont.fnt");
        title->setPosition({panelWidth * .5f, 314.f});
        title->setScale(.68f);
        addChild(title);

        auto sub = CCLabelBMFont::create("have over 100+ hacks!", "bigFont.fnt");
        sub->setPosition({panelWidth * .5f, 295.f});
        sub->setScale(.39f);
        addChild(sub);

        auto menu = CCMenu::create();
        menu->setPosition({0.f, 0.f});
        addChild(menu);

        auto addToggle = [&](char const* text, float x, float y, bool value, SEL_MenuHandler handler, bool red = false) -> CCMenuItemToggler* {
            auto label = CCLabelBMFont::create(text, "bigFont.fnt");
            if (label) {
                label->setAnchorPoint({0.f, .5f});
                label->setPosition({x, y});
                label->setScale(.37f);
                if (red) label->setColor(ccc3(255, 65, 65));
                addChild(label);
            }

            auto toggle = CCMenuItemToggler::createWithStandardSprites(this, handler, .68f);
            if (!toggle) return nullptr;
            toggle->setPosition({x + 226.f, y});
            toggle->toggle(value);
            menu->addChild(toggle);
            return toggle;
        };

        // Left column: original controls
        addToggle("Safe Mode", 18.f, 270.f, Mod::get()->getSettingValue<bool>("safe-mode"), menu_selector(EncloHacksPanel::onSafeMode));
        addToggle("Auto Safe Mode", 18.f, 246.f, Mod::get()->getSettingValue<bool>("auto-safe-mode"), menu_selector(EncloHacksPanel::onAutoSafeMode));
        addToggle("Hitbox Trail", 18.f, 222.f, Mod::get()->getSettingValue<bool>("hitbox-trail"), menu_selector(EncloHacksPanel::onHitboxTrail));
        addToggle("Disable Screen Shake", 18.f, 198.f, Mod::get()->getSettingValue<bool>("disable-shake"), menu_selector(EncloHacksPanel::onShake));
        m_noclipToggle = addToggle("Noclip", 18.f, 174.f, Mod::get()->getSettingValue<bool>("noclip"), menu_selector(EncloHacksPanel::onNoclip), true);
        m_iconHackToggle = addToggle("Icon Hack", 18.f, 150.f, Mod::get()->getSettingValue<bool>("icon-hack"), menu_selector(EncloHacksPanel::onIconHack), true);
        m_jumpHackToggle = addToggle("Jump Hack", 18.f, 126.f, Mod::get()->getSettingValue<bool>("jump-hack"), menu_selector(EncloHacksPanel::onJumpHack), true);
        m_autoCoinsToggle = addToggle("Auto Collect Coins", 18.f, 102.f, Mod::get()->getSettingValue<bool>("auto-collect-coins"), menu_selector(EncloHacksPanel::onAutoCoins), true);
        addToggle("Coins Tracer", 18.f, 78.f, Mod::get()->getSettingValue<bool>("coins-tracer"), menu_selector(EncloHacksPanel::onCoinsTracer));
        m_rewardToggle = addToggle("Custom Reward", 18.f, 54.f, Mod::get()->getSettingValue<bool>("custom-reward"), menu_selector(EncloHacksPanel::onCustomReward), true);

        // Right column: new controls
        m_speedHackToggle = addToggle("Speedhack 1-100x", 292.f, 270.f, Mod::get()->getSettingValue<bool>("speedhack"), menu_selector(EncloHacksPanel::onSpeedHack), true);
        addToggle("Practice Music Sync", 292.f, 246.f, Mod::get()->getSettingValue<bool>("practice-music-sync"), menu_selector(EncloHacksPanel::onPracticeMusicSync));
        addToggle("Disable Trails", 292.f, 222.f, Mod::get()->getSettingValue<bool>("disable-trails"), menu_selector(EncloHacksPanel::onDisableTrails));
        addToggle("Rainbow Trail", 292.f, 198.f, Mod::get()->getSettingValue<bool>("rainbow-trail"), menu_selector(EncloHacksPanel::onRainbowTrail));
        m_autoClickerToggle = addToggle("Auto Clicker", 292.f, 174.f, Mod::get()->getSettingValue<bool>("auto-clicker"), menu_selector(EncloHacksPanel::onAutoClicker), true);
        m_frameStepperToggle = addToggle("Frame Stepper", 292.f, 150.f, Mod::get()->getSettingValue<bool>("frame-stepper"), menu_selector(EncloHacksPanel::onFrameStepper), true);
        addToggle("Hitborders", 292.f, 126.f, Mod::get()->getSettingValue<bool>("hitborders"), menu_selector(EncloHacksPanel::onHitborders));
        addToggle("Hide Player", 292.f, 102.f, Mod::get()->getSettingValue<bool>("hide-player"), menu_selector(EncloHacksPanel::onHidePlayer));
        addToggle("Ghost Player", 292.f, 78.f, Mod::get()->getSettingValue<bool>("ghost-player"), menu_selector(EncloHacksPanel::onGhostPlayer));
        m_autoRetryToggle = addToggle("Auto Retry", 292.f, 54.f, Mod::get()->getSettingValue<bool>("auto-retry"), menu_selector(EncloHacksPanel::onAutoRetry));
        m_superJumpToggle = addToggle("Super Jump", 292.f, 30.f, Mod::get()->getSettingValue<bool>("super-jump"), menu_selector(EncloHacksPanel::onSuperJump), true);

        auto actionMenu = CCMenu::create();
        actionMenu->setPosition({0.f, 0.f});
        auto instant = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Instant Complete", "goldFont.fnt", "GJ_button_06.png", .48f),
            this,
            menu_selector(EncloHacksPanel::onInstantComplete)
        );
        instant->setPosition({420.f, 88.f});
        actionMenu->addChild(instant);

        auto step = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Step 1 Frame", "goldFont.fnt", "GJ_button_01.png", .48f),
            this,
            menu_selector(EncloHacksPanel::onStepFrame)
        );
        step->setPosition({420.f, 54.f});
        actionMenu->addChild(step);
        addChild(actionMenu);

        auto hideBall = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Hide Face", "goldFont.fnt", "GJ_button_01.png", .48f),
            this, menu_selector(EncloHacksPanel::onHideBall)
        );
        hideBall->setPosition({420.f, 22.f});
        actionMenu->addChild(hideBall);

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({0.f, 0.f});
        auto close = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Close", "goldFont.fnt", "GJ_button_06.png", .58f),
            this,
            menu_selector(EncloHacksPanel::onClose)
        );
        close->setPosition({panelWidth * .5f, 18.f});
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

    void setPlayLayer(PlayLayer* playLayer) { m_playLayer = playLayer; }
    void setFloatingButton(EncloFloatingButton* button) { m_floatingButton = button; }
    void onHideBall(CCObject* sender);

    void onSafeMode(CCObject* sender) {
        bool enabled = static_cast<CCMenuItemToggler*>(sender)->isToggled();
        Mod::get()->setSettingValue<bool>("safe-mode", enabled);
        if (enabled) {
            disableCheatSettings();
            if (m_noclipToggle) m_noclipToggle->toggle(false);
            if (m_iconHackToggle) m_iconHackToggle->toggle(false);
            if (m_jumpHackToggle) m_jumpHackToggle->toggle(false);
            if (m_superJumpToggle) m_superJumpToggle->toggle(false);
            if (m_autoCoinsToggle) m_autoCoinsToggle->toggle(false);
            if (m_rewardToggle) m_rewardToggle->toggle(false);
            if (m_speedHackToggle) m_speedHackToggle->toggle(false);
            if (m_autoClickerToggle) m_autoClickerToggle->toggle(false);
            if (m_frameStepperToggle) m_frameStepperToggle->toggle(false);
            g_frameStepsQueued = 0;
            setFrameAudioFrozen(false);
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

    void onSuperJump(CCObject* sender) {
        setCheatToggle("super-jump", sender, m_superJumpToggle);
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

    void onSpeedHack(CCObject* sender) {
        setCheatToggle("speedhack", sender, m_speedHackToggle);
    }

    void onPracticeMusicSync(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("practice-music-sync", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onDisableTrails(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("disable-trails", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onRainbowTrail(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("rainbow-trail", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onAutoClicker(CCObject* sender) {
        setCheatToggle("auto-clicker", sender, m_autoClickerToggle);
        g_autoLastProgress = -1;
        g_autoClickTicks = 0;
        g_autoHoldTicks = 0;
    }

    void onFrameStepper(CCObject* sender) {
        setCheatToggle("frame-stepper", sender, m_frameStepperToggle);
        g_frameStepsQueued = 0;
        if (!Mod::get()->getSettingValue<bool>("frame-stepper")) setFrameAudioFrozen(false);
    }

    void onHitborders(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("hitborders", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onHidePlayer(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("hide-player", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onGhostPlayer(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("ghost-player", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onAutoRetry(CCObject* sender) {
        Mod::get()->setSettingValue<bool>("auto-retry", static_cast<CCMenuItemToggler*>(sender)->isToggled());
    }

    void onInstantComplete(CCObject*) {
        if (safeModeEnabled() || !m_playLayer || m_playLayer->m_levelEndAnimationStarted) return;
        m_playLayer->levelComplete();
    }

    void onStepFrame(CCObject*) {
        if (m_playLayer && Mod::get()->getSettingValue<bool>("frame-stepper") && !safeModeEnabled()) {
            queueFrameStep();
        }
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
    bool m_compact = false;
    CCNode* m_icon = nullptr;
    SimplePlayer* m_face = nullptr;
    CCLabelBMFont* m_letter = nullptr;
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
        m_icon = icon;

        auto gm = GameManager::sharedState();
        m_face = SimplePlayer::create(1);
        if (m_face && gm) {
            m_face->updatePlayerFrame(gm->getPlayerFrame(), IconType::Cube);
            m_face->setColors(
                gm->colorForIdx(gm->getPlayerColor()),
                gm->colorForIdx(gm->getPlayerColor2())
            );
            m_face->updateColors();
            m_face->setScale(0.48f);
            m_face->setPosition({visualSize.width * .5f, visualSize.height * .5f});
            icon->addChild(m_face, 10);
        }

        m_letter = CCLabelBMFont::create("E", "bigFont.fnt");
        if (m_letter) {
            m_letter->setColor(ccc3(205, 155, 255));
            m_letter->setScale(0.42f);
            m_letter->setPosition({visualSize.width * .82f, visualSize.height * .82f});
            icon->addChild(m_letter, 11);
        }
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

    void setCompactMode(bool compact) {
        m_compact = compact;
        if (m_face) m_face->setVisible(!compact);
        if (m_letter) {
            m_letter->setVisible(true);
            m_letter->setScale(compact ? 0.82f : 0.42f);
            auto size = m_icon ? m_icon->getContentSize() : CCSize(0.f, 0.f);
            m_letter->setPosition(compact
                ? CCPoint(size.width * .5f, size.height * .5f)
                : CCPoint(size.width * .82f, size.height * .82f));
        }
        if (m_icon) m_icon->setOpacity(compact ? 190 : 255);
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
        if (!m_moved) {
            if (m_compact) setCompactMode(false);
            else if (m_panel) m_panel->setVisible(!m_panel->isVisible());
        }
    }

    void ccTouchCancelled(CCTouch*, CCEvent*) override {
        m_touching = false;
    }
};

void EncloHacksPanel::onHideBall(CCObject*) {
    if (m_floatingButton) m_floatingButton->setCompactMode(true);
    setVisible(false);
}

class $modify(EncloPlayLayer, PlayLayer) {
    struct Fields {
        EncloHacksPanel* panel = nullptr;
        EncloFloatingButton* button = nullptr;
        CCLabelBMFont* countersLabel = nullptr;
        CCLabelBMFont* progressLabel = nullptr;
        CCNode* overlayScene = nullptr;
        CCDrawNode* hitboxTrail = nullptr;
        CCDrawNode* coinTracer = nullptr;
        std::vector<CCPoint> trailPoints;
        std::vector<EffectGameObject*> coins;
        std::deque<float> clickTimes;
        float sessionTime = 0.f;
        float hudRefreshTimer = 0.f;
        int totalClicks = 0;
        int totalDeaths = 0;
        bool deathCountedThisAttempt = false;
        bool autoRetryScheduled = false;
        bool added = false;
        bool jumpButtonHeld = false;
        bool customRewardGiven = false;
        bool autoSafeForced = false;
        bool previousSafeMode = false;
        bool hitbordersActive = false;
        bool previousDebugDrawEnabled = false;
        bool previousDebugDrawVisible = false;
        bool trailVisibilitySaved = false;
        bool p1RegularVisible = true;
        bool p1WaveVisible = true;
        bool p2RegularVisible = true;
        bool p2WaveVisible = true;
        bool rainbowTrailActive = false;
        float rainbowHue = 0.f;
        float iconPulseTime = 0.f;
        bool iconVisualsSaved = false;
        ccColor3B p1OriginalColor = {255, 255, 255};
        ccColor3B p2OriginalColor = {255, 255, 255};
        float p1OriginalScale = 1.f;
        float p2OriginalScale = 1.f;
        ccColor3B p1RegularColor = {255, 255, 255};
        ccColor3B p1WaveColor = {255, 255, 255};
        ccColor3B p2RegularColor = {255, 255, 255};
        ccColor3B p2WaveColor = {255, 255, 255};
        bool p1RegularColorSaved = false;
        bool p1WaveColorSaved = false;
        bool p2RegularColorSaved = false;
        bool p2WaveColorSaved = false;
        bool playerOpacitySaved = false;
        GLubyte p1OriginalOpacity = 255;
        GLubyte p2OriginalOpacity = 255;
    };

    void onAutoRetryTimer(float) {
        m_fields->autoRetryScheduled = false;
        if (!isRunning() || m_levelEndAnimationStarted) return;
        resetLevel();
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (Mod::get()->getSettingValue<bool>("noclip") && !safeModeEnabled()) return;
        bool isPlayerDeath = player == m_player1 || player == m_player2;
        if (isPlayerDeath && !m_fields->deathCountedThisAttempt) {
            m_fields->deathCountedThisAttempt = true;
            ++m_fields->totalDeaths;
        }
        PlayLayer::destroyPlayer(player, object);
        if (isPlayerDeath && Mod::get()->getSettingValue<bool>("auto-retry") && !m_fields->autoRetryScheduled) {
            m_fields->autoRetryScheduled = true;
            this->scheduleOnce(schedule_selector(EncloPlayLayer::onAutoRetryTimer), 0.45f);
        }
    }

    void shakeCamera(float duration, float strength, float interval) {
        if (Mod::get()->getSettingValue<bool>("disable-shake")) return;
        PlayLayer::shakeCamera(duration, strength, interval);
    }

    void togglePracticeMode(bool practice) {
        bool syncMusic = Mod::get()->getSettingValue<bool>("practice-music-sync");
        if (practice && syncMusic) m_practiceMusicSync = true;
        PlayLayer::togglePracticeMode(practice);
        if (practice && syncMusic) m_practiceMusicSync = true;
    }

    void restoreTrailVisibility() {
        if (m_player1 && m_fields->trailVisibilitySaved) {
            if (m_player1->m_regularTrail) m_player1->m_regularTrail->setVisible(m_fields->p1RegularVisible);
            if (m_player1->m_waveTrail) m_player1->m_waveTrail->setVisible(m_fields->p1WaveVisible);
        }
        if (m_player2 && m_fields->trailVisibilitySaved) {
            if (m_player2->m_regularTrail) m_player2->m_regularTrail->setVisible(m_fields->p2RegularVisible);
            if (m_player2->m_waveTrail) m_player2->m_waveTrail->setVisible(m_fields->p2WaveVisible);
        }
        m_fields->trailVisibilitySaved = false;
    }

    void restoreRainbowTrail() {
        if (!m_fields->rainbowTrailActive) return;
        if (m_player1) {
            if (m_player1->m_regularTrail && m_fields->p1RegularColorSaved)
                m_player1->m_regularTrail->setColor(m_fields->p1RegularColor);
            if (m_player1->m_waveTrail && m_fields->p1WaveColorSaved)
                m_player1->m_waveTrail->setColor(m_fields->p1WaveColor);
        }
        if (m_player2) {
            if (m_player2->m_regularTrail && m_fields->p2RegularColorSaved)
                m_player2->m_regularTrail->setColor(m_fields->p2RegularColor);
            if (m_player2->m_waveTrail && m_fields->p2WaveColorSaved)
                m_player2->m_waveTrail->setColor(m_fields->p2WaveColor);
        }
        m_fields->p1RegularColorSaved = false;
        m_fields->p1WaveColorSaved = false;
        m_fields->p2RegularColorSaved = false;
        m_fields->p2WaveColorSaved = false;
        m_fields->rainbowTrailActive = false;
    }

    void handleButton(bool down, int button, bool isPlayer1) {
        bool isJumpInput = isPlayer1 && button == static_cast<int>(PlayerButton::Jump);
        bool newJumpPress = isJumpInput && down && !m_fields->jumpButtonHeld;
        bool wasOnGround = isJumpInput && m_player1 && m_player1->m_isOnGround;
        if (isJumpInput) m_fields->jumpButtonHeld = down;

        if (down && isPlayer1) {
            ++m_fields->totalClicks;
            m_fields->clickTimes.push_back(m_fields->sessionTime);
        }

        PlayLayer::handleButton(down, button, isPlayer1);

        // Boost the initial grounded jump while preserving the direction of gravity.
        if (newJumpPress && wasOnGround && m_player1 &&
            Mod::get()->getSettingValue<bool>("super-jump") && !safeModeEnabled()) {
            double velocity = m_player1->getYVelocity();
            if (velocity * m_player1->flipMod() > 0.0) {
                m_player1->setYVelocity(velocity * 1.7, 0);
            }
        }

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
        this->unschedule(schedule_selector(EncloPlayLayer::onAutoRetryTimer));
        m_fields->autoRetryScheduled = false;
        m_fields->deathCountedThisAttempt = false;
        m_fields->customRewardGiven = false;
        m_fields->jumpButtonHeld = false;
        g_autoLastProgress = -1;
        g_autoClickTicks = 0;
        g_autoHoldTicks = 0;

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
        // Silver coins are user coins; gold coins are secret coins.
        addReward(StatKey::UserCoins, "reward-silver-coins");
        addReward(StatKey::Coins, "reward-gold-coins");
        addReward(StatKey::Orbs, "reward-orbs");

        // Follower milestone uses a manually entered profile count and can pay out once.
        int followers = Mod::get()->getSettingValue<int>("followers-current");
        int goal = Mod::get()->getSettingValue<int>("followers-goal");
        bool claimed = Mod::get()->getSettingValue<bool>("followers-reward-claimed");
        if (goal > 0 && followers >= goal && !claimed) {
            int stars = Mod::get()->getSettingValue<int>("followers-reward-stars");
            int diamonds = Mod::get()->getSettingValue<int>("followers-reward-diamonds");
            if (stars > 0) {
                auto key = std::to_string(static_cast<int>(StatKey::Stars));
                stats->incrementStat(key.c_str(), stars);
            }
            if (diamonds > 0) {
                auto key = std::to_string(static_cast<int>(StatKey::Diamonds));
                stats->incrementStat(key.c_str(), diamonds);
            }
            Mod::get()->setSettingValue<bool>("followers-reward-claimed", true);
        }

        // Extra Demon count is awarded only after completing a Demon level.
        if (m_level && m_level->m_demon) {
            addReward(StatKey::Demons, "reward-demons");
        }
    }

    void onEnter() {
        PlayLayer::onEnter();
        if (m_isPracticeMode && Mod::get()->getSettingValue<bool>("practice-music-sync")) m_practiceMusicSync = true;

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
            m_fields->panel->setPlayLayer(this);
            m_fields->panel->setPosition({
                (win.width - 560.f) / 2.f,
                (win.height - 340.f) / 2.f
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
            if (m_fields->panel) m_fields->panel->setFloatingButton(m_fields->button);
            log::info("Enclo Hacks: floating circular button attached to gameplay scene");
        } else {
            log::error("Enclo Hacks: floating button could not be created");
        }

        m_fields->countersLabel = CCLabelBMFont::create("DPS: 0.00 | CPS: 0 | Clicks: 0", "bigFont.fnt");
        if (m_fields->countersLabel) {
            m_fields->countersLabel->setScale(0.38f);
            m_fields->countersLabel->setPosition({win.width * 0.5f, win.height - 16.f});
            m_fields->countersLabel->setVisible(Mod::get()->getSettingValue<bool>("show-counters"));
            scene->addChild(m_fields->countersLabel, 10003);
        }
        m_fields->progressLabel = CCLabelBMFont::create("Progress: 0%", "bigFont.fnt");
        if (m_fields->progressLabel) {
            m_fields->progressLabel->setScale(0.38f);
            m_fields->progressLabel->setPosition({win.width * 0.5f, win.height - 32.f});
            m_fields->progressLabel->setVisible(Mod::get()->getSettingValue<bool>("show-progress"));
            scene->addChild(m_fields->progressLabel, 10003);
        }

        m_fields->added = m_fields->button != nullptr;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        m_fields->sessionTime += std::max(dt, 0.f);
        while (!m_fields->clickTimes.empty() && m_fields->sessionTime - m_fields->clickTimes.front() > 1.f) {
            m_fields->clickTimes.pop_front();
        }
        m_fields->hudRefreshTimer += std::max(dt, 0.f);
        if (m_fields->hudRefreshTimer >= 0.1f) {
            m_fields->hudRefreshTimer = 0.f;
            if (m_fields->countersLabel) {
                char counterText[128];
                float dps = m_fields->sessionTime > 0.05f
                    ? static_cast<float>(m_fields->totalDeaths) / m_fields->sessionTime
                    : 0.f;
                std::snprintf(counterText, sizeof(counterText), "DPS: %.2f | CPS: %d | Clicks: %d",
                    dps, static_cast<int>(m_fields->clickTimes.size()), m_fields->totalClicks);
                m_fields->countersLabel->setString(counterText);
                m_fields->countersLabel->setVisible(Mod::get()->getSettingValue<bool>("show-counters"));
            }
            if (m_fields->progressLabel) {
                char progressText[48];
                int progress = std::clamp(static_cast<int>(m_gameState.m_currentProgress), 0, 100);
                std::snprintf(progressText, sizeof(progressText), "Progress: %d%%", progress);
                m_fields->progressLabel->setString(progressText);
                m_fields->progressLabel->setVisible(Mod::get()->getSettingValue<bool>("show-progress"));
            }
        }

        // Disable trails without permanently changing their saved visibility.
        bool hideTrails = Mod::get()->getSettingValue<bool>("disable-trails");
        if (hideTrails) {
            if (!m_fields->trailVisibilitySaved) {
                if (m_player1) {
                    if (m_player1->m_regularTrail) m_fields->p1RegularVisible = m_player1->m_regularTrail->isVisible();
                    if (m_player1->m_waveTrail) m_fields->p1WaveVisible = m_player1->m_waveTrail->isVisible();
                }
                if (m_player2) {
                    if (m_player2->m_regularTrail) m_fields->p2RegularVisible = m_player2->m_regularTrail->isVisible();
                    if (m_player2->m_waveTrail) m_fields->p2WaveVisible = m_player2->m_waveTrail->isVisible();
                }
                m_fields->trailVisibilitySaved = true;
            }
            if (m_player1) {
                if (m_player1->m_regularTrail) m_player1->m_regularTrail->setVisible(false);
                if (m_player1->m_waveTrail) m_player1->m_waveTrail->setVisible(false);
            }
            if (m_player2) {
                if (m_player2->m_regularTrail) m_player2->m_regularTrail->setVisible(false);
                if (m_player2->m_waveTrail) m_player2->m_waveTrail->setVisible(false);
            }
        } else if (m_fields->trailVisibilitySaved) {
            restoreTrailVisibility();
        }

        // Rainbow trail: tint regular motion streaks and wave streaks, then restore original colours.
        bool rainbow = Mod::get()->getSettingValue<bool>("rainbow-trail");
        if (rainbow) {
            if (!m_fields->rainbowTrailActive) {
                if (m_player1) {
                    if (m_player1->m_regularTrail) {
                        m_fields->p1RegularColor = m_player1->m_regularTrail->getColor();
                        m_fields->p1RegularColorSaved = true;
                    }
                    if (m_player1->m_waveTrail) {
                        m_fields->p1WaveColor = m_player1->m_waveTrail->getColor();
                        m_fields->p1WaveColorSaved = true;
                    }
                }
                if (m_player2) {
                    if (m_player2->m_regularTrail) {
                        m_fields->p2RegularColor = m_player2->m_regularTrail->getColor();
                        m_fields->p2RegularColorSaved = true;
                    }
                    if (m_player2->m_waveTrail) {
                        m_fields->p2WaveColor = m_player2->m_waveTrail->getColor();
                        m_fields->p2WaveColorSaved = true;
                    }
                }
                m_fields->rainbowTrailActive = true;
            }
            m_fields->rainbowHue = std::fmod(m_fields->rainbowHue + std::max(dt, 0.f) * .45f, 1.f);
            auto color = rainbowColor(m_fields->rainbowHue);
            if (m_player1) {
                if (m_player1->m_regularTrail) m_player1->m_regularTrail->setColor(color);
                if (m_player1->m_waveTrail) m_player1->m_waveTrail->setColor(color);
            }
            if (m_player2) {
                if (m_player2->m_regularTrail) m_player2->m_regularTrail->setColor(color);
                if (m_player2->m_waveTrail) m_player2->m_waveTrail->setColor(color);
            }
        } else {
            restoreRainbowTrail();
        }

        // Reversible visual player options.
        bool hidePlayer = Mod::get()->getSettingValue<bool>("hide-player");
        bool ghostPlayer = Mod::get()->getSettingValue<bool>("ghost-player");
        if (!m_fields->playerOpacitySaved) {
            if (m_player1) m_fields->p1OriginalOpacity = m_player1->getOpacity();
            if (m_player2) m_fields->p2OriginalOpacity = m_player2->getOpacity();
            m_fields->playerOpacitySaved = true;
        }
        GLubyte playerOpacity = hidePlayer ? 0 : 90;
        if (m_player1) m_player1->setOpacity((hidePlayer || ghostPlayer) ? playerOpacity : m_fields->p1OriginalOpacity);
        if (m_player2) m_player2->setOpacity((hidePlayer || ghostPlayer) ? playerOpacity : m_fields->p2OriginalOpacity);

        // Gold and pulsing icon visuals; restore the original appearance when disabled.
        bool goldIcons = Mod::get()->getSettingValue<bool>("gold-icons");
        bool pulsingIcons = Mod::get()->getSettingValue<bool>("pulsing-icons");
        if (!m_fields->iconVisualsSaved) {
            if (m_player1) { m_fields->p1OriginalColor = m_player1->getColor(); m_fields->p1OriginalScale = m_player1->getScale(); }
            if (m_player2) { m_fields->p2OriginalColor = m_player2->getColor(); m_fields->p2OriginalScale = m_player2->getScale(); }
            m_fields->iconVisualsSaved = true;
        }
        m_fields->iconPulseTime += std::max(dt, 0.f) * 5.f;
        float pulseScale = pulsingIcons ? (1.f + .12f * std::sin(m_fields->iconPulseTime)) : 1.f;
        if (m_player1) {
            m_player1->setColor(goldIcons ? ccc3(255, 195, 45) : m_fields->p1OriginalColor);
            m_player1->setScale(m_fields->p1OriginalScale * pulseScale);
        }
        if (m_player2) {
            m_player2->setColor(goldIcons ? ccc3(255, 195, 45) : m_fields->p2OriginalColor);
            m_player2->setScale(m_fields->p2OriginalScale * pulseScale);
        }

        // Hitborders uses the game's built-in object hitbox/debug overlay.
        bool showHitborders = Mod::get()->getSettingValue<bool>("hitborders");
        if (showHitborders) {
            if (!m_fields->hitbordersActive) {
                m_fields->previousDebugDrawEnabled = m_isDebugDrawEnabled;
                m_fields->previousDebugDrawVisible = m_debugDrawNode && m_debugDrawNode->isVisible();
                m_fields->hitbordersActive = true;
            }
            m_isDebugDrawEnabled = true;
            if (m_debugDrawNode) m_debugDrawNode->setVisible(true);
            this->updateDebugDraw();
        } else if (m_fields->hitbordersActive) {
            m_isDebugDrawEnabled = m_fields->previousDebugDrawEnabled;
            if (m_debugDrawNode) {
                m_debugDrawNode->setVisible(m_fields->previousDebugDrawVisible);
                if (!m_fields->previousDebugDrawEnabled) m_debugDrawNode->clear();
            }
            m_fields->hitbordersActive = false;
        }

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
        if (m_fields->countersLabel) {
            m_fields->countersLabel->removeFromParentAndCleanup(true);
            m_fields->countersLabel = nullptr;
        }
        if (m_fields->progressLabel) {
            m_fields->progressLabel->removeFromParentAndCleanup(true);
            m_fields->progressLabel = nullptr;
        }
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

        restoreTrailVisibility();
        restoreRainbowTrail();
        if (m_fields->iconVisualsSaved) {
            if (m_player1) { m_player1->setColor(m_fields->p1OriginalColor); m_player1->setScale(m_fields->p1OriginalScale); }
            if (m_player2) { m_player2->setColor(m_fields->p2OriginalColor); m_player2->setScale(m_fields->p2OriginalScale); }
            m_fields->iconVisualsSaved = false;
        }
        if (m_fields->playerOpacitySaved) {
            if (m_player1) m_player1->setOpacity(m_fields->p1OriginalOpacity);
            if (m_player2) m_player2->setOpacity(m_fields->p2OriginalOpacity);
            m_fields->playerOpacitySaved = false;
        }
        if (m_fields->hitbordersActive && m_debugDrawNode) {
            m_isDebugDrawEnabled = m_fields->previousDebugDrawEnabled;
            m_debugDrawNode->setVisible(m_fields->previousDebugDrawVisible);
            if (!m_fields->previousDebugDrawEnabled) m_debugDrawNode->clear();
            m_fields->hitbordersActive = false;
        }
        g_frameStepsQueued = 0;
        setFrameAudioFrozen(false);
        g_autoLastProgress = -1;
        g_autoClickTicks = 0;
        g_autoHoldTicks = 0;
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

// Global scheduler speed multiplier. The slider is configured in Geode settings from 1x to 100x.
class $modify(EncloScheduler, CCScheduler) {
    void update(float dt) {
        float speed = 1.f;
        if (Mod::get()->getSettingValue<bool>("speedhack") && !safeModeEnabled()) {
            speed = std::clamp(Mod::get()->getSettingValue<float>("speed-multiplier"), 1.f, 100.f);
        }
        CCScheduler::update(dt * speed);
    }
};

// Frame stepping and automatic input use the actual game-layer update hooks.
class $modify(EncloBaseLayer, GJBaseGameLayer) {
    void update(float dt) {
        auto playLayer = typeinfo_cast<PlayLayer*>(this);
        bool stepMode = playLayer &&
            Mod::get()->getSettingValue<bool>("frame-stepper") &&
            !safeModeEnabled();

        if (stepMode) {
            setFrameAudioFrozen(true);
            if (g_frameStepsQueued > 0) {
                --g_frameStepsQueued;
                GJBaseGameLayer::update(1.f / 240.f);
            }
            return;
        }

        if (g_frameAudioFrozen) setFrameAudioFrozen(false);
        g_frameStepsQueued = 0;
        GJBaseGameLayer::update(dt);
    }

    void processCommands(float dt, bool isHalfTick, bool isLastTick) {
        GJBaseGameLayer::processCommands(dt, isHalfTick, isLastTick);

        auto playLayer = typeinfo_cast<PlayLayer*>(this);
        if (!playLayer) return;

        bool clicker = Mod::get()->getSettingValue<bool>("auto-clicker") && !safeModeEnabled();
        auto progress = static_cast<int64_t>(m_gameState.m_currentProgress);
        if (progress == g_autoLastProgress) return;
        g_autoLastProgress = progress;

        if (g_autoHoldTicks > 0) {
            --g_autoHoldTicks;
            if (g_autoHoldTicks == 0 || !clicker) {
                g_autoHoldTicks = 0;
                this->handleButton(false, 1, true);
            }
        }
        if (!clicker) return;

        // 10 clicks per second at the game's 240 physics ticks per second.
        if (++g_autoClickTicks >= 24 && g_autoHoldTicks == 0) {
            this->handleButton(true, 1, true);
            g_autoHoldTicks = 2;
            g_autoClickTicks = 0;
        }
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
                (win.width - 560.f) / 2.f,
                (win.height - 340.f) / 2.f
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
