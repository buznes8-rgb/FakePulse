#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <unordered_set>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

using namespace geode::prelude;

enum class DecoTheme { Neon = 0, Nature, Hell, Night, Winter, Summer, Crystal, Space };
enum class DecoLook { Clean = 0, GlowAura, RichDetail };

struct ThemeConfig {
    const char* name;
    const char* tag;
    int topId, botId;
    ccColor3B deepCol, baseCol, midCol, accentCol, glowCol;
};

static const std::vector<ThemeConfig> THEMES = {
    {"Neon",    "Cyber Neon + Laser Glow",    503, 503, {8,12,35},   {18,32,85},   {0,195,255},  {255,45,215}, {140,255,255}},
    {"Nature",  "Deep Forest + Sunbeams",     46,  47,  {16,32,16},  {32,68,30},   {68,160,55},  {145,240,85}, {210,255,140}},
    {"Hell",    "Magma Core + Fire Sparks",   46,  48,  {25,5,6},    {65,12,14},   {215,38,15},  {255,135,18}, {255,220,60}},
    {"Night",   "Crescent Moon + Starfield",  503, 0,   {8,10,32},   {16,24,68},   {42,75,170},  {170,215,255},{240,248,255}},
    {"Winter",  "Glacier Ice + Snowdrifts",   46,  48,  {22,52,88},  {52,115,175}, {130,210,255},{248,253,255},{215,250,255}},
    {"Summer",  "Golden Sun + Fluffy Clouds", 46,  0,   {75,35,10},  {150,78,24},  {245,150,38}, {125,230,75}, {255,238,115}},
    {"Crystal", "Amethyst Cave + Magic Aura", 48,  48,  {24,8,52},   {55,20,108},  {145,50,235}, {65,248,225}, {200,155,255}},
    {"Space",   "Ringed Planet + Nebula",     503, 503, {10,6,26},   {24,14,58},   {95,45,185},  {255,110,220},{130,210,255}}
};

static DecoTheme s_theme = DecoTheme::Night;
static DecoLook s_look = DecoLook::RichDetail;
static std::vector<GameObject*> s_lastCreated;

static int64_t packGrid(float x, float y) {
    return (static_cast<int64_t>(std::round(x / 30.f)) << 32) | static_cast<uint32_t>(std::round(y / 30.f));
}

void undoLastAutoDeco(EditorUI* editorUI) {
    if (!editorUI || !editorUI->m_editorLayer) return;
    if (s_lastCreated.empty()) {
        Notification::create("Nothing to undo!", NotificationIcon::Warning)->show();
        return;
    }
    int removed = 0;
    for (auto* obj : s_lastCreated) {
        if (obj && obj->getParent()) {
            editorUI->m_editorLayer->removeObject(obj, false);
            removed++;
        }
    }
    s_lastCreated.clear();
    editorUI->deselectAll();
    editorUI->updateButtons();
    Notification::create(fmt::format("Removed {} deco objects!", removed), NotificationIcon::Info)->show();
}

