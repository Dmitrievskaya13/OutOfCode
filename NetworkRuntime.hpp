// Временное состояние сетевой главы: активные панели, эффекты, таймеры и этапы, которые не нужно хранить в постоянном сохранении.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "NetworkState.hpp"
namespace ooc {
struct NetworkRuntime {
    network::Station state;
    network::Result result;
    // Текстуры помещений храним между кадрами, чтобы не читать изображения с диска при каждом повороте камеры.
    std::array<sf::Texture, 3> rooms;
    sf::Texture wallSurface, floorSurface, ceilingSurface, cabinetStates, receiverStates;
    bool receiverOpen=false, robotRunning=false, robotApply=false, robotPreviewMode=false;
    network::Station robotPreview;
    std::vector<Block> robotProgram;
    std::vector<Op> robotInstructions;
    std::vector<std::vector<int>> robotPaths;
    std::size_t robotPC=0;
    float robotClock=0;
    sf::RenderTexture note;
    std::vector<network::Instruction> program;
    // Пути различают выделенную строку и исходное место перетаскиваемой команды внутри дерева.
    std::vector<int> selected, source;
    network::Instruction dragged;
    struct Slot {
        std::vector<int> parent;
        int index;
        float x, y;
    };
    std::vector<Slot> slots;
    bool loaded = false, dragging = false, running = false, apply = false;
    int scroll = 0;
    std::size_t step = 0;

sf::Vector2f origin;
    float clock = 0, stepClock = 0, ending = 0;
    BroadcastPlayback radio;
    // Буфер владеет звуковыми данными и должен существовать всё время, пока воспроизводится звук.
    sf::SoundBuffer voiceBuffer;
    sf::Sound voice;
    int robotRepeat = 4;
    std::string robotLog;
};

} 
