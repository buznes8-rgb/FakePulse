#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <unordered_set>
#include <vector>
#include <cmath>
#include <random>

using namespace geode::prelude;

enum class DecoTheme {
    Neon = 0,
    Nature,
    Hell,
    Night,
    Winter,
    Summer,
    Crystal
};

enum class DecoLook {
    Clean = 0,
    GlowAura,
    RichDetail
};

struct ThemeConfig {
    const char* name;
    const char* lookDesc;
    int baseFillId;
    int innerPatternId;
    int coreGlowId;
    int edgeLineId;
    int topFloraId;
    int bottomHangId;
    int particleId;
    int lightRayId;
    ccColor3B baseCol;
    ccColor3B midCol;
    ccColor3B accentCol;
    ccColor3B glowCol;
};

static const std::vector<ThemeConfig> THEMES = {
    {
        "Neon",
        "Neon cyber style: glowing perimeter outline, inner gradient and light flares.",
        211, 1753, 1329, 503, 503, 503, 1764, 1329,
        {15, 25, 55}, {0, 190, 255}, {255, 40, 210}, {120, 255, 255}
    },
    {
        "Nature",
        "Living forest: earthy base, lush grass on top, roots below and floating fireflies.",
        211, 1764, 1329, 503, 467, 468, 1764, 1329,
        {35, 55, 30}, {65, 145, 55}, {140, 230, 80}, {190, 255, 130}
    },
    {
        "Hell",
        "Fiery hell: dark obsidian inside, crimson edges, stalactites below and ash sparks.",
        211, 1757, 1329, 503, 503, 468, 1764, 1329,
        {45, 10, 12}, {180, 25, 20}, {255, 120, 20}, {255, 190, 60}
    },
    {
        "Night",
        "Starry night: deep blue tone, silver moonlight rim on top and twinkling stars.",
        211, 1764, 1329, 503, 503, 0, 1764, 1329,
        {18, 24, 65}, {45, 75, 165}, {160, 205, 255}, {210, 235, 255}
    },
    {
        "Winter",
        "Winter tale: icy gradient, fluffy snow caps on top, icicles below and snowflakes.",
        211, 1764, 1329, 503, 467, 468, 1764, 1329,
        {55, 105, 155}, {125, 195, 245}, {245, 252, 255}, {190, 240, 255}
    },
    {
        "Summer",
        "Summer sunset: warm golden-orange block, fresh grass on top and sunbeams.",
        211, 1764, 1329, 503, 467, 0, 1764, 1329,
        {135, 75, 25}, {235, 145, 40}, {125, 225, 75}, {255, 230, 120}
    },
    {
        "Crystal",
        "Crystal cavern: deep purple core, sharp crystals top & bottom, turquoise aura.",
        211, 1753, 1329, 503, 468, 468, 1764, 1329,
        {45, 18, 85}, {135, 45, 225}, {65, 245, 220}, {180, 140, 255}
    }
};

static DecoTheme s_selectedTheme = DecoTheme::Neon;
static DecoLook s_selectedLook = DecoLook::RichDetail;

static int64_t packGrid(float x, float y) {
    int gx = static_cast<int>(std::round(x / 30.0f));
    int gy = static_cast<int>(std::round(y / 30.0f));
    return (static_cast<int64_t>(gx) << 32) | (static_cast<uint32_t>(gy));
}

