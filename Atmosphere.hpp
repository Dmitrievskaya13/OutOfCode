// Синтез звуков шагов и механизмов, управление фоновым шумом и громкостью эффектов.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include <SFML/Audio.hpp>
#include <array>
#include <vector>
#include <cmath>
#include <algorithm>
#include <cstdint>
#include <stdexcept>
namespace ooc {
class Atmosphere {
    std::array<sf::SoundBuffer, 8> buffers;
    sf::Sound fan, hum, crackle, turbine;
    std::array<sf::Sound, 8> voices;
    unsigned voice = 0;
    bool silent = true;
    float footClock = 0;
    unsigned foot = 0;
    float fanLevel = 0, humLevel = 0, turbineLevel = 0;
    // Собираем звуковую волну из отдельных тонов. Готовые отсчёты передаём в звуковой буфер SFML.
    static std::vector<sf::Int16> synth(int kind) {
        constexpr int rate = 22050;
        const float duration = kind < 3    ? 2.f

                               : kind == 3 ? .22f
                               : kind == 4 ? .15f
                               : kind == 5 ? .9f
                               : kind == 6 ? 1.5f

: .45f;
        std::vector<sf::Int16> pcm(static_cast<std::size_t>(duration * rate));
        std::uint32_t seed = 0x4467u;
        float filtered = 0;
        for (std::size_t i = 0; i < pcm.size(); ++i) {
            float t = float(i) / rate;
            seed = seed * 1664525u + 1013904223u;
            float noise = float((seed >> 8) & 65535) / 32767.5f - 1;
            filtered = filtered * .94f + noise * .06f;
            float sample = 0;
            auto tone = [&](float hz) { return std::sin(t * hz * 6.2831853f); };
            switch (kind) {
            case 0:
                sample = .12f * tone(75) + .05f * tone(150) + filtered * .6f;
                break;
            case 1:
                sample = .19f * tone(50) + .06f * tone(100) + .025f * tone(200);
                break;
            case 2: {
                float burst = std::pow(std::max(0.f, tone(7)), 28.f);
                sample = noise * burst * .35f;
                break;
            }
            case 3:
                sample = (noise * .42f + tone(110) * .3f + tone(370) * .09f) * std::exp(-t * 23);
                break;
            case 4:
                sample = (noise * .6f + tone(820) * .3f) * std::exp(-t * 65);
                break;
            case 5:
                sample = (filtered * .6f + noise * .1f) * std::sin(t / duration * 3.14159265f);
                break;
            case 6:
                sample = (tone(63) * .19f + tone(126) * .07f + filtered * .4f) *
                         std::sin(t / duration * 3.14159265f);
                break;
            default:
                sample = (tone(523.25f) + tone(659.25f) * .5f) * .13f * std::exp(-t * 8);
                break;
            }
            if (kind < 3) {
                float edge = std::min(t / .025f, (duration - t) / .025f);
                sample *= std::clamp(edge, 0.f, 1.f);
            }
            pcm[i] = static_cast<sf::Int16>(std::clamp(sample, -.9f, .9f) * 32767);
        }
        return pcm;
    }
  public:
    unsigned events = 0, footsteps = 0;
    // Создаём буферы один раз, чтобы при каждом шаге или щелчке не синтезировать звук заново.
    void initialize(bool muted) {
        silent = muted;
        for (int i = 0; i < 8; ++i) {
            auto pcm = synth(i);
            if (!buffers[i].loadFromSamples(pcm.data(), pcm.size(), 1, 22050))
                throw std::runtime_error("Could not initialize mechanical audio");
        }
        auto loop = [&](sf::Sound &sound, int index) {
            sound.setBuffer(buffers[index]);
            sound.setLoop(true);
            sound.setVolume(0);
            sound.setRelativeToListener(true);
            sound.setAttenuation(0);
        };
        loop(fan, 0);
        loop(hum, 1);
        loop(crackle, 2);
        loop(turbine, 0);
        crackle.setRelativeToListener(false);
        crackle.setMinDistance(1.5f);
        crackle.setAttenuation(.8f);
    }
    // Для короткого эффекта выбираем звук и его громкость отдельно от постоянного шума помещения.
    void effect(int kind, float volume = 26.f, float pitch = 1.f) {
        ++events;
        if (silent)
            return;
        auto &sound = voices[voice++ % voices.size()];
        sound.stop();
        sound.setBuffer(buffers[std::clamp(kind, 3, 7)]);
        sound.setRelativeToListener(true);
        sound.setAttenuation(0);
        sound.setVolume(volume);
        sound.setPitch(pitch);
        sound.play();
    }
    // Пересчитываем громкость по времени кадра. При открытой панели фоновый шум становится тише.
    void update(float dt, int room, bool module, bool cooling, bool faulty, int spinning,
                bool moving, bool enabled, bool panelOpen) {
        auto approach = [&](float &current, float target) {
            current += (target - current) * std::min(1.f, dt * 1.8f);
        };
        approach(fanLevel, cooling ? 16.f : 5.f);
        approach(humLevel, module ? 12.f : 3.f);
        approach(turbineLevel, float(spinning) * 5.f);
        if (enabled && moving) {
            footClock += dt;
            if (footClock >= .44f) {
                footClock = 0;
                ++footsteps;
                effect(3, 23.f, foot++ % 2 ? 1.07f : .94f);
            }
        } else
            footClock = 0;
        auto set = [&](sf::Sound &s, float volume) {
            if (silent || !enabled) {
                s.stop();
                return;
            }
            s.setVolume(volume * (panelOpen ? .62f : 1.f));
            if (s.getStatus() != sf::Sound::Playing)
                s.play();
        };
        set(fan, fanLevel);
        fan.setPitch(cooling ? 1.15f : .8f);
        set(hum, humLevel);
        set(turbine, room == 2 ? turbineLevel : 0);
        turbine.setPitch(.6f + turbineLevel * .055f);
        crackle.setPosition(room == 0 ? .65f : .08f, 1.95f, .1f);
        set(crackle, faulty ? 19.f : 0);
    }
};

} 
