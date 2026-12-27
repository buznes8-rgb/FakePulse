#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <unordered_set>
#include <vector>
#include <cmath>
#include <random>
#include <algorithm>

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
    const char* previewTag;
    int glowFillId;      // 1753: мягкий градиентный блок свечения (без хитбокса)
    int softGlowId;      // 1757: круглое мягкое свечение / ореол
    int edgeLineId;      // 503: тонкая декоративная линия контура
    int topDecoId;       // 46: трава / листва / наросты (без коллизий)
    int bottomDecoId;    // 48: сосульки / корни / сталактиты (без коллизий)
    int starSparkId;     // 1764: световые точки / звезды / искры
    ccColor3B baseCol;
    ccColor3B midCol;
    ccColor3B accentCol;
    ccColor3B glowCol;
};

static const std::vector<ThemeConfig> THEMES = {
    {
        "Neon",
        "Cyber Neon + Laser Beams",
        1753, 1757, 503, 503, 503, 1764,
        {15, 25, 70}, {0, 195, 255}, {255, 45, 215}, {120, 255, 255}
    },
    {
        "Nature",
        "Lush Grass + Sunbeams & Fireflies",
        1753, 1757, 503, 46, 47, 1764,
        {30, 65, 30}, {65, 155, 55}, {135, 235, 80}, {200, 255, 130}
    },
    {
        "Hell",
        "Boiling Lava + Fire & Ember Sparks",
        1753, 1757, 503, 46, 48, 1764,
        {55, 10, 12}, {210, 35, 15}, {255, 130, 15}, {255, 215, 50}
    },
    {
        "Night",
        "Glowing Moon + Starry Sky",
        1753, 1757, 503, 503, 0, 1764,
        {14, 20, 62}, {38, 68, 155}, {160, 205, 255}, {235, 245, 255}
    },
    {
        "Winter",
        "Snow Caps + Icicles & Snowflakes",
        1753, 1757, 503, 46, 48, 1764,
        {50, 110, 170}, {125, 205, 255}, {245, 252, 255}, {210, 248, 255}
    },
    {
        "Summer",
        "Bright Sun + Clouds & Meadow",
        1753, 1757, 503, 46, 0, 1764,
        {145, 75, 22}, {240, 145, 35}, {120, 225, 70}, {255, 235, 110}
    },
    {
        "Crystal",
        "Crystal Spires + Magic Aura",
        1753, 1757, 503, 48, 48, 1764,
        {50, 18, 98}, {140, 48, 230}, {65, 245, 225}, {195, 150, 255}
    }
};