void runMasterAutoDeco(EditorUI* editorUI) {
    if (!editorUI || !editorUI->m_editorLayer) return;
    auto sel = editorUI->getSelectedObjects();
    if (!sel || sel->count() == 0) {
        Notification::create("Select blocks first!", NotificationIcon::Warning)->show();
        return;
    }

    auto layer = editorUI->m_editorLayer;
    const auto& cfg = THEMES[static_cast<size_t>(s_theme)];
    std::unordered_set<int64_t> occ;
    std::vector<GameObject*> blocks;
    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    int maxZ = 0;

    for (auto* obj : CCArrayExt<GameObject*>(sel)) {
        if (!obj) continue;
        CCPoint p = obj->getPosition();
        occ.insert(packGrid(p.x, p.y));
        blocks.push_back(obj);
        minX = std::min(minX, p.x); maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y); maxY = std::max(maxY, p.y);
        maxZ = std::max(maxZ, obj->m_zOrder);
    }

    s_lastCreated.clear();
    std::mt19937 rng(static_cast<unsigned int>(blocks.size() * 9973 + static_cast<int>(s_theme) * 257));
    std::uniform_real_distribution<float> d01(0.f, 1.f), jit(-9.f, 9.f), scR(0.35f, 0.92f);
    auto created = CCArray::create();

    auto spawn = [&](int id, CCPoint p, float rot, float sc, int z, ccColor3B col, GLubyte op = 255) {
        if (id <= 0) return;
        auto* o = layer->createObject(id, p, false);
        if (!o) return;
        o->m_isNoTouch = true;
        o->m_hasNoEffects = true;
        o->m_isDecoration = true;
        o->m_isDecoration2 = true;
        o->setRotation(rot);
        o->setScale(sc);
        o->m_zOrder = z;
        o->setColor(col);
        o->setOpacity(op);
        if (o->m_baseColor) o->m_baseColor->m_defaultColorID = 0;
        created->addObject(o);
        s_lastCreated.push_back(o);
    };

    float cx = (minX + maxX) * 0.5f;

    if (s_theme == DecoTheme::Night) {
        CCPoint mPos = {cx + 40.f, maxY + 100.f};
        spawn(1757, mPos, 0.f, 4.2f, maxZ - 6, {65, 115, 255}, 85);
        spawn(1757, mPos, 0.f, 2.4f, maxZ - 5, {175, 215, 255}, 175);
        spawn(1757, mPos, 0.f, 1.55f, maxZ - 4, {245, 250, 255}, 255);
        spawn(1757, {mPos.x - 9.f, mPos.y + 7.f}, 0.f, 1.35f, maxZ - 3, {12, 18, 52}, 245);

        int stars = std::max(14, static_cast<int>((maxX - minX) / 18.f));
        std::uniform_real_distribution<float> sx(minX - 45.f, maxX + 45.f), sy(maxY + 28.f, maxY + 145.f);
        for (int s = 0; s < stars; ++s) {
            CCPoint sp = {sx(rng), sy(rng)};
            float sc = scR(rng);
            ccColor3B sCol = (s % 3 == 0) ? ccColor3B{165, 215, 255} : ccColor3B{255, 255, 255};
            spawn(1764, sp, 45.f * (s % 4), sc, maxZ - 2, sCol, 240);
            if (sc > 0.75f) {
                spawn(1757, sp, 0.f, 0.85f, maxZ - 3, {150, 200, 255}, 115);
                spawn(503, sp, 0.f, 0.45f, maxZ - 2, sCol, 160);
                spawn(503, sp, 90.f, 0.45f, maxZ - 2, sCol, 160);
            }
        }
    } else if (s_theme == DecoTheme::Summer) {
        CCPoint sPos = {maxX - 25.f, maxY + 105.f};
        spawn(1757, sPos, 0.f, 4.6f, maxZ - 6, {255, 170, 35}, 100);
        spawn(1757, sPos, 0.f, 2.6f, maxZ - 5, {255, 220, 75}, 195);
        spawn(1757, sPos, 0.f, 1.55f, maxZ - 4, {255, 252, 205}, 255);
        for (int r = 0; r < 8; ++r) spawn(503, sPos, r * 22.5f, 2.4f, maxZ - 5, {255, 232, 125}, 125);

        CCPoint c1 = {minX + 30.f, maxY + 85.f};
        spawn(1757, c1, 0.f, 2.2f, maxZ - 2, {255, 255, 255}, 190);
        spawn(1757, {c1.x + 24.f, c1.y + 5.f}, 0.f, 1.8f, maxZ - 2, {255, 255, 255}, 180);
        spawn(1757, {c1.x - 22.f, c1.y - 3.f}, 0.f, 1.6f, maxZ - 2, {255, 255, 255}, 170);
    } else if (s_theme == DecoTheme::Space) {
        CCPoint pPos = {cx + 25.f, maxY + 105.f};
        spawn(1757, pPos, 0.f, 4.5f, maxZ - 6, {130, 55, 240}, 85);
        spawn(1757, pPos, 0.f, 2.1f, maxZ - 5, {255, 115, 210}, 220);
        spawn(1757, {pPos.x - 6.f, pPos.y + 6.f}, 0.f, 1.4f, maxZ - 4, {160, 220, 255}, 190);
        spawn(503, pPos, -22.f, 3.6f, maxZ - 3, {210, 180, 255}, 210);
        spawn(503, {pPos.x, pPos.y - 3.f}, -22.f, 3.2f, maxZ - 3, {120, 220, 255}, 170);
        int stars = std::max(18, static_cast<int>((maxX - minX) / 15.f));
        std::uniform_real_distribution<float> sx(minX - 50.f, maxX + 50.f), sy(maxY + 25.f, maxY + 150.f);
        for (int s = 0; s < stars; ++s)
            spawn(1764, {sx(rng), sy(rng)}, 45.f, scR(rng), maxZ - 2, (s % 2 == 0) ? ccColor3B{255,160,240} : ccColor3B{160,230,255}, 240);
    } else if (s_theme == DecoTheme::Winter) {
        int snow = std::max(15, static_cast<int>((maxX - minX) / 18.f));
        std::uniform_real_distribution<float> sx(minX - 40.f, maxX + 40.f), sy(maxY + 25.f, maxY + 135.f);
        for (int s = 0; s < snow; ++s) spawn(1764, {sx(rng), sy(rng)}, jit(rng) * 8.f, scR(rng), maxZ + 9, {238, 252, 255}, 235);
    }

    for (auto* obj : blocks) {
        CCPoint p = obj->getPosition();
        int z = obj->m_zOrder;

        bool top = occ.count(packGrid(p.x, p.y + 30.f)) > 0;
        bool bot = occ.count(packGrid(p.x, p.y - 30.f)) > 0;
        bool lft = occ.count(packGrid(p.x - 30.f, p.y)) > 0;
        bool rgt = occ.count(packGrid(p.x + 30.f, p.y)) > 0;
        bool edge = (!top || !bot || !lft || !rgt);
        bool corner = ((!top && !lft) || (!top && !rgt) || (!bot && !lft) || (!bot && !rgt));

        spawn(1753, p, 0.f, 1.0f, z + 1, edge ? cfg.baseCol : cfg.deepCol, 240);
        if (edge) {
            spawn(1753, p, 0.f, 0.84f, z + 2, cfg.midCol, 185);
            spawn(1753, p, 0.f, 0.62f, z + 3, cfg.deepCol, 165);
        }

        float gSc = (s_look == DecoLook::GlowAura) ? 1.3f : 0.88f;
        GLubyte gOp = (s_look == DecoLook::GlowAura) ? 210 : 145;
        spawn(1757, p, 0.f, gSc, z + 4, cfg.glowCol, gOp);

        if (!top) {
            spawn(503, {p.x, p.y + 14.5f}, 0.f, 1.0f, z + 6, cfg.accentCol);
            if (s_look != DecoLook::Clean) spawn(503, {p.x, p.y + 11.5f}, 0.f, 0.92f, z + 6, cfg.glowCol, 160);
        }
        if (!bot) spawn(503, {p.x, p.y - 14.5f}, 180.f, 1.0f, z + 6, cfg.midCol);
        if (!lft) {
            spawn(503, {p.x - 14.5f, p.y}, -90.f, 1.0f, z + 6, cfg.accentCol);
            if (s_look != DecoLook::Clean) spawn(503, {p.x - 11.5f, p.y}, -90.f, 0.92f, z + 6, cfg.glowCol, 160);
        }
        if (!rgt) {
            spawn(503, {p.x + 14.5f, p.y}, 90.f, 1.0f, z + 6, cfg.accentCol);
            if (s_look != DecoLook::Clean) spawn(503, {p.x + 11.5f, p.y}, 90.f, 0.92f, z + 6, cfg.glowCol, 160);
        }

        if (corner && s_look != DecoLook::Clean) {
            CCPoint cOff = {p.x + (!lft ? -13.f : 13.f), p.y + (!top ? 13.f : -13.f)};
            spawn(1757, cOff, 0.f, 0.85f, z + 7, cfg.glowCol, 210);
        }

        if (!top) {
            if (s_theme == DecoTheme::Hell) {
                spawn(1753, {p.x, p.y + 11.5f}, 0.f, 0.98f, z + 7, {255, 65, 10}, 240);
                spawn(46, {p.x, p.y + 16.5f}, 0.f, 1.08f, z + 8, {255, 180, 25});
                spawn(1757, {p.x, p.y + 20.f}, 0.f, 1.45f, z + 9, {255, 95, 15}, 155);
                if (d01(rng) < 0.75f) spawn(1764, {p.x + jit(rng), p.y + 28.f + d01(rng) * 22.f}, 0.f, scR(rng), z + 10, {255, 225, 75}, 245);
            } else if (s_theme == DecoTheme::Winter) {
                spawn(1753, {p.x, p.y + 12.f}, 0.f, 0.97f, z + 7, {235, 248, 255}, 245);
                spawn(46, {p.x, p.y + 16.f}, 0.f, 0.98f, z + 8, {255, 255, 255});
            } else if (s_theme == DecoTheme::Nature && s_look != DecoLook::Clean && d01(rng) < 0.45f) {
                spawn(1753, {p.x + 8.f, p.y + 38.f}, -25.f, 1.35f, z + 9, {230, 255, 160}, 75);
                spawn(46, {p.x, p.y + 16.f}, 0.f, 1.0f, z + 8, cfg.accentCol);
            } else if (cfg.topId > 0) {
                spawn(cfg.topId, {p.x, p.y + 16.f}, 0.f, 0.96f, z + 7, cfg.accentCol);
                if (s_look == DecoLook::RichDetail && d01(rng) < 0.68f)
                    spawn(cfg.topId, {p.x + jit(rng) * 0.45f, p.y + 16.8f}, 0.f, 0.72f, z + 8, cfg.glowCol);
            }
        }

        if (!bot && cfg.botId > 0 && s_look != DecoLook::Clean) {
            float hSc = (s_look == DecoLook::RichDetail) ? (0.85f + d01(rng) * 0.3f) : 0.75f;
            spawn(cfg.botId, {p.x, p.y - 16.f}, 180.f, hSc, z + 5, cfg.midCol);
        }

        if (edge && s_look != DecoLook::Clean && d01(rng) < 0.55f) {
            CCPoint pp = {p.x + (!lft ? -21.f : (!rgt ? 21.f : jit(rng))), p.y + (!top ? 25.f : (!bot ? -23.f : jit(rng)))};
            spawn(1764, pp, jit(rng) * 10.f, scR(rng), z + 10, cfg.glowCol, 225);
        }
    }

    if (created->count() > 0) {
        editorUI->deselectAll();
        editorUI->selectObjects(created, false);
        editorUI->updateButtons();
        Notification::create(fmt::format("{}: {} master deco objects!", cfg.name, created->count()), NotificationIcon::Success)->show();
    }
}

