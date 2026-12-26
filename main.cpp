#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <cmath>

using namespace geode::prelude;

static int g_dance = 0;
static char const* NAMES[] = { "Desligado", "Balanco", "Pulo", "Giro", "Gelatina", "Moonwalk", "Toyota" };
static FMOD::Sound* g_sound = nullptr;
static FMOD::Channel* g_channel = nullptr;

static void startMusic() {
    auto engine = FMODAudioEngine::sharedEngine();
    if (engine->m_backgroundMusicChannel) engine->m_backgroundMusicChannel->setVolume(0.f);
    if (g_channel) {
        bool paused = false;
        g_channel->getPaused(&paused);
        if (paused) g_channel->setPaused(false);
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
    if (!g_channel) return;
    g_channel->stop();
    g_channel = nullptr;
    auto engine = FMODAudioEngine::sharedEngine();
    if (engine->m_backgroundMusicChannel) engine->m_backgroundMusicChannel->setVolume(engine->m_musicVolume);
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

    void restore(PlayerObject* player, Saved& saved) {
        if (!player || !saved.active) return;
        player->setRotation(saved.rot);
        player->setScaleX(saved.sx);
        player->setScaleY(saved.sy);
        player->cocos2d::CCSprite::setPosition(saved.pos);
        saved.active = false;
    }

    void dance(PlayerObject* player, Saved& saved, float side) {
        if (!player || g_dance == 0) return;
        saved = { true, player->getRotation(), player->getScaleX(), player->getScaleY(), player->getPosition() };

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

        // em pe mesmo com gravidade invertida
        player->setRotation(rot * side);
        player->setScaleX(saved.sx * sx);
        player->setScaleY(std::abs(saved.sy) * sy);
        player->cocos2d::CCSprite::setPosition(saved.pos + CCPoint{ x * power * side, y * power });
    }

    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);
        if (!m_isPlatformer) return;
        auto style = Mod::get()->getSettingValue<std::string>("style");
        g_dance = 0;
        for (int i = 0; i < 7; i++) {
            if (style == NAMES[i]) g_dance = i;
        }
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

// desfaz a danca antes do jogo calcular a fisica, assim a hitbox nao muda
class $modify(GJBaseGameLayer) {
    void update(float dt) {
        if (auto play = PlayLayer::get(); play && static_cast<GJBaseGameLayer*>(play) == this) {
            auto self = static_cast<DancePlayLayer*>(play);
            self->restore(play->m_player1, self->m_fields->p1);
            self->restore(play->m_player2, self->m_fields->p2);
        }
        GJBaseGameLayer::update(dt);
    }
};
