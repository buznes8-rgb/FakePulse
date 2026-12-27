#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <random>
#include <vector>
#include <cmath>

using namespace geode::prelude;

// Глобальный счетчик нажатий игрока для передачи в PlayLayer
static std::vector<float> g_clickTimestamps;
static float g_levelTime = 0.0f;

class $modify(FakePulseBaseLayer, GJBaseGameLayer) {
    void handleButton(bool down, int button, bool isPlayer1) {
        GJBaseGameLayer::handleButton(down, button, isPlayer1);
        if (down && isPlayer1) {
            g_clickTimestamps.push_back(g_levelTime);
        }
    }
};

class $modify(FakePulsePlayLayer, PlayLayer) {
    struct Fields {
        CCNode* container = nullptr;
        CCLabelBMFont* pulseLabel = nullptr;
        CCLabelBMFont* heartLabel = nullptr;

        float currentBPM = 70.0f;
        float targetBPM = 70.0f;
        float updateTimer = 0.0f;
        float beatTimer = 0.0f;

        int minBPM = 70;
        int maxBPM = 180;
        float sensitivity = 1.0f;
        bool isEnabled = true;
    };

    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;

        g_clickTimestamps.clear();
        g_levelTime = 0.0f;

        m_fields->isEnabled = Mod::get()->getSettingValue<bool>("enabled");
        if (!m_fields->isEnabled) return true;

        m_fields->minBPM = Mod::get()->getSettingValue<int64_t>("min-bpm");
        m_fields->maxBPM = Mod::get()->getSettingValue<int64_t>("max-bpm");
        if (m_fields->maxBPM < m_fields->minBPM) {
            m_fields->maxBPM = m_fields->minBPM + 10;
        }
        m_fields->sensitivity = Mod::get()->getSettingValue<double>("sensitivity");
        bool showHeart = Mod::get()->getSettingValue<bool>("show-heart");
        float posX = Mod::get()->getSettingValue<double>("pos-x");
        float posY = Mod::get()->getSettingValue<double>("pos-y");
        float scale = Mod::get()->getSettingValue<double>("scale");

        m_fields->currentBPM = static_cast<float>(m_fields->minBPM);
        m_fields->targetBPM = m_fields->currentBPM;

        m_fields->container = CCNode::create();
        m_fields->container->setPosition({posX, posY});
        m_fields->container->setScale(scale);
        m_fields->container->setZOrder(105);
        this->addChild(m_fields->container);

        float textOffsetX = 0.0f;

        if (showHeart) {
            m_fields->heartLabel = CCLabelBMFont::create("<3", "bigFont.fnt");
            m_fields->heartLabel->setColor({255, 60, 80});
            m_fields->heartLabel->setAnchorPoint({0.0f, 0.5f});
            m_fields->heartLabel->setPosition({0.0f, 0.0f});
            m_fields->container->addChild(m_fields->heartLabel);
            textOffsetX = 48.0f;
        }

        m_fields->pulseLabel = CCLabelBMFont::create(
            fmt::format("{} BPM", m_fields->minBPM).c_str(),
            "bigFont.fnt"
        );
        m_fields->pulseLabel->setAnchorPoint({0.0f, 0.5f});
        m_fields->pulseLabel->setPosition({textOffsetX, 0.0f});
        m_fields->container->addChild(m_fields->pulseLabel);

        return true;
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_fields->isEnabled || !m_fields->pulseLabel) return;

        g_levelTime += dt;
        m_fields->updateTimer += dt;

        while (!g_clickTimestamps.empty() &&
               g_levelTime - g_clickTimestamps.front() > 2.0f) {
            g_clickTimestamps.erase(g_clickTimestamps.begin());
        }

        float updateInterval = std::max(0.15f, 0.5f / m_fields->sensitivity);

        if (m_fields->updateTimer >= updateInterval) {
            m_fields->updateTimer = 0.0f;

            float percent = this->getCurrentPercent();
            float cps = g_clickTimestamps.size() / 2.0f;

            float speedFactor = 0.0f;
            if (m_player1) {
                speedFactor = std::max(0.0f, (m_player1->m_playerSpeed - 0.9f) * 20.0f);
            }

            float range = static_cast<float>(m_fields->maxBPM - m_fields->minBPM);
            float progressPart = (percent / 100.0f) * (range * 0.5f);
            float actionPart = (cps * 5.0f + speedFactor) * m_fields->sensitivity;

            static std::random_device rd;
            static std::mt19937 gen(rd());
            std::uniform_int_distribution<> distrib(-3, 3);
            float noise = static_cast<float>(distrib(gen));

            m_fields->targetBPM = m_fields->minBPM + progressPart + actionPart + noise;

            if (m_fields->targetBPM < m_fields->minBPM) m_fields->targetBPM = static_cast<float>(m_fields->minBPM);
            if (m_fields->targetBPM > m_fields->maxBPM) m_fields->targetBPM = static_cast<float>(m_fields->maxBPM);
        }

        float reactionSpeed = 1.5f * m_fields->sensitivity;
        m_fields->currentBPM += (m_fields->targetBPM - m_fields->currentBPM) * dt * reactionSpeed;

        int displayBPM = static_cast<int>(std::round(m_fields->currentBPM));
        m_fields->pulseLabel->setString(fmt::format("{} BPM", displayBPM).c_str());

        float ratio = (m_fields->currentBPM - m_fields->minBPM) / std::max(1.0f, static_cast<float>(m_fields->maxBPM - m_fields->minBPM));
        if (ratio < 0.4f) {
            m_fields->pulseLabel->setColor({255, 255, 255});
        } else if (ratio < 0.75f) {
            m_fields->pulseLabel->setColor({255, 215, 70});
        } else {
            m_fields->pulseLabel->setColor({255, 65, 65});
        }

        if (m_fields->heartLabel) {
            float beatsPerSecond = m_fields->currentBPM / 60.0f;
            m_fields->beatTimer += dt * beatsPerSecond;
            float beatWave = std::sin(m_fields->beatTimer * 3.14159f * 2.0f);
            float heartScale = 1.0f + std::max(0.0f, beatWave) * 0.22f;
            m_fields->heartLabel->setScale(heartScale);
        }
    }

    void destroyPlayer(PlayerObject* player, GameObject* object) {
        PlayLayer::destroyPlayer(player, object);
        if (m_fields->isEnabled && player == m_player1 && !m_player1->m_isDead) {
            m_fields->currentBPM = std::min(
                static_cast<float>(m_fields->maxBPM),
                m_fields->currentBPM + 10.0f * m_fields->sensitivity
            );
        }
    }
};