class AutoDecoPopup : public FLAlertLayer {
protected:
    EditorUI* m_ui = nullptr;
    CCLabelBMFont *m_tLbl = nullptr, *m_tagLbl = nullptr;
    CCLayerColor *m_b1 = nullptr, *m_b2 = nullptr, *m_b3 = nullptr;
    CCLayerColor *m_eT = nullptr, *m_eB = nullptr, *m_eL = nullptr, *m_eR = nullptr;
    CCLayerColor *m_orb = nullptr, *m_halo = nullptr, *m_moonCut = nullptr, *m_ring = nullptr;
    CCNode *m_topN = nullptr, *m_botN = nullptr, *m_pts = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_tBtns, m_lBtns;

    bool init(EditorUI* ui) {
        if (!FLAlertLayer::init(165)) return false;
        m_ui = ui;
        auto ws = CCDirector::sharedDirector()->getWinSize();

        auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({425.f, 268.f});
        bg->setPosition(ws / 2.f);
        m_mainLayer->addChild(bg);

        auto title = CCLabelBMFont::create("Auto Deco Studio", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({ws.width / 2.f, ws.height / 2.f + 114.f});
        m_mainLayer->addChild(title);

        auto cm = CCMenu::create();
        cm->setPosition({ws.width / 2.f - 194.f, ws.height / 2.f + 116.f});
        m_mainLayer->addChild(cm);
        auto cs = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        cs->setScale(0.75f);
        cm->addChild(CCMenuItemSpriteExtra::create(cs, this, menu_selector(AutoDecoPopup::onClose)));

        auto tm = CCMenu::create();
        tm->setPosition({ws.width / 2.f - 96.f, ws.height / 2.f + 64.f});
        m_mainLayer->addChild(tm);
        for (size_t i = 0; i < THEMES.size(); ++i) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(THEMES[i].name, "bigFont.fnt", "GJ_button_04.png", 0.50f),
                this, menu_selector(AutoDecoPopup::onTheme)
            );
            btn->setTag(static_cast<int>(i));
            btn->setPosition({(static_cast<float>(i % 2) - 0.5f) * 92.f, -static_cast<float>(i / 2) * 33.f});
            tm->addChild(btn);
            m_tBtns.push_back(btn);
        }

