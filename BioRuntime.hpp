// Временная работа третьей главы: текущий этап, анимации, открытые панели и служебные таймеры биосферы.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "BioState.hpp"
namespace ooc {
struct BioRuntime {
    // Основной экземпляр хранит прогресс, а копия нужна для безопасной проверки действий.
    bio::Station state, preview;
    bio::Result result;
    std::array<sf::Texture, 3> rooms;
    sf::Texture sensorClose, filtersClose, cityArt, cabinetStates, sensorStates, channelStates;
    sf::RenderTexture note;
    bool loaded = false, running = false, apply = false, robotRunning = false, robotApply = false;
    bool sensorDoorClosed = true;
    int sensorPreviousFrame = -1;
    float sensorBlend = 1;
    int mode = 0;
    std::size_t step = 0, robotPC = 0;
    float clock = 0, stepClock = 0, opening = 0, ending = 0, radioTime = 0;
    unsigned hints = 0;
    std::vector<Op> robotInstructions;
    std::string robotLog;
    // Буфер владеет звуковыми данными и должен существовать всё время, пока воспроизводится звук.
    sf::SoundBuffer radioBuffer;
    sf::Sound voice;
    BroadcastPlayback radio;
};

} 
