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
            auto spr = ButtonSprite::create(lookNames[i], "bigFont.fnt", "GJ_button_05.png", 0.48f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(AutoDecoPopup::onSelectLook)
            );
            btn->setTag(i);
            btn->setPosition({(i - 1) * 115.f, 0.f});
            lookMenu->addChild(btn);
            m_lookButtons.push_back(btn);
        }

        auto actionMenu = CCMenu::create();
        actionMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 112.f});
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

        m_themeTitleLabel->setString(cfg.name);
        m_previewTagLabel->setString(cfg.previewTag);

        m_prevBaseBlock->setColor(cfg.baseCol);
        m_prevInnerBlock->setColor(cfg.midCol);
        m_prevCoreGlow->setColor(cfg.glowCol);
        m_prevCoreGlow->setOpacity(s_selectedLook == DecoLook::GlowAura ? 220 : 145);

        m_prevTopEdge->setColor(cfg.accentCol);
        m_prevBottomEdge->setColor(cfg.midCol);
        m_prevLeftEdge->setColor(cfg.accentCol);
        m_prevRightEdge->setColor(cfg.accentCol);

        bool isMoon = (s_selectedTheme == DecoTheme::Night);
        bool isSun = (s_selectedTheme == DecoTheme::Summer);
        m_prevCelestialOrb->setVisible(isMoon || isSun);
        m_prevCelestialHalo->setVisible(isMoon || isSun);
        if (isMoon) {
            m_prevCelestialOrb->setColor({240, 248, 255});
            m_prevCelestialHalo->setColor({110, 165, 255});
        } else if (isSun) {
            m_prevCelestialOrb->setColor({255, 240, 120});
            m_prevCelestialHalo->setColor({255, 165, 40});
        }

        m_prevTopSpikes->setVisible(cfg.topDecoId > 0);
        for (int k = -2; k <= 2; ++k) {
            if (auto* node = static_cast<CCLayerColor*>(m_prevTopSpikes->getChildByTag(100 + k))) {
                node->setColor(cfg.accentCol);
            }
        }

        bool showBottom = (cfg.bottomDecoId > 0 && s_selectedLook != DecoLook::Clean);
        m_prevBottomSpikes->setVisible(showBottom);
        for (int k = -2; k <= 2; ++k) {
            if (auto* node = static_cast<CCLayerColor*>(m_prevBottomSpikes->getChildByTag(200 + k))) {
                node->setColor(cfg.midCol);
            }
        }

        bool showParticles = (s_selectedLook != DecoLook::Clean || isMoon || isSun);
        m_prevParticles->setVisible(showParticles);
        for (int k = 0; k < 5; ++k) {
            if (auto* node = static_cast<CCLayerColor*>(m_prevParticles->getChildByTag(300 + k))) {
                node->setColor(cfg.glowCol);
            }
        }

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
            auto spr = ButtonSprite::create(lookNames[i], "bigFont.fnt", "GJ_button_05.png", 0.48f);
            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(AutoDecoPopup::onSelectLook)
            );
            btn->setTag(i);
            btn->setPosition({(i - 1) * 115.f, 0.f});
            lookMenu->addChild(btn);
            m_lookButtons.push_back(btn);
        }

        auto actionMenu = CCMenu::create();
        actionMenu->setPosition({winSize.width / 2.f, winSize.height / 2.f - 112.f});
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

        m_themeTitleLabel->setString(cfg.name);
        m_previewTagLabel->setString(cfg.previewTag);

        m_prevBaseBlock->setColor(cfg.baseCol);
        m_prevInnerBlock->setColor(cfg.midCol);
        m_prevCoreGlow->setColor(cfg.glowCol);
        m_prevCoreGlow->setOpacity(s_selectedLook == DecoLook::GlowAura ? 220 : 145);

        m_prevTopEdge->setColor(cfg.accentCol);
        m_prevBottomEdge->setColor(cfg.midCol);
        m_prevLeftEdge->setColor(cfg.accentCol);
        m_prevRightEdge->setColor(cfg.accentCol);

        bool isMoon = (s_selectedTheme == DecoTheme::Night);
        bool isSun = (s_selectedTheme == DecoTheme::Summer);
        m_prevCelestialOrb->setVisible(isMoon || isSun);
        m_prevCelestialHalo->setVisible(isMoon || isSun);
        if (isMoon) {
            m_prevCelestialOrb->setColor({240, 248, 255});
            m_prevCelestialHalo->setColor({110, 165, 255});
        } else if (isSun) {
            m_prevCelestialOrb->setColor({255, 240, 120});
            m_prevCelestialHalo->setColor({255, 165, 40});
        }

        m_prevTopSpikes->setVisible(cfg.topDecoId > 0);
        for (int k = -2; k <= 2; ++k) {
            if (auto* node = static_cast<CCLayerColor*>(m_prevTopSpikes->getChildByTag(100 + k))) {
                node->setColor(cfg.accentCol);
            }
        }

        bool showBottom = (cfg.bottomDecoId > 0 && s_selectedLook != DecoLook::Clean);
        m_prevBottomSpikes->setVisible(showBottom);
        for (int k = -2; k <= 2; ++k) {
            if (auto* node = static_cast<CCLayerColor*>(m_prevBottomSpikes->getChildByTag(200 + k))) {
                node->setColor(cfg.midCol);
            }
        }

        bool showParticles = (s_selectedLook != DecoLook::Clean || isMoon || isSun);
        m_prevParticles->setVisible(showParticles);
        for (int k = 0; k < 5; ++k) {
            if (auto* node = static_cast<CCLayerColor*>(m_prevParticles->getChildByTag(300 + k))) {
                node->setColor(cfg.glowCol);
            }
        }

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