        auto pb = CCLayerColor::create({10, 12, 22, 235}, 178.f, 145.f);
        pb->setPosition({ws.width / 2.f + 18.f, ws.height / 2.f - 52.f});
        m_mainLayer->addChild(pb);

        auto ph = CCLabelBMFont::create("LIVE PREVIEW", "goldFont.fnt");
        ph->setScale(0.45f);
        ph->setPosition({89.f, 134.f});
        pb->addChild(ph);

        m_tLbl = CCLabelBMFont::create("", "bigFont.fnt");
        m_tLbl->setScale(0.42f);
        m_tLbl->setPosition({89.f, 120.f});
        pb->addChild(m_tLbl);

        m_halo = CCLayerColor::create({255, 255, 255, 70}, 26.f, 26.f); m_halo->setPosition({138.f, 92.f}); pb->addChild(m_halo);
        m_orb = CCLayerColor::create({255, 255, 255, 240}, 16.f, 16.f); m_orb->setPosition({143.f, 97.f}); pb->addChild(m_orb);
        m_moonCut = CCLayerColor::create({10, 12, 22, 245}, 11.f, 11.f); m_moonCut->setPosition({141.f, 102.f}); pb->addChild(m_moonCut);
        m_ring = CCLayerColor::create({210, 180, 255, 220}, 28.f, 3.f); m_ring->setPosition({137.f, 103.f}); m_ring->setRotation(-22.f); pb->addChild(m_ring);