void runRichAutoDeco(EditorUI* editorUI) {
    if (!editorUI || !editorUI->m_editorLayer) return;

    auto selectedObjs = editorUI->getSelectedObjects();
    if (!selectedObjs || selectedObjs->count() == 0) {
        Notification::create("Select blocks first!", NotificationIcon::Warning)->show();
        return;
    }

    auto editorLayer = editorUI->m_editorLayer;
    const auto& cfg = THEMES[static_cast<size_t>(s_selectedTheme)];

    std::unordered_set<int64_t> occupied;
    std::vector<GameObject*> blocks;
    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        CCPoint p = obj->getPosition();
        occupied.insert(packGrid(p.x, p.y));
        blocks.push_back(obj);
    }

    std::mt19937 rng(static_cast<unsigned int>(blocks.size() * 7919 + static_cast<int>(s_selectedTheme) * 101));
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    std::uniform_real_distribution<float> jitter(-9.0f, 9.0f);
    std::uniform_real_distribution<float> scaleRand(0.45f, 0.95f);

    auto createdObjects = CCArray::create();

    auto spawnDeco = [&](int id, CCPoint p, float rot, float scale, int z, ccColor3B col, GLubyte opacity = 255) -> GameObject* {
        if (id <= 0) return nullptr;
        auto* o = editorLayer->createObject(id, p, false);
        if (!o) return nullptr;
        o->setRotation(rot);
        o->setScale(scale);
        o->m_zOrder = z;
        o->setColor(col);
        o->setOpacity(opacity);
        if (o->m_baseColor) {
            o->m_baseColor->m_defaultColorID = 0;
        }
        createdObjects->addObject(o);
        return o;
    };

    for (auto* obj : blocks) {
        CCPoint pos = obj->getPosition();
        int baseZ = obj->m_zOrder;

        bool hasTop    = occupied.count(packGrid(pos.x, pos.y + 30.0f)) > 0;
        bool hasBottom = occupied.count(packGrid(pos.x, pos.y - 30.0f)) > 0;
        bool hasLeft   = occupied.count(packGrid(pos.x - 30.0f, pos.y)) > 0;
        bool hasRight  = occupied.count(packGrid(pos.x + 30.0f, pos.y)) > 0;

        bool isOuterEdge = (!hasTop || !hasBottom || !hasLeft || !hasRight);

        // Layer 1: Base fill
        spawnDeco(cfg.baseFillId, pos, 0.0f, 1.0f, baseZ + 1, cfg.baseCol);

        // Layer 2: Inner bevel / depth gradient
        if (isOuterEdge) {
            spawnDeco(cfg.baseFillId, pos, 0.0f, 0.86f, baseZ + 2, cfg.midCol, 190);
        }

        // Layer 3: Inner texture pattern
        if (s_selectedLook != DecoLook::Clean && cfg.innerPatternId > 0) {
            float patternChance = (s_selectedLook == DecoLook::RichDetail) ? 0.85f : 0.45f;
            if (dist01(rng) <= patternChance) {
                float rot = (dist01(rng) > 0.5f) ? 90.0f : 0.0f;
                spawnDeco(cfg.innerPatternId, pos, rot, 0.78f, baseZ + 3, cfg.accentCol, 150);
            }
        }

        // Layer 4: Core inner glow
        if (cfg.coreGlowId > 0) {
            float glowScale = (s_selectedLook == DecoLook::GlowAura) ? 1.25f : 0.9f;
            GLubyte glowOp = (s_selectedLook == DecoLook::GlowAura) ? 210 : 135;
            spawnDeco(cfg.coreGlowId, pos, 0.0f, glowScale, baseZ + 4, cfg.glowCol, glowOp);
        }

        // Layer 5: Smart perimeter outline
        if (cfg.edgeLineId > 0) {
            if (!hasTop) {
                spawnDeco(cfg.edgeLineId, {pos.x, pos.y + 14.0f}, 0.0f, 1.0f, baseZ + 6, cfg.accentCol);
            }
            if (!hasBottom) {
                spawnDeco(cfg.edgeLineId, {pos.x, pos.y - 14.0f}, 180.0f, 1.0f, baseZ + 6, cfg.midCol);
            }
            if (!hasLeft) {
                spawnDeco(cfg.edgeLineId, {pos.x - 14.0f, pos.y}, -90.0f, 1.0f, baseZ + 6, cfg.accentCol);
            }
            if (!hasRight) {
                spawnDeco(cfg.edgeLineId, {pos.x + 14.0f, pos.y}, 90.0f, 1.0f, baseZ + 6, cfg.accentCol);
            }
        }

        // Layer 6: Top surface flora / snow / crystals / neon
        if (!hasTop && cfg.topFloraId > 0) {
            spawnDeco(cfg.topFloraId, {pos.x, pos.y + 14.5f}, 0.0f, 1.0f, baseZ + 7, cfg.accentCol);
            if (s_selectedLook == DecoLook::RichDetail && dist01(rng) < 0.65f) {
                spawnDeco(cfg.topFloraId, {pos.x + jitter(rng) * 0.4f, pos.y + 15.5f}, 0.0f, 0.75f, baseZ + 8, cfg.glowCol);
            }
        }

        // Layer 7: Bottom overhang (icicles / roots / stalactites)
        if (!hasBottom && cfg.bottomHangId > 0 && s_selectedLook != DecoLook::Clean) {
            float hangScale = (s_selectedLook == DecoLook::RichDetail) ? 1.05f : 0.8f;
            spawnDeco(cfg.bottomHangId, {pos.x, pos.y - 14.5f}, 180.0f, hangScale, baseZ + 5, cfg.midCol);
        }

        // Layer 8: Ambient particles & light rays
        if (isOuterEdge && s_selectedLook != DecoLook::Clean) {
            if (s_selectedLook == DecoLook::GlowAura && cfg.lightRayId > 0 && !hasTop && dist01(rng) < 0.55f) {
                spawnDeco(cfg.lightRayId, {pos.x, pos.y + 24.0f}, 0.0f, 1.45f, baseZ + 9, cfg.glowCol, 120);
            }

            if (cfg.particleId > 0 && dist01(rng) < 0.6f) {
                CCPoint pPos = {
                    pos.x + (!hasLeft ? -20.0f : (!hasRight ? 20.0f : jitter(rng))),
                    pos.y + (!hasTop ? 24.0f : (!hasBottom ? -22.0f : jitter(rng)))
                };
                spawnDeco(cfg.particleId, pPos, jitter(rng) * 10.0f, scaleRand(rng), baseZ + 10, cfg.glowCol, 220);
            }
        }
    }

    if (createdObjects->count() > 0) {
        editorUI->deselectAll();
        editorUI->selectObjects(createdObjects, false);
        editorUI->updateButtons();
        Notification::create(
            fmt::format("{}: created {} objects!", cfg.name, createdObjects->count()),
            NotificationIcon::Success
        )->show();
    }
}

