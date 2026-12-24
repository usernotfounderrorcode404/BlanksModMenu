#include "menu.hpp"
#include <Geode/ui/ScrollLayer.hpp>

using namespace geode::prelude;

BlanksMenuLayer* BlanksMenuLayer::create() {
    auto ret = new BlanksMenuLayer();
    if (ret && ret->init()) {
        ret->autorelease();
        return ret;
    }
    CC_SAFE_DELETE(ret);
    return nullptr;
}

bool BlanksMenuLayer::init() {
    if (!CCLayer::init()) return false;
    this->build();
    this->schedule(schedule_selector(BlanksMenuLayer::blink), 0.45f);
    return true;
}

void BlanksMenuLayer::build() {
    auto winSize = CCDirector::sharedDirector()->getWinSize();
    CCPoint c = { winSize.width / 2.f, winSize.height / 2.f };

    // Dark full screen overlay. It also stops clicks from reaching the game.
    auto blocker = CCMenu::create();
    blocker->setPosition({0, 0});
    auto overlay = CCScale9Sprite::create("GJ_square01.png");
    overlay->setContentSize(winSize);
    overlay->setColor({0, 0, 0});
    overlay->setOpacity(165);
    auto blockItem = CCMenuItemSpriteExtra::create(overlay, this, menu_selector(BlanksMenuLayer::onNoop));
    blockItem->setPosition(c);
    blocker->addChild(blockItem);
    this->addChild(blocker, 0);

    const float W = 452.f, H = 312.f;
    const float top = c.y + H / 2.f;
    const float bottom = c.y - H / 2.f;
    const float innerW = W - 36.f;
    const float left = c.x - W / 2.f;

    // Green neon glow border.
    auto glow = CCScale9Sprite::create("GJ_square01.png");
    glow->setContentSize({W + 6.f, H + 6.f});
    glow->setPosition(c);
    glow->setColor({0, 255, 90});
    glow->setOpacity(210);
    this->addChild(glow, 1);

    // Black terminal background.
    auto bg = CCScale9Sprite::create("GJ_square01.png");
    bg->setContentSize({W, H});
    bg->setPosition(c);
    bg->setColor({2, 10, 5});
    bg->setOpacity(252);
    this->addChild(bg, 2);

    // Terminal title bar.
    auto bar = CCLayerColor::create({0, 26, 11, 255}, W - 6.f, 18.f);
    bar->setPosition({left + 3.f, top - 21.f});
    this->addChild(bar, 3);

    // Window dots.
    ccColor4B dotCols[3] = {{0, 255, 110, 255}, {255, 210, 60, 255}, {255, 70, 70, 255}};
    for (int i = 0; i < 3; ++i) {
        auto dot = CCLayerColor::create(dotCols[i], 5.f, 5.f);
        dot->setPosition({c.x + W / 2.f - 15.f - i * 11.f, top - 16.f});
        this->addChild(dot, 4);
    }

    // Terminal prompt with a blinking cursor.
    auto prompt = CCLabelBMFont::create("root@blanks:~# ./blanks --menu", "chatFont.fnt");
    prompt->setScale(0.27f);
    prompt->setAnchorPoint({0.f, 0.5f});
    prompt->setPosition({left + 10.f, top - 12.f});
    prompt->setColor({0, 240, 100});
    this->addChild(prompt, 4);

    auto cursor = CCLabelBMFont::create("_", "chatFont.fnt");
    cursor->setScale(0.27f);
    cursor->setAnchorPoint({0.f, 0.5f});
    cursor->setPosition({left + 10.f + prompt->getContentSize().width * 0.27f + 3.f, top - 12.f});
    cursor->setColor({0, 240, 100});
    this->addChild(cursor, 4);
    m_cursor = cursor;

    // Glitch title: two colored ghosts behind the main text.
    auto ghostPink = CCLabelBMFont::create("BLANKS MOD MENU", "bigFont.fnt");
    ghostPink->setScale(0.5f);
    ghostPink->setPosition({c.x - 2.f, top - 35.5f});
    ghostPink->setColor({255, 0, 170});
    ghostPink->setOpacity(130);
    this->addChild(ghostPink, 4);

    auto ghostCyan = CCLabelBMFont::create("BLANKS MOD MENU", "bigFont.fnt");
    ghostCyan->setScale(0.5f);
    ghostCyan->setPosition({c.x + 2.f, top - 32.5f});
    ghostCyan->setColor({0, 220, 255});
    ghostCyan->setOpacity(130);
    this->addChild(ghostCyan, 4);

    auto title = CCLabelBMFont::create("BLANKS MOD MENU", "bigFont.fnt");
    title->setScale(0.5f);
    title->setPosition({c.x, top - 34.f});
    title->setColor({185, 255, 205});
    this->addChild(title, 5);

    // Green accent line.
    auto line = CCLayerColor::create({0, 255, 90, 255}, innerW, 2.f);
    line->setPosition({c.x - innerW / 2.f, top - 50.f});
    this->addChild(line, 4);

    // Tabs.
    auto tabMenu = CCMenu::create();
    tabMenu->setPosition({0, 0});
    const char* tabNames[3] = {"GAMEPLAY", "PLAYER", "VISUALS"};
    const float tabX[3] = {-122.f, 0.f, 122.f};
    for (int i = 0; i < 3; ++i) {
        bool active = (m_tab == i);
        std::string cap = active ? ("[ " + std::string(tabNames[i]) + " ]") : std::string(tabNames[i]);
        auto spr = ButtonSprite::create(cap.c_str(), "bigFont.fnt", "GJ_button_01.png", 0.34f);
        auto item = CCMenuItemSpriteExtra::create(spr, this, menu_selector(BlanksMenuLayer::onTab));
        item->setTag(i);
        item->setPosition({c.x + tabX[i], top - 66.f});
        if (active) spr->setColor({150, 255, 175});
        else spr->setColor({85, 110, 92});
        tabMenu->addChild(item);
    }
    this->addChild(tabMenu, 6);

    // Scrollable feature list.
    const float listBottom = bottom + 22.f;
    const float listTop = top - 78.f;
    const float listH = listTop - listBottom; // 212
    const float rowH = 25.f;
    const float stripH = 22.f;

    int rows = 0;
    for (int i = 0; i < kFeatureCount; ++i) {
        if (kFeatures[i].cat == m_tab) ++rows;
    }
    const float totalH = rows > 0 ? (rows * rowH + 4.f) : listH;

    auto scroll = ScrollLayer::create({innerW, listH}, true, true);
    scroll->setID("blanks-scroll"_spr);
    scroll->setPosition({c.x, listBottom + listH / 2.f});
    this->addChild(scroll, 6);

    auto content = scroll->m_contentLayer;
    content->setContentSize({innerW, totalH});

    int row = 0;
    for (int i = 0; i < kFeatureCount; ++i) {
        const auto& f = kFeatures[i];
        if (f.cat != m_tab) continue;

        float y = totalH - 13.f - row * rowH;
        ++row;

        auto strip = CCScale9Sprite::create("GJ_square01.png");
        strip->setContentSize({innerW, stripH});
        strip->setPosition({innerW / 2.f, y});
        strip->setColor({3, 26, 12});
        strip->setOpacity(250);
        content->addChild(strip, 4);

        // Bright left edge marker.
        auto edge = CCLayerColor::create({0, 255, 100, 255}, 2.f, stripH);
        edge->setPosition({0.f, y - stripH / 2.f});
        content->addChild(edge, 5);

        auto marker = CCLabelBMFont::create(">", "bigFont.fnt");
        marker->setScale(0.28f);
        marker->setAnchorPoint({0.f, 0.5f});
        marker->setPosition({6.f, y});
        marker->setColor({0, 255, 110});
        content->addChild(marker, 5);

        auto name = CCLabelBMFont::create(f.name, "bigFont.fnt");
        name->setScale(0.34f);
        name->setAnchorPoint({0.f, 0.5f});
        name->setPosition({20.f, y + 3.6f});
        name->setColor({200, 255, 215});
        content->addChild(name, 5);

        auto desc = CCLabelBMFont::create(f.desc, "chatFont.fnt");
        desc->setScale(0.22f);
        desc->setAnchorPoint({0.f, 0.5f});
        desc->setPosition({20.f, y - 5.4f});
        desc->setColor({70, 150, 95});
        content->addChild(desc, 5);
    }

    // Buttons in one menu inside the scroll content.
    auto contentMenu = CCMenu::create();
    contentMenu->setPosition({0, 0});
    row = 0;
    for (int i = 0; i < kFeatureCount; ++i) {
        const auto& f = kFeatures[i];
        if (f.cat != m_tab) continue;

        float y = totalH - 13.f - row * rowH;
        ++row;

        bool on = false;
        std::string label;
        if (f.kind == 1) {
            on = featOn(f.key);
            label = on ? "ON" : "OFF";
        } else if (f.kind == 0) {
            if (std::string(f.key) == "speed_idx") {
                int idx = speedIndex();
                on = (idx != 0);
                label = kSpeedLabels[idx];
            } else {
                int idx = tpsIndex();
                on = (idx != 0);
                label = kTpsLabels[idx];
            }
        } else {
            on = true;
            label = (std::string(f.key) == "startpos_switch") ? "NEXT" : "RUN";
        }

        auto btnSpr = ButtonSprite::create(label.c_str(), "bigFont.fnt", "GJ_button_01.png", 0.34f);
        if (on) btnSpr->setColor({150, 255, 175});
        else btnSpr->setColor({95, 115, 100});
        auto btn = CCMenuItemSpriteExtra::create(btnSpr, this, menu_selector(BlanksMenuLayer::onToggle));
        btn->setTag(i);
        btn->setPosition({innerW - 30.f, y});
        contentMenu->addChild(btn);
    }
    content->addChild(contentMenu, 6);

    // Restore scroll position (top if list is short).
    scroll->scrollToFromTop(rows * rowH + 4.f > listH ? m_scrollOffset : 0.f);

    // Footer.
    auto footer = CCLabelBMFont::create("[F1] toggle  |  scroll: wheel or drag  |  v2.2", "chatFont.fnt");
    footer->setScale(0.24f);
    footer->setPosition({c.x, bottom + 8.f});
    footer->setColor({60, 140, 90});
    this->addChild(footer, 5);

    // Close button.
    auto closeMenu = CCMenu::create();
    closeMenu->setPosition({0, 0});
    auto closeSpr = ButtonSprite::create("X", "bigFont.fnt", "GJ_button_02.png", 0.32f);
    closeSpr->setColor({255, 110, 110});
    auto closeBtn = CCMenuItemSpriteExtra::create(closeSpr, this, menu_selector(BlanksMenuLayer::onClose));
    closeBtn->setPosition({c.x + W / 2.f - 22.f, top - 34.f});
    closeMenu->addChild(closeBtn);
    this->addChild(closeMenu, 7);

    // CRT scanlines over the whole panel.
    for (float y = bottom + 3.f; y < top - 2.f; y += 8.f) {
        auto scan = CCLayerColor::create({140, 255, 170, 12}, W - 6.f, 1.f);
        scan->setPosition({left + 3.f, y});
        this->addChild(scan, 8);
    }
}