        float bx = 82.f, by = 60.f, bs = 50.f;
        m_b1 = CCLayerColor::create({255,255,255,230}, bs, bs); m_b1->setPosition({bx-25.f, by-25.f}); pb->addChild(m_b1);
        m_b2 = CCLayerColor::create({255,255,255,190}, 40.f, 40.f); m_b2->setPosition({bx-20.f, by-20.f}); pb->addChild(m_b2);
        m_b3 = CCLayerColor::create({255,255,255,140}, 30.f, 30.f); m_b3->setPosition({bx-15.f, by-15.f}); pb->addChild(m_b3);

        m_eT = CCLayerColor::create({255,255,255,255}, bs, 4.f); m_eT->setPosition({bx-25.f, by+21.f}); pb->addChild(m_eT);
        m_eB = CCLayerColor::create({255,255,255,255}, bs, 4.f); m_eB->setPosition({bx-25.f, by-25.f}); pb->addChild(m_eB);
        m_eL = CCLayerColor::create({255,255,255,255}, 4.f, bs); m_eL->setPosition({bx-25.f, by-25.f}); pb->addChild(m_eL);
        m_eR = CCLayerColor::create({255,255,255,255}, 4.f, bs); m_eR->setPosition({bx+21.f, by-25.f}); pb->addChild(m_eR);

        m_topN = CCNode::create(); m_topN->setPosition({bx, by+25.f}); pb->addChild(m_topN);
        m_botN = CCNode::create(); m_botN->setPosition({bx, by-25.f}); pb->addChild(m_botN);
        for (int k = -2; k <= 2; ++k) {
            auto t = CCLayerColor::create({255,255,255,255}, 6.f, (k%2==0)?9.f:6.f); t->setPosition({k*9.f-3.f, 0.f}); t->setTag(100+k); m_topN->addChild(t);
            auto b = CCLayerColor::create({255,255,255,255}, 5.f, (k%2==0)?8.f:5.f); b->setPosition({k*9.f-2.5f, -((k%2==0)?8.f:5.f)}); b->setTag(200+k); m_botN->addChild(b);
        }

        m_pts = CCNode::create(); m_pts->setPosition({bx, by}); pb->addChild(m_pts);
        CCPoint po[5] = {{-42.f,34.f},{-18.f,44.f},{16.f,42.f},{-44.f,-15.f},{42.f,-18.f}};
        for (int k = 0; k < 5; ++k) {
            auto d = CCLayerColor::create({255,255,255,240}, 3.5f, 3.5f); d->setPosition(po[k]); d->setTag(300+k); m_pts->addChild(d);
        }

