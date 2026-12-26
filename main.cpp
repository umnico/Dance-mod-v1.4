#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <cmath>

using namespace geode::prelude;

static int g_dance = 0;
static char const* NAMES[] = { "Desligado", "Balanco", "Pulo", "Giro", "Gelatina", "Moonwalk", "Toyota" };
static FMOD::Sound* g_sound = nullptr;
static FMOD::Channel* g_channel = nullptr;

static void startMusic() {
    auto engine = FMODAudioEngine::sharedEngine();
    if (g_channel) {
        g_channel->setPaused(false);
        return;
    }
    if (!g_sound) {
        auto path = (Mod::get()->getResourcesDir() / "toyota.mp3").string();
        engine->m_system->createSound(path.c_str(), FMOD_LOOP_NORMAL, nullptr, &g_sound);
    }
    if (!g_sound) return;
    engine->m_system->playSound(g_sound, nullptr, false, &g_channel);
    if (g_channel) g_channel->setVolume(engine->m_sfxVolume);
}

static void stopMusic() {
    if (g_channel) g_channel->stop();
    g_channel = nullptr;
}

struct Saved {
    bool active = false;
    float rot = 0.f, sx = 1.f, sy = 1.f;
    CCPoint pos;
};

class $modify(DancePlayLayer, PlayLayer) {
    struct Fields {
        float time = 0.f;
        Saved p1, p2;
    };

    void dance(PlayerObject* player, Saved& saved, float side) {
        if (!player || !player->m_mainLayer) return;
        auto layer = player->m_mainLayer;

        if (g_dance == 0) {
            if (saved.active) {
                layer->setRotation(saved.rot);
                layer->setScaleX(saved.sx);
                layer->setScaleY(saved.sy);
                layer->setPosition(saved.pos);
                saved.active = false;
            }
            return;
        }
        if (!saved.active) {
            saved = { true, layer->getRotation(), layer->getScaleX(), layer->getScaleY(), layer->getPosition() };
        }

        float power = static_cast<float>(Mod::get()->getSettingValue<double>("intensity"));
        float bpm = static_cast<float>(Mod::get()->getSettingValue<int64_t>("bpm"));
        float beat = m_fields->time * bpm / 60.f * 3.14159265f;
        float swing = std::sin(beat);
        float bounce = std::abs(swing);
        float rot = 0.f, x = 0.f, y = 0.f, sx = 1.f, sy = 1.f;

        if (g_dance == 1) {
            rot = swing * 25.f * power;
            y = bounce * 3.f;
        } else if (g_dance == 2) {
            y = bounce * 10.f;
        } else if (g_dance == 3) {
            rot = std::fmod(beat * 180.f / 3.14159265f, 360.f);
        } else if (g_dance == 4) {
            sx = 1.f + std::sin(beat * 2.f) * 0.25f * power;
            sy = 1.f - std::sin(beat * 2.f) * 0.25f * power;
        } else if (g_dance == 5) {
            x = swing * 8.f;
            rot = -12.f;
        } else if (g_dance == 6) {
            float press = (1.f - std::cos(beat)) / 2.f;
            sx = 1.f + press * 0.4f * power;
            sy = 1.f - press * 0.35f * power;
        }

        float fx = player->getScaleX() < 0 ? -1.f : 1.f;
        float fy = player->getScaleY() < 0 ? -1.f : 1.f;
        layer->setRotation((rot * side - player->getRotation()) * fx * fy);
        layer->setScaleX(sx * fx);
        layer->setScaleY(sy * fy);
        layer->setPosition({ x * power * side, y * power });
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_isPlatformer) return;
        m_fields->time += dt;
        if (g_dance == 6) startMusic();
        else stopMusic();
        dance(m_player1, m_fields->p1, 1.f);
        dance(m_player2, m_fields->p2, -1.f);
    }

    void pauseGame(bool p0) {
        if (g_channel) g_channel->setPaused(true);
        PlayLayer::pauseGame(p0);
    }

    void onQuit() {
        stopMusic();
        PlayLayer::onQuit();
    }
};

class $modify(DancePauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        auto play = PlayLayer::get();
        if (!play || !play->m_isPlatformer) return;
        auto menu = this->getChildByID("left-button-menu");
        if (!menu) return;

        auto sprite = ButtonSprite::create("Dancar");
        sprite->setScale(0.6f);
        auto button = CCMenuItemSpriteExtra::create(sprite, this, menu_selector(DancePauseLayer::onDance));
        menu->addChild(button);
        menu->updateLayout();
    }

    void onDance(CCObject*) {
        g_dance = (g_dance + 1) % 7;
        Notification::create(std::string("Danca: ") + NAMES[g_dance])->show();
    }
};