class AutoDecoPopup : public FLAlertLayer {
protected:
    EditorUI* m_editorUI = nullptr;
    CCLabelBMFont* m_themeTitleLabel = nullptr;
    CCLabelBMFont* m_previewDescLabel = nullptr;
    CCLayerColor* m_swatch1 = nullptr;
    CCLayerColor* m_swatch2 = nullptr;
    CCLayerColor* m_swatch3 = nullptr;
    std::vector<CCMenuItemSpriteExtra*> m_themeButtons;
    std::vector<CCMenuItemSpriteExtra*> m_lookButtons;

    bool init(EditorUI* editorUI) {
        if (!FLAlertLayer::init(150)) return false;
        m_editorUI = editorUI;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({390.f, 255.f});
        bg->setPosition(winSize / 2.f);
        m_mainLayer->addChild(bg);

        auto title = CCLabelBMFont::create("Auto Deco Studio", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({winSize.width / 2.f, winSize.height / 2.f + 106.f});
        m_mainLayer->addChild(title);

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({winSize.width / 2.f - 178.f, winSize.height / 2.f + 110.f});
        m_mainLayer->addChild(closeMenu);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(
            closeSpr, this, menu_selector(AutoDecoPopup::onCloseBtn)
        );
        closeMenu->addChild(closeBtn);

        // Theme buttons (2 rows)
        auto themeMenu = CCMenu::create();
        themeMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f + 66.f});
        m_mainLayer->addChild(themeMenu);

        for (size_t i = 0; i < THEMES.size(); ++i) {
            auto spr = ButtonSprite::create(THEMES[i].name, "bigFont.fnt", "GJ_button_04.png", 0.55f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(AutoDecoPopup::onSelectTheme)
            );
            btn->setTag(static_cast<int>(i));

            float col = static_cast<float>(i % 4) - 1.5f;
            float row = static_cast<float>(i / 4);
            btn->setPosition({col * 84.f, -row * 34.f});

            themeMenu->addChild(btn);
            m_themeButtons.push_back(btn);
        }

        // Preview card
        auto previewBg = CCLayerColor::create({0, 0, 0, 125}, 345.f, 68.f);
        previewBg->setPosition({winSize.width / 2.f - 172.5f, winSize.height / 2.f - 54.f});
        m_mainLayer->addChild(previewBg);

        m_themeTitleLabel = CCLabelBMFont::create("", "goldFont.fnt");
        m_themeTitleLabel->setScale(0.55f);
        m_themeTitleLabel->setAnchorPoint({0.f, 0.5f});
        m_themeTitleLabel->setPosition({12.f, 52.f});
        previewBg->addChild(m_themeTitleLabel);

        m_swatch1 = CCLayerColor::create({255, 255, 255, 255}, 16.f, 16.f);
        m_swatch1->setPosition({272.f, 44.f});
        previewBg->addChild(m_swatch1);

        m_swatch2 = CCLayerColor::create({255, 255, 255, 255}, 16.f, 16.f);
        m_swatch2->setPosition({294.f, 44.f});
        previewBg->addChild(m_swatch2);