        m_tagLbl = CCLabelBMFont::create("", "chatFont.fnt");
        m_tagLbl->setScale(0.55f);
        m_tagLbl->setPosition({89.f, 12.f});
        pb->addChild(m_tagLbl);

        auto lm = CCMenu::create();
        lm->setPosition({ws.width / 2.f, ws.height / 2.f - 76.f});
        m_mainLayer->addChild(lm);
        const char* ln[3] = {"Classic", "Glow Aura", "Rich Detail"};
        for (int i = 0; i < 3; ++i) {
            auto btn = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(ln[i], "bigFont.fnt", "GJ_button_05.png", 0.48f),
                this, menu_selector(AutoDecoPopup::onLook)
            );
            btn->setTag(i);
            btn->setPosition({(i - 1) * 115.f, 0.f});
            lm->addChild(btn);
            m_lBtns.push_back(btn);
        }

        auto am = CCMenu::create();
        am->setPosition({ws.width / 2.f, ws.height / 2.f - 113.f});
        m_mainLayer->addChild(am);

        auto goBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Create Deco!", "goldFont.fnt", "GJ_button_01.png", 0.82f),
            this, menu_selector(AutoDecoPopup::onApply)
        );
        goBtn->setPosition({-65.f, 0.f});
        am->addChild(goBtn);

        auto undoBtn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Undo Deco", "goldFont.fnt", "GJ_button_06.png", 0.75f),
            this, menu_selector(AutoDecoPopup::onUndo)
        );
        undoBtn->setPosition({85.f, 0.f});
        am->addChild(undoBtn);

        refresh();
        return true;
    }

    void onTheme(CCObject* s) { s_theme = static_cast<DecoTheme>(s->getTag()); refresh(); }
    void onLook(CCObject* s) { s_look = static_cast<DecoLook>(s->getTag()); refresh(); }

    void refresh() {
        size_t idx = static_cast<size_t>(s_theme);
        const auto& cfg = THEMES[idx];
        m_tLbl->setString(cfg.name);
        m_tagLbl->setString(cfg.tag);
        m_b1->setColor(cfg.baseCol); m_b2->setColor(cfg.midCol); m_b3->setColor(cfg.glowCol);
        m_b3->setOpacity(s_look == DecoLook::GlowAura ? 220 : 145);
        m_eT->setColor(cfg.accentCol); m_eB->setColor(cfg.midCol);
        m_eL->setColor(cfg.accentCol); m_eR->setColor(cfg.accentCol);

        bool moon = (s_theme == DecoTheme::Night), sun = (s_theme == DecoTheme::Summer), space = (s_theme == DecoTheme::Space);
        m_orb->setVisible(moon || sun || space);
        m_halo->setVisible(moon || sun || space);
        m_moonCut->setVisible(moon);
        m_ring->setVisible(space);
        if (moon) { m_orb->setColor({240,248,255}); m_halo->setColor({110,165,255}); }
        else if (sun) { m_orb->setColor({255,240,120}); m_halo->setColor({255,165,40}); }
        else if (space) { m_orb->setColor({255,115,210}); m_halo->setColor({130,55,240}); }

        m_topN->setVisible(cfg.topId > 0);
        m_botN->setVisible(cfg.botId > 0 && s_look != DecoLook::Clean);
        for (int k = -2; k <= 2; ++k) {
            if (auto* n = static_cast<CCLayerColor*>(m_topN->getChildByTag(100+k))) n->setColor(cfg.accentCol);
            if (auto* n = static_cast<CCLayerColor*>(m_botN->getChildByTag(200+k))) n->setColor(cfg.midCol);
        }
        m_pts->setVisible(s_look != DecoLook::Clean || moon || sun || space);
        for (int k = 0; k < 5; ++k)
            if (auto* n = static_cast<CCLayerColor*>(m_pts->getChildByTag(300+k))) n->setColor(cfg.glowCol);

        for (size_t i = 0; i < m_tBtns.size(); ++i) m_tBtns[i]->setOpacity(i == idx ? 255 : 135);
        for (size_t i = 0; i < m_lBtns.size(); ++i) m_l
