// Временное состояние второй главы: открытые окна, анимации, радио, робот и текущая подача воды.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "WaterState.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
namespace ooc {
struct WaterRuntime {
    BroadcastPlayback announcements, dialogue, companionChat, restoredAnnouncements;
    water::WaterState state;
    // Копия робота используется для проверки. Перемещения в ней не расходуют ход действующего робота.
    water::RobotLevel preview;

    std::array<sf::Texture, 3> rooms;
    sf::RenderTexture noteSurface;
    sf::Texture liftOpen, liftClosed, pipeDry, pipeFull;
    sf::Texture filterClosed, dockStates, leverStates;
    sf::Texture robot, terrain, cartridge, greenhouse, supplyOpen, supplyEmpty, filterClose,
        filterEmpty, hatch, hand, crate, engineers;
    // Буфер владеет звуковыми данными и должен существовать всё время, пока воспроизводится звук.
    sf::SoundBuffer voiceBuffer, successVoiceBuffer;
    sf::Sound voice;
    sf::SoundBuffer dialogueBuffer;
    sf::Sound archiveVoice;
    sf::SoundBuffer companionBuffer;
    sf::Sound companionVoice;
    bool loaded = false, previewMode = false, running = false, armMode = false, paused = false,
         grid = true, resumeAvailable = false;
    bool pendingArchive = false, archivePlaying = false, pendingDiscovery = false, dragging = false,
         armDragging = false, returned = false;
    unsigned hints = 0;
    bool chatting = false;
    float companionTime = 0;
    Point3 liftFrom;
    float liftYaw = 0, liftPitch = 0;
    float departure = 0, boxLift = 0;
    float clock = 0, stepClock = 0, archiveTime = 0, radioTime = -1, ending = 0, moveFade = 0,
          discoveryTime = 0;
    int selectedTop = -1, selectedChild = -1, dragTop = -1, dragChild = -1, scroll = 0,
        armSource = -1;
    water::Block dragBlock;
    water::ArmOp armBlock = water::ArmOp::Align;
    sf::Vector2f dragOrigin, visual{0, 4};
    Point3 follower{2.5f, .1f, 3.0f};
    // Путь к родителю и индекс задают место вставки в программе, а координаты задают его положение на экране.
    struct Slot {
        int top, child;
        float x, y;
    };
    std::vector<Slot> slots;
    water::PumpResult pumpResult;
    std::size_t pumpStep = 0;
    bool pumpRunning = false, pumpApply = false;
    std::string archiveLine() const {
        auto line = dialogue.subtitle();
        if (!line.empty())
            return line;
        for (auto it = dialogue.cues.rbegin(); it != dialogue.cues.rend(); ++it)
            if (dialogue.elapsed >= it->start)
                return it->text;
        return dialogue.cues.empty() ? "" : dialogue.cues.front().text;
    }
    std::filesystem::path savePath;
};
} 