        m_swatch3 = CCLayerColor::create({255, 255, 255, 255}, 16.f, 16.f);
        m_swatch3->setPosition({316.f, 44.f});
        previewBg->addChild(m_swatch3);

        m_previewDescLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_previewDescLabel->setScale(0.62f);
        m_previewDescLabel->setWidth(320.f);
        m_previewDescLabel->setAnchorPoint({0.f, 1.f});
        m_previewDescLabel->setPosition({12.f, 38.f});
        previewBg->addChild(m_previewDescLabel);

        // Look style buttons
        auto lookMenu = CCMenu::create();
        lookMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 74.f});
        m_mainLayer->addChild(lookMenu);

        const char* lookNames[3] = {"Classic", "Glow Aura", "Rich Detail"};
        for (int i = 0; i < 3; ++i) {
            auto spr = ButtonSprite::create(lookNames[i], "bigFont.fnt", "GJ_button_05.png", 0.48f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(AutoDecoPopup::onSelectLook)
            );
            btn->setTag(i);
            btn->setPosition({(i - 1) * 108.f, 0.f});
            lookMenu->addChild(btn);
            m_lookButtons.push_back(btn);
        }

        // Apply button
        auto actionMenu = CCMenu::create();
        actionMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 108.f});
        m_mainLayer->addChild(actionMenu);

        auto goSpr = ButtonSprite::create("Create Deco!", "goldFont.fnt", "GJ_button_01.png", 0.85f);
        auto goBtn = CCMenuItemSpriteExtra::create(
            goSpr, this, menu_selector(AutoDecoPopup::onApply)
        );
        actionMenu->addChild(goBtn);

        refreshPreview();
        return true;
    }

    void onSelectTheme(CCObject* sender) {
        s_selectedTheme = static_cast<DecoTheme>(sender->getTag());
        refreshPreview();
    }

    void onSelectLook(CCObject* sender) {
        s_selectedLook = static_cast<DecoLook>(sender->getTag());
        refreshPreview();
    }

    void refreshPreview() {
        size_t idx = static_cast<size_t>(s_selectedTheme);
        const auto& cfg = THEMES[idx];

        m_themeTitleLabel->setString(fmt::format("Theme: {}", cfg.name).c_str());
        m_previewDescLabel->setString(cfg.lookDesc);
        m_swatch1->setColor(cfg.baseCol);
        m_swatch2->setColor(cfg.midCol);
        m_swatch3->setColor(cfg.accentCol);

        for (size_t i = 0; i < m_themeButtons.size(); ++i) {
            m_themeButtons[i]->setOpacity(i == idx ? 255 : 135);
        }
        for (size_t i = 0; i < m_lookButtons.size(); ++i) {
            m_lookButtons[i]->setOpacity(i == static_cast<size_t>(s_selectedLook) ? 255 : 135);
        }
    }

    void onCloseBtn(CCObject*) {
        this->keyBackClicked();
    }

    void onApply(CCObject*) {
        auto ui = m_editorUI;
        this->keyBackClicked();
        runRichAutoDeco(ui);
    }

public:
    static AutoDecoPopup* create(EditorUI* editorUI) {
        auto ret = new AutoDecoPopup();
        if (ret && ret->init(editorUI)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }
};

class $modify(RichAutoDecoEditorUI, EditorUI) {
    struct Fields {
        CCMenuItemSpriteExtra* m_autoDecoBtn = nullptr;
    };

    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        auto winSize = CCDirector::sharedDirector()->getWinSize();
        auto menu = CCMenu::create();
        menu->setPosition({winSize.width / 2.f, winSize.height - 42.f});
        menu->setID("auto-deco-floating-menu"_spr);
        this->addChild(menu, 100);

        auto spr = ButtonSprite::create("Auto Deco", "goldFont.fnt", "GJ_button_01.png", 0.75f);
        auto btn = CCMenuItemSpriteExtra::create(
            spr, this, menu_selector(RichAutoDecoEditorUI::onOpenAutoDeco)
        );
        btn->setVisible(false);
        menu->addChild(btn);

        m_fields->m_autoDecoBtn = btn;
        return true;
    }

    void updateButtons() {
        EditorUI::updateButtons();
        if (m_fields->m_autoDecoBtn) {
            auto sel = this->getSelectedObjects();
            bool hasSelection = sel && sel->count() > 0;
            m_fields->m_autoDecoBtn->setVisible(hasSelection);
        }
    }

    void onOpenAutoDeco(CCObject*) {
        AutoDecoPopup::create(this)->show();
    }
};