static DecoTheme s_selectedTheme = DecoTheme::Night;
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

    float minX = 1e9f, maxX = -1e9f, minY = 1e9f, maxY = -1e9f;
    int maxZ = 0;

    for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
        if (!obj) continue;
        CCPoint p = obj->getPosition();
        occupied.insert(packGrid(p.x, p.y));
        blocks.push_back(obj);

        minX = std::min(minX, p.x);
        maxX = std::max(maxX, p.x);
        minY = std::min(minY, p.y);
        maxY = std::max(maxY, p.y);
        maxZ = std::max(maxZ, obj->m_zOrder);
    }

    std::mt19937 rng(static_cast<unsigned int>(blocks.size() * 7919 + static_cast<int>(s_selectedTheme) * 131));
    std::uniform_real_distribution<float> dist01(0.0f, 1.0f);
    std::uniform_real_distribution<float> jitter(-10.0f, 10.0f);
    std::uniform_real_distribution<float> starScale(0.35f, 0.95f);

    auto createdObjects = CCArray::create();

    auto spawnDeco = [&](int id, CCPoint p, float rot, float scale, int z, ccColor3B col, GLubyte opacity = 255) -> GameObject* {
        if (id <= 0) return nullptr;
        auto* o = editorLayer->createObject(id, p, false);
        if (!o) return nullptr;

        o->m_isNoTouch = true;
        o->m_hasNoEffects = true;
        o->m_isDecoration = true;
        o->m_isDecoration2 = true;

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

    // =========================================================================
    // 1. УНИКАЛЬНЫЕ НЕБЕСНЫЕ И АТМОСФЕРНЫЕ ЭЛЕМЕНТЫ ПО ТЕМАМ (Луна, Солнце, Лава)
    // =========================================================================
    float centerX = (minX + maxX) * 0.5f;

    if (s_selectedTheme == DecoTheme::Night) {
        // Сияющая Луна в небе над постройкой + ореол + звездное небо
        CCPoint moonPos = {centerX + 35.f, maxY + 95.f};
        spawnDeco(cfg.softGlowId, moonPos, 0.0f, 3.8f, maxZ - 5, {80, 130, 255}, 95);   // Внешний лунный ореол
        spawnDeco(cfg.softGlowId, moonPos, 0.0f, 2.3f, maxZ - 4, {180, 215, 255}, 180); // Средний свет Луны
        spawnDeco(cfg.softGlowId, moonPos, 0.0f, 1.45f, maxZ - 3, {245, 250, 255}, 255); // Ядро Луны

        // Звездное небо вокруг и над конструкцией
        int starCount = std::max(10, static_cast<int>((maxX - minX) / 22.f));
        std::uniform_real_distribution<float> skyX(minX - 40.f, maxX + 40.f);
        std::uniform_real_distribution<float> skyY(maxY + 30.f, maxY + 135.f);
        for (int s = 0; s < starCount; ++s) {
            CCPoint sp = {skyX(rng), skyY(rng)};
            float sc = starScale(rng);
            ccColor3B starCol = (s % 3 == 0) ? ccColor3B{160, 210, 255} : ccColor3B{255, 255, 255};
            spawnDeco(cfg.starSparkId, sp, 45.f * (s % 4), sc, maxZ - 2, starCol, 235);
            if (sc > 0.72f) {
                spawnDeco(cfg.softGlowId, sp, 0.0f, 0.75f, maxZ - 3, {150, 200, 255}, 110);
            }
        }
    }
    else if (s_selectedTheme == DecoTheme::Summer) {
        // Яркое летнее Солнце с расходящимися лучами и пушистыми облаками
        CCPoint sunPos = {maxX - 20.f, maxY + 100.f};
        spawnDeco(cfg.softGlowId, sunPos, 0.0f, 4.4f, maxZ - 5, {255, 175, 40}, 105);
        spawnDeco(cfg.softGlowId, sunPos, 0.0f, 2.5f, maxZ - 4, {255, 220, 80}, 200);
        spawnDeco(cfg.softGlowId, sunPos, 0.0f, 1.5f, maxZ - 3, {255, 250, 200}, 255);

        // Солнечные лучи
        for (int r = 0; r < 6; ++r) {
            spawnDeco(cfg.edgeLineId, sunPos, r * 30.f, 2.2f, maxZ - 4, {255, 230, 120}, 130);
        }

        // Облака в небе
        CCPoint cloud1 = {minX + 25.f, maxY + 80.f};
        spawnDeco(cfg.softGlowId, cloud1, 0.0f, 2.1f, maxZ - 2, {255, 255, 255}, 185);
        spawnDeco(cfg.softGlowId, {cloud1.x + 22.f, cloud1.y + 4.f}, 0.0f, 1.7f, maxZ - 2, {255, 255, 255}, 175);
        spawnDeco(cfg.softGlowId, {cloud1.x - 20.f, cloud1.y - 2.f}, 0.0f, 1.5f, maxZ - 2, {255, 255, 255}, 165);
    }
    else if (s_selectedTheme == DecoTheme::Winter) {
        // Снегопад в небе над уровнем
        int snowCount = std::max(12, static_cast<int>((maxX - minX) / 20.f));
        std::uniform_real_distribution<float> snowX(minX - 35.f, maxX + 35.f);
        std::uniform_real_distribution<float> snowY(maxY + 25.f, maxY + 125.f);
        for (int s = 0; s < snowCount; ++s) {
            CCPoint sp = {snowX(rng), snowY(rng)};
            spawnDeco(cfg.starSparkId, sp, jitter(rng) * 8.f, starScale(rng), maxZ + 8, {235, 250, 255}, 230);
        }
    }

    // =========================================================================
    // 2. ПОБЛОЧНЫЙ УМНЫЙ ДЕКОР СТРУКТУР (Лава, Огонь, Трава, Сугробы, Неон)
    // =========================================================================
    for (auto* obj : blocks) {
        CCPoint pos = obj->getPosition();
        int baseZ = obj->m_zOrder;

        bool hasTop    = occupied.count(packGrid(pos.x, pos.y + 30.0f)) > 0;
        bool hasBottom = occupied.count(packGrid(pos.x, pos.y - 30.0f)) > 0;
        bool hasLeft   = occupied.count(packGrid(pos.x - 30.0f, pos.y)) > 0;
        bool hasRight  = occupied.count(packGrid(pos.x + 30.0f, pos.y)) > 0;

        bool isOuterEdge = (!hasTop || !hasBottom || !hasLeft || !hasRight);

        // Базовая глубокая заливка блока
        spawnDeco(cfg.glowFillId, pos, 0.0f, 1.0f, baseZ + 1, cfg.baseCol, 225);

        // Внутренний объемный переход
        if (isOuterEdge) {
            spawnDeco(cfg.glowFillId, pos, 0.0f, 0.82f, baseZ + 2, cfg.midCol, 190);
        }

        // Внутреннее ядро свечения
        if (cfg.softGlowId > 0) {
            float glowScale = (s_selectedLook == DecoLook::GlowAura) ? 1.25f : 0.85f;
            GLubyte glowOp = (s_selectedLook == DecoLook::GlowAura) ? 205 : 140;
            spawnDeco(cfg.softGlowId, pos, 0.0f, glowScale, baseZ + 3, cfg.glowCol, glowOp);
        }

        // Четкий контур по открытым сторонам
        if (cfg.edgeLineId > 0) {
            if (!hasTop) {
                spawnDeco(cfg.edgeLineId, {pos.x, pos.y + 14.5f}, 0.0f, 1.0f, baseZ + 5, cfg.accentCol);
            }
            if (!hasBottom) {
                spawnDeco(cfg.edgeLineId, {pos.x, pos.y - 14.5f}, 180.0f, 1.0f, baseZ + 5, cfg.midCol);
            }
            if (!hasLeft) {
                spawnDeco(cfg.edgeLineId, {pos.x - 14.5f, pos.y}, -90.0f, 1.0f, baseZ + 5, cfg.accentCol);
            }
            if (!hasRight) {
                spawnDeco(cfg.edgeLineId, {pos.x + 14.5f, pos.y}, 90.0f, 1.0f, baseZ + 5, cfg.accentCol);
            }
        }

        // СПЕЦИАЛЬНЫЙ ВЕРХНИЙ СЛОЙ ДЛЯ КАЖДОЙ ТЕМЫ
        if (!hasTop) {
            if (s_selectedTheme == DecoTheme::Hell) {
                // Кипящая лава по поверхности + языки пламени вверх + искры
                spawnDeco(cfg.glowFillId, {pos.x, pos.y + 11.f}, 0.0f, 0.98f, baseZ + 6, {255, 65, 10}, 235);
                spawnDeco(cfg.topDecoId, {pos.x, pos.y + 16.5f}, 0.0f, 1.05f, baseZ + 7, {255, 175, 25}, 255);
                spawnDeco(cfg.softGlowId, {pos.x, pos.y + 18.f}, 0.0f, 1.35f, baseZ + 8, {255, 95, 15}, 150);
                if (dist01(rng) < 0.7f) {
                    spawnDeco(cfg.starSparkId, {pos.x + jitter(rng), pos.y + 28.f + dist01(rng) * 18.f}, 0.0f, starScale(rng), baseZ + 9, {255, 220, 70}, 240);
                }
            }
            else if (s_selectedTheme == DecoTheme::Winter) {
                // Пышный белый сугроб сверху блока
                spawnDeco(cfg.glowFillId, {pos.x, pos.y + 12.f}, 0.0f, 0.96f, baseZ + 6, {235, 248, 255}, 240);
                spawnDeco(cfg.topDecoId, {pos.x, pos.y + 16.f}, 0.0f, 0.95f, baseZ + 7, {255, 255, 255}, 255);
            }
            else if (cfg.topDecoId > 0) {
                // Трава / Кристаллы / Неон
                spawnDeco(cfg.topDecoId, {pos.x, pos.y + 16.0f}, 0.0f, 0.95f, baseZ + 6, cfg.accentCol);
                if (s_selectedLook == DecoLook::RichDetail && dist01(rng) < 0.65f) {
                    spawnDeco(cfg.topDecoId, {pos.x + jitter(rng) * 0.45f, pos.y + 16.5f}, 0.0f, 0.7f, baseZ + 7, cfg.glowCol);
                }
            }
        }

        // Нижний рельеф (сосульки / корни / огненные сталактиты)
        if (!hasBottom && cfg.bottomDecoId > 0 && s_selectedLook != DecoLook::Clean) {
            float hangScale = (s_selectedLook == DecoLook::RichDetail) ? 0.98f : 0.75f;
            spawnDeco(cfg.bottomDecoId, {pos.x, pos.y - 16.0f}, 180.0f, hangScale, baseZ + 4, cfg.midCol);
        }

        // Светлячки / магические искры на краях
        if (isOuterEdge && s_selectedLook != DecoLook::Clean && cfg.starSparkId > 0) {
            if (dist01(rng) < 0.5f) {
                CCPoint pPos = {
                    pos.x + (!hasLeft ? -20.0f : (!hasRight ? 20.0f : jitter(rng))),
                    pos.y + (!hasTop ? 24.0f : (!hasBottom ? -22.0f : jitter(rng)))
                };
                spawnDeco(cfg.starSparkId, pPos, jitter(rng) * 10.0f, starScale(rng), baseZ + 9, cfg.glowCol, 220);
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
    CCLabelBMFont* m_previewTagLabel = nullptr;

    CCLayerColor* m_prevBaseBlock = nullptr;
    CCLayerColor* m_prevInnerBlock = nullptr;
    CCLayerColor* m_prevCoreGlow = nullptr;
    CCLayerColor* m_prevTopEdge = nullptr;
    CCLayerColor* m_prevBottomEdge = nullptr;
    CCLayerColor* m_prevLeftEdge = nullptr;
    CCLayerColor* m_prevRightEdge = nullptr;
    CCLayerColor* m_prevCelestialOrb = nullptr;
    CCLayerColor* m_prevCelestialHalo = nullptr;
    CCNode* m_prevTopSpikes = nullptr;
    CCNode* m_prevBottomSpikes = nullptr;
    CCNode* m_prevParticles = nullptr;

    std::vector<CCMenuItemSpriteExtra*> m_themeButtons;
    std::vector<CCMenuItemSpriteExtra*> m_lookButtons;

    bool init(EditorUI* editorUI) {
        if (!FLAlertLayer::init(165)) return false;
        m_editorUI = editorUI;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        auto bg = extension::CCScale9Sprite::create("GJ_square01.png");
        bg->setContentSize({420.f, 265.f});
        bg->setPosition(winSize / 2.f);
        m_mainLayer->addChild(bg);

        auto title = CCLabelBMFont::create("Auto Deco Studio", "goldFont.fnt");
        title->setScale(0.75f);
        title->setPosition({winSize.width / 2.f, winSize.height / 2.f + 112.f});
        m_mainLayer->addChild(title);

        auto closeMenu = CCMenu::create();
        closeMenu->setPosition({winSize.width / 2.f - 192.f, winSize.height / 2.f + 114.f});
        m_mainLayer->addChild(closeMenu);

        auto closeSpr = CCSprite::createWithSpriteFrameName("GJ_closeBtn_001.png");
        closeSpr->setScale(0.75f);
        auto closeBtn = CCMenuItemSpriteExtra::create(
            closeSpr, this, menu_selector(AutoDecoPopup::onCloseBtn)
        );
        closeMenu->addChild(closeBtn);

        auto themeMenu = CCMenu::create();
        themeMenu->setPosition({winSize.width / 2.f - 95.f, winSize.height / 2.f + 64.f});
        m_mainLayer->addChild(themeMenu);

        for (size_t i = 0; i < THEMES.size(); ++i) {
            auto spr = ButtonSprite::create(THEMES[i].name, "bigFont.fnt", "GJ_button_04.png", 0.52f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(AutoDecoPopup::onSelectTheme)
            );
            btn->setTag(static_cast<int>(i));

            float col = static_cast<float>(i % 2) - 0.5f;
            float row = static_cast<float>(i / 2);
            btn->setPosition({col * 92.f, -row * 34.f});

            themeMenu->addChild(btn);
            m_themeButtons.push_back(btn);
        }

        auto previewBox = CCLayerColor::create({10, 12, 22, 235}, 175.f, 145.f);
        previewBox->setPosition({winSize.width / 2.f + 18.f, winSize.height / 2.f - 52.f});
        m_mainLayer->addChild(previewBox);

        auto prevHeader = CCLabelBMFont::create("LIVE PREVIEW", "goldFont.fnt");
        prevHeader->setScale(0.45f);
        prevHeader->setPosition({87.5f, 134.f});
        previewBox->addChild(prevHeader);

        m_themeTitleLabel = CCLabelBMFont::create("", "bigFont.fnt");
        m_themeTitleLabel->setScale(0.42f);
        m_themeTitleLabel->setPosition({87.5f, 120.f});
        previewBox->addChild(m_themeTitleLabel);

        // Луна / Солнце в превью (в правом верхнем углу окна превью)
        m_prevCelestialHalo = CCLayerColor::create({255, 255, 255, 70}, 26.f, 26.f);
        m_prevCelestialHalo->setPosition({136.f, 92.f});
        previewBox->addChild(m_prevCelestialHalo);

        m_prevCelestialOrb = CCLayerColor::create({255, 255, 255, 240}, 16.f, 16.f);
        m_prevCelestialOrb->setPosition({141.f, 97.f});
        previewBox->addChild(m_prevCelestialOrb);

        float bx = 82.f;
        float by = 60.f;
        float bSize = 50.f;

        m_prevBaseBlock = CCLayerColor::create({255, 255, 255, 230}, bSize, bSize);
        m_prevBaseBlock->setPosition({bx - bSize / 2.f, by - bSize / 2.f});
        previewBox->addChild(m_prevBaseBlock);

        m_prevInnerBlock = CCLayerColor::create({255, 255, 255, 190}, bSize - 10.f, bSize - 10.f);
        m_prevInnerBlock->setPosition({bx - (bSize - 10.f) / 2.f, by - (bSize - 10.f) / 2.f});
        previewBox->addChild(m_prevInnerBlock);

        m_prevCoreGlow = CCLayerColor::create({255, 255, 255, 140}, bSize - 20.f, bSize - 20.f);
        m_prevCoreGlow->setPosition({bx - (bSize - 20.f) / 2.f, by - (bSize - 20.f) / 2.f});
        previewBox->addChild(m_prevCoreGlow);

        m_prevTopEdge = CCLayerColor::create({255, 255, 255, 255}, bSize, 4.f);
        m_prevTopEdge->setPosition({bx - bSize / 2.f, by + bSize / 2.f - 4.f});
        previewBox->addChild(m_prevTopEdge);

        m_prevBottomEdge = CCLayerColor::create({255, 255, 255, 255}, bSize, 4.f);
        m_prevBottomEdge->setPosition({bx - bSize / 2.f, by - bSize / 2.f});
        previewBox->addChild(m_prevBottomEdge);

        m_prevLeftEdge = CCLayerColor::create({255, 255, 255, 255}, 4.f, bSize);
        m_prevLeftEdge->setPosition({bx - bSize / 2.f, by - bSize / 2.f});
        previewBox->addChild(m_prevLeftEdge);

        m_prevRightEdge = CCLayerColor::create({255, 255, 255, 255}, 4.f, bSize);
        m_prevRightEdge->setPosition({bx + bSize / 2.f - 4.f, by - bSize / 2.f});
        previewBox->addChild(m_prevRightEdge);

        m_prevTopSpikes = CCNode::create();
        m_prevTopSpikes->setPosition({bx, by + bSize / 2.f});
        previewBox->addChild(m_prevTopSpikes);
        for (int k = -2; k <= 2; ++k) {
            auto tuft = CCLayerColor::create({255, 255, 255, 255}, 6.f, (k % 2 == 0) ? 9.f : 6.f);
            tuft->setPosition({k * 9.f - 3.f, 0.f});
            tuft->setTag(100 + k);
            m_prevTopSpikes->addChild(tuft);
        }

        m_prevBottomSpikes = CCNode::create();
        m_prevBottomSpikes->setPosition({bx, by - bSize / 2.f});
        previewBox->addChild(m_prevBottomSpikes);
        for (int k = -2; k <= 2; ++k) {
            auto hang = CCLayerColor::create({255, 255, 255, 255}, 5.f, (k % 2 == 0) ? 8.f : 5.f);
            hang->setPosition({k * 9.f - 2.5f, -((k % 2 == 0) ? 8.f : 5.f)});
            hang->setTag(200 + k);
            m_prevBottomSpikes->addChild(hang);
        }

        m_prevParticles = CCNode::create();
        m_prevParticles->setPosition({bx, by});
        previewBox->addChild(m_prevParticles);
        CCPoint pOffsets[5] = {{-42.f, 34.f}, {-18.f, 44.f}, {16.f, 42.f}, {-44.f, -15.f}, {42.f, -18.f}};
        for (int k = 0; k < 5; ++k) {
            auto dot = CCLayerColor::create({255, 255, 255, 240}, 3.5f, 3.5f);
            dot->setPosition(pOffsets[k]);
            dot->setTag(300 + k);
            m_prevParticles->addChild(dot);
        }

        m_previewTagLabel = CCLabelBMFont::create("", "chatFont.fnt");
        m_previewTagLabel->setScale(0.56f);
        m_previewTagLabel->setPosition({87.5f, 12.f});
        previewBox->addChild(m_previewTagLabel);

        auto lookMenu = CCMenu::create();
        lookMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 76.f});
        m_mainLayer->addChild(lookMenu);

        const char* lookNames[3] = {"Classic", "Glow Aura", "Rich Detail"};
        for (int i = 0; i < 3; ++i) {
            auto spr = ButtonSprite::create(lookNa
