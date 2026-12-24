#include "menu.hpp"

#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>

using namespace geode::prelude;

// Add a BM button to the main menu.
class $modify(BlanksMenuLayerHook, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (auto menu = this->getChildByID("bottom-menu")) {
            auto spr = ButtonSprite::create("BM", "bigFont.fnt", "GJ_button_01.png", 0.6f);
            spr->setColor({0, 255, 110});
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(BlanksMenuLayerHook::onBlanksMenu)
            );
            btn->setID("blanks-button"_spr);
            menu->addChild(btn);
            menu->updateLayout();
        }
        return true;
    }

    void onBlanksMenu(CCObject*) {
        toggleBlanksMenu();
    }
};

// F1 opens and closes the menu.
class $modify(BlanksDispatcher, cocos2d::CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(cocos2d::enumKeyCodes key, bool down, bool isRepeat, double timestamp) {
        if (key == cocos2d::KEY_F1 && down && !isRepeat) {
            toggleBlanksMenu();
            return true;
        }
        return cocos2d::CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, isRepeat, timestamp);
    }
};

// Speed hack, Freeze Level and TPS Switcher: change the time step the gameplay layer gets.
class $modify(BlanksBaseGameLayer, GJBaseGameLayer) {
    struct Fields {
        float tpsAccum = 0.f;
        float lastDt = 1.f / 240.f;
    };

    void update(float dt) {
        if (static_cast<GJBaseGameLayer*>(PlayLayer::get()) == this) {
            if (featOn("freeze")) {
                GJBaseGameLayer::update(0.f);
                return;
            }

            float eff = dt * speedMult();
            int tps = tpsValue();

            if (tps != 240) {
                // Run fixed steps of 1/tps. Lower TPS = bigger steps, fewer updates.
                m_fields->tpsAccum += eff;
                float step = 1.f / (float)tps;
                int guard = 0;
                while (m_fields->tpsAccum >= step && guard < 64) {
                    GJBaseGameLayer::update(step);
                    m_fields->tpsAccum -= step;
                    ++guard;
                }
                if (m_fields->tpsAccum > step * 4.f) m_fields->tpsAccum = 0.f;
                return;
            }
            m_fields->tpsAccum = 0.f;

            if (eff != dt) {
                GJBaseGameLayer::update(eff);
                return;
            }
        }
        GJBaseGameLayer::update(dt);
    }
};

// In-level features.
class $modify(BlanksPlayLayer, PlayLayer) {
    struct Fields {
        float rgbTime = 0.f;
        float deathHitboxTimer = 0.f;
        bool fpsLabelAdded = false;
        bool practiceApplied = false;
        bool glitterDisabled = false;
        bool groundHidden = false;
        bool hideAttemptsApplied = false;
        bool debugDrawByMod = false;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        auto fps = CCLabelBMFont::create("60 FPS", "chatFont.fnt");
        fps->setID("blanks-fps"_spr);
        fps->setAnchorPoint({0.f, 1.f});
        fps->setPosition({8.f, 312.f});
        fps->setScale(0.6f);
        fps->setColor({0, 255, 130});
        fps->setVisible(false);
        this->addChild(fps, 100);
        m_fields->fpsLabelAdded = true;

        // Small green dots used for Show Trajectory.
        for (int i = 0; i < 12; ++i) {
            auto dot = CCScale9Sprite::create("GJ_square01.png");
            dot->setContentSize({4.f, 4.f});
            dot->setAnchorPoint({0.5f, 0.5f});
            dot->setColor({0, 255, 110});
            dot->setOpacity(220 - i * 16);
            dot->setVisible(false);
            dot->setID(fmt::format("blanks-traj-{}", i));
            this->addChild(dot, 101);
        }

        return true;
    }

    // Noclip / Auto Retry / Hitboxes on Death.
    void destroyPlayer(PlayerObject* player, GameObject* object) {
        if (featOn("noclip")) {
            return;
        }
        if (featOn("hitboxes_death")) {
            m_fields->deathHitboxTimer = 2.5f;
        }
        PlayLayer::destroyPlayer(player, object);
        if (featOn("auto_retry")) {
            this->scheduleOnce(schedule_selector(BlanksPlayLayer::onAutoRetry), 0.5f);
        }
    }

    void onAutoRetry(float) {
        this->resetLevel();
    }

    // Freeze Attempts.
    void updateAttempts() {
        if (featOn("freeze_attempts")) return;
        PlayLayer::updateAttempts();
    }

    // Hitboxes, Hitbox Trail and Hitboxes on Death.
    bool shouldDrawDebugHitboxes() {
        return featOn("hitboxes") || featOn("hitbox_trail")
            || m_fields->deathHitboxTimer > 0.f
            || PlayLayer::shouldDrawDebugHitboxes();
    }

    bool shouldDrawHitboxTrail() {
        return featOn("hitbox_trail") || PlayLayer::shouldDrawHitboxTrail();
    }

    bool shouldRecordHitboxTrail() {
        return featOn("hitbox_trail") || PlayLayer::shouldRecordHitboxTrail();
    }

    // Visual features run each frame after the game updates.
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        // Practice Mode.
        bool wantPractice = featOn("practice_mode");
        if (wantPractice != m_fields->practiceApplied) {
            if (m_isPracticeMode != wantPractice) this->togglePracticeMode(wantPractice);
            m_fields->practiceApplied = wantPractice;
        }

