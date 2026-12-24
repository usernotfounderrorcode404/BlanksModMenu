#pragma once

#include <Geode/Geode.hpp>

using namespace geode::prelude;

// One entry in the mod menu.
// cat: 0 = gameplay, 1 = player, 2 = visuals.
// kind: 0 = value cycle, 1 = ON/OFF toggle, 2 = action button.
struct Feat {
    const char* key;
    const char* name;
    const char* desc;
    int cat;
    int kind;
};

inline const Feat kFeatures[] = {
    // GAMEPLAY
    {"noclip",            "Noclip",              "You cannot die",                  0, 1},
    {"auto_retry",        "Auto Retry",          "Restart right after death",       0, 1},
    {"freeze",            "Freeze Level",        "Stop the level from moving",      0, 1},
    {"speed_idx",         "Speed Hack",          "Change the game speed",           0, 0},
    {"tps_idx",           "TPS Switcher",        "Change the game tick rate",       0, 0},
    {"freeze_attempts",   "Freeze Attempts",     "Stop the attempt count",          0, 1},
    {"practice_mode",     "Practice Mode",       "Turn practice mode on",           0, 1},
    {"instant_complete",  "Instant Complete",    "Finish the level now",            0, 2},
    {"startpos_switch",   "Startpos Switcher",   "Jump to the next start pos",      0, 2},
    {"restart_level",     "Restart Level",       "Restart from the start",          0, 2},
    {"full_reset",        "Full Reset",          "Full level reset now",            0, 2},
    {"pause_level",       "Pause Level",         "Pause the level now",             0, 2},
    {"level_info",        "Level Info",          "Show or hide level info",         0, 2},

    // PLAYER
    {"hide_player",       "Hide Player",         "Hide your icon",                  1, 1},
    {"hide_p2",           "Hide Player 2",       "Hide the second icon",            1, 1},
    {"rgb_player",        "RGB Player",          "Rainbow icon color",              1, 1},
    {"hide_trail",        "Hide Trails",         "Hide icon trails",                1, 1},

    // VISUALS
    {"show_fps",          "Show FPS",            "FPS counter in the level",        2, 1},
    {"hitboxes",          "Hitboxes",            "Draw player hitboxes",            2, 1},
    {"hitbox_trail",      "Hitbox Trail",        "Show the hitbox path trail",      2, 1},
    {"hitboxes_death",    "Hitboxes on Death",   "Show hitboxes when you die",      2, 1},
    {"show_trajectory",   "Show Trajectory",     "Draw your predicted path",        2, 1},
    {"hide_hud",          "Hide HUD",            "Hide bar, attempts and percent",  2, 1},
    {"hide_ground",       "Hide Ground",         "Hide the ground layer",           2, 1},
    {"no_background",     "No Background",       "Hide the background",             2, 1},
    {"no_glitter",        "No Glitter",          "Stop background glitter",         2, 1},
    {"hide_attempts",     "Hide Attempts",       "Hide the attempt label",          2, 1},
};

inline constexpr int kFeatureCount = (int)(sizeof(kFeatures) / sizeof(kFeatures[0]));

inline const char* kSpeedLabels[] = {"1.0x", "0.5x", "1.5x", "2.0x", "3.0x"};
inline const float kSpeedMults[] = {1.0f, 0.5f, 1.5f, 2.0f, 3.0f};
inline constexpr int kSpeedCount = 5;

inline const char* kTpsLabels[] = {"240", "180", "120", "60", "30"};
inline const int kTpsValues[] = {240, 180, 120, 60, 30};
inline constexpr int kTpsCount = 5;

inline bool featOn(const char* key) {
    return Mod::get()->getSavedValue<bool>(key, false);
}

inline void featSet(const char* key, bool value) {
    Mod::get()->setSavedValue<bool>(key, value);
}

inline int speedIndex() {
    int idx = Mod::get()->getSavedValue<int>("speed_idx", 0);
    if (idx < 0 || idx >= kSpeedCount) idx = 0;
    return idx;
}

inline float speedMult() {
    return kSpeedMults[speedIndex()];
}

inline int tpsIndex() {
    int idx = Mod::get()->getSavedValue<int>("tps_idx", 0);
    if (idx < 0 || idx >= kTpsCount) idx = 0;
    return idx;
}

inline int tpsValue() {
    return kTpsValues[tpsIndex()];
}

// The hacker-style mod menu panel.
class BlanksMenuLayer : public cocos2d::CCLayer {
public:
    static BlanksMenuLayer* create();
    bool init() override;

private:
    int m_tab = 0; // 0 = gameplay, 1 = player, 2 = visuals
    int m_pendingAction = -1;
    float m_scrollOffset = 0.f;
    cocos2d::CCLabelBMFont* m_cursor = nullptr;

    void build();
    void rebuild(float dt);
    void blink(float dt);
    void onNoop(CCObject* sender);
    void onClose(CCObject* sender);
    void onTab(CCObject* sender);
    void onToggle(CCObject* sender);
    void runAction(float dt);
};

// Opens the menu on the current scene. If it is already open, closes it.
inline void toggleBlanksMenu() {
    auto scene = CCDirector::sharedDirector()->getRunningScene();
    if (!scene) return;

    if (auto existing = scene->getChildByID("blanks-menu"_spr)) {
        existing->removeFromParentAndCleanup(true);
        return;
    }

    if (auto layer = BlanksMenuLayer::create()) {
        layer->setID("blanks-menu"_spr);
        scene->addChild(layer, 1000);
    }
}