void BlanksMenuLayer::rebuild(float) {
    if (auto sc = this->getChildByID("blanks-scroll"_spr)) {
        m_scrollOffset = static_cast<ScrollLayer*>(sc)->getScrollFromTop();
    }
    this->removeAllChildrenWithCleanup(true);
    m_cursor = nullptr;
    this->build();
}

void BlanksMenuLayer::blink(float) {
    if (m_cursor) m_cursor->setVisible(!m_cursor->isVisible());
}

void BlanksMenuLayer::onNoop(CCObject*) {
    // Click outside the panel closes the menu.
    this->removeFromParentAndCleanup(true);
}

void BlanksMenuLayer::onClose(CCObject*) {
    this->removeFromParentAndCleanup(true);
}

void BlanksMenuLayer::onTab(CCObject* sender) {
    m_tab = sender->getTag();
    m_scrollOffset = 0.f;
    this->scheduleOnce(schedule_selector(BlanksMenuLayer::rebuild), 0.02f);
}

void BlanksMenuLayer::onToggle(CCObject* sender) {
    int idx = sender->getTag();
    if (idx < 0 || idx >= kFeatureCount) return;
    const auto& f = kFeatures[idx];

    if (f.kind == 1) {
        featSet(f.key, !featOn(f.key));
        this->scheduleOnce(schedule_selector(BlanksMenuLayer::rebuild), 0.02f);
    } else if (f.kind == 0) {
        if (std::string(f.key) == "speed_idx") {
            Mod::get()->setSavedValue<int>("speed_idx", (speedIndex() + 1) % kSpeedCount);
        } else {
            Mod::get()->setSavedValue<int>("tps_idx", (tpsIndex() + 1) % kTpsCount);
        }
        this->scheduleOnce(schedule_selector(BlanksMenuLayer::rebuild), 0.02f);
    } else {
        // Action buttons run after the click is done.
        m_pendingAction = idx;
        this->scheduleOnce(schedule_selector(BlanksMenuLayer::runAction), 0.05f);
    }
}