        // Hide player and player 2.
        bool hidePlayer = featOn("hide_player");
        if (m_player1) m_player1->setVisible(!hidePlayer);
        if (m_player2) {
            m_player2->setVisible(!featOn("hide_p2"));
        }

        // Hide trails.
        if (m_player1) {
            bool hideTrail = featOn("hide_trail");
            if (m_player1->m_regularTrail) m_player1->m_regularTrail->setVisible(!hideTrail);
            if (m_player1->m_shipStreak) m_player1->m_shipStreak->setVisible(!hideTrail);
            if (m_player1->m_waveTrail) m_player1->m_waveTrail->setVisible(!hideTrail);
        }

        // RGB player.
        if (m_player1 && featOn("rgb_player")) {
            m_fields->rgbTime += dt * 3.f;
            float r = 127.f + 127.f * std::sin(m_fields->rgbTime);
            float g = 127.f + 127.f * std::sin(m_fields->rgbTime + 2.094f);
            float b = 127.f + 127.f * std::sin(m_fields->rgbTime + 4.188f);
            ccColor3B col = {
                (GLubyte)std::clamp(r, 0.f, 255.f),
                (GLubyte)std::clamp(g, 0.f, 255.f),
                (GLubyte)std::clamp(b, 0.f, 255.f)
            };
            m_player1->setColor(col);
        }

        // Hide HUD.
        bool hideHud = featOn("hide_hud");
        if (m_progressBar) m_progressBar->setVisible(!hideHud);
        if (m_attemptLabel) m_attemptLabel->setVisible(!hideHud);
        if (m_percentageLabel) m_percentageLabel->setVisible(!hideHud);

        // Hide ground and background. Only touch the ground when our value changes,
        // so other mods can still control it when this feature is off.
        bool wantGroundHidden = featOn("hide_ground");
        if (wantGroundHidden != m_fields->groundHidden) {
            this->toggleGroundVisibility(!wantGroundHidden);
            m_fields->groundHidden = wantGroundHidden;
        }
        if (m_background) m_background->setVisible(!featOn("no_background"));

        // No Glitter.
        bool noGlitter = featOn("no_glitter");
        if (noGlitter != m_fields->glitterDisabled) {
            this->toggleGlitter(!noGlitter);
            m_fields->glitterDisabled = noGlitter;
        }

        // Hide Attempts.
        bool wantHideAttempts = featOn("hide_attempts");
        if (wantHideAttempts != m_fields->hideAttemptsApplied) {
            this->toggleHideAttempts(wantHideAttempts);
            m_fields->hideAttemptsApplied = wantHideAttempts;
        }

        // Hitboxes on Death timer.
        if (m_fields->deathHitboxTimer > 0.f) {
            m_fields->deathHitboxTimer -= dt;
        }

        // Debug draw (hitboxes and hitbox trail). Only turn it on when a feature
        // needs it, and only turn it off again if we were the ones who turned it on.
        bool wantDebugDraw = featOn("hitboxes") || featOn("hitbox_trail")
            || m_fields->deathHitboxTimer > 0.f;
        if (wantDebugDraw && !m_isDebugDrawEnabled) {
            m_isDebugDrawEnabled = true;
            m_fields->debugDrawByMod = true;
        } else if (!wantDebugDraw && m_fields->debugDrawByMod) {
            m_isDebugDrawEnabled = false;
            m_fields->debugDrawByMod = false;
        }

        // Show Trajectory: approximate dotted path ahead of the player.
        bool showTraj = featOn("show_trajectory") && m_player1 && !m_player1->m_isDead;
        if (showTraj) {
            CCPoint pos = m_player1->getPosition();
            float vx = (float)m_player1->m_playerSpeed * 311.f;
            if (m_player1->m_isGoingLeft) vx = -vx;

            float vy = 0.f;
            float g = 0.f;
            if (!m_player1->m_isOnGround) {
                vy = std::clamp((float)m_player1->getYVelocity() * 240.f, -3000.f, 3000.f);
                g = m_player1->m_isUpsideDown ? 2080.f : -2080.f;
            }

            for (int i = 0; i < 12; ++i) {
                if (auto dot = this->getChildByID(fmt::format("blanks-traj-{}", i))) {
                    float t = (float)(i + 1) * 0.075f;
                    dot->setPosition({pos.x + vx * t, pos.y + vy * t + 0.5f * g * t * t});
                    dot->setVisible(true);
                }
            }
        } else {
            for (int i = 0; i < 12; ++i) {
                if (auto dot = this->getChildByID(fmt::format("blanks-traj-{}", i))) {
                    dot->setVisible(false);
                }
            }
        }

        // FPS label.
        if (m_fields->fpsLabelAdded) {
            if (auto fps = static_cast<CCLabelBMFont*>(this->getChildByID("blanks-fps"_spr))) {
                bool on = featOn("show_fps");
                fps->setVisible(on);
                if (on) {
                    int value = dt > 0.f ? (int)std::round(1.f / dt) : 0;
                    fps->setString((std::to_string(value) + " FPS").c_str());
                }
            }
        }
    }
};