void BlanksMenuLayer::runAction(float) {
    int idx = m_pendingAction;
    m_pendingAction = -1;
    if (idx < 0 || idx >= kFeatureCount) return;
    const auto& f = kFeatures[idx];
    if (f.kind != 2) return;

    std::string key = f.key;
    auto pl = PlayLayer::get();

    if (key == "instant_complete") {
        if (pl) pl->levelComplete();
    } else if (key == "startpos_switch") {
        if (!pl || !pl->m_startPosObjects) return;
        auto arr = pl->m_startPosObjects;
        int count = arr->count();
        if (count <= 0) return;

        int cur = -1;
        for (int i = 0; i < count; ++i) {
            if (arr->objectAtIndex(i) == pl->m_startPosObject) {
                cur = i;
                break;
            }
        }
        int next = (cur + 1) % count;
        auto pos = static_cast<StartPosObject*>(arr->objectAtIndex(next));
        if (pos) {
            pl->switchToStartPosObject(pos);
        }
    } else if (key == "restart_level") {
        if (pl) pl->resetLevel();
    } else if (key == "full_reset") {
        if (pl) pl->fullReset();
    } else if (key == "pause_level") {
        if (pl && !pl->m_isPaused) pl->pauseGame(false);
    } else if (key == "level_info") {
        if (pl) pl->toggleInfoLabel();
    }
}
