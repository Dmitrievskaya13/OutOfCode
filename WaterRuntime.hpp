// НАЗНАЧЕНИЕ ФАЙЛА: WaterRuntime.hpp
// Временные данные водного уровня: ресурсы, голосовые реплики, редактор маршрута и предпросмотр робота. Постоянный прогресс хранится внутри water.state.
// Как читать: сначала смотрите имя функции, затем её входные данные и условия.
// Слова state/world/runtime — состояние/оборудование/временные ресурсы. Рисунок и логика связаны, но это разные операции.

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "WaterState.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
namespace ooc {
// Временные данные отображения и редактора второй главы. Они намеренно отделены
// от WaterState: открытие панели или перетаскивание команды не должны навсегда
// менять сохранённый сюжет, пока игровое действие не выполнено успешно.
struct WaterRuntime {
    BroadcastPlayback announcements, dialogue, companionChat, restoredAnnouncements;
    water::WaterState state;
    water::RobotLevel preview;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    std::array<sf::Texture, 3> rooms;
    sf::RenderTexture noteSurface;
    sf::Texture liftOpen, liftClosed, pipeDry, pipeFull;
    sf::Texture filterClosed, dockStates, leverStates;
    sf::Texture robot, terrain, cartridge, greenhouse, supplyOpen, supplyEmpty, filterClose,
        // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
        filterEmpty, hatch, hand, crate, engineers;
    sf::SoundBuffer voiceBuffer, successVoiceBuffer;
    sf::Sound voice;
    sf::SoundBuffer dialogueBuffer;
    // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
    // Отделяем проверочный режим от настоящего применения. Симуляция и тесты должны показывать результат без случайного изменения реального прогресса или пользовательского сохранения.
    sf::Sound archiveVoice;
    sf::SoundBuffer companionBuffer;
    sf::Sound companionVoice;
    bool loaded = false, previewMode = false, running = false, armMode = false, paused = false,
         // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
         // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
         grid = true, resumeAvailable = false;
    bool pendingArchive = false, archivePlaying = false, pendingDiscovery = false, dragging = false,
         armDragging = false, returned = false;
    unsigned hints = 0;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    bool chatting = false;
    float companionTime = 0;
    Point3 liftFrom;
    float liftYaw = 0, liftPitch = 0;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    float departure = 0, boxLift = 0;
    float clock = 0, stepClock = 0, archiveTime = 0, radioTime = -1, ending = 0, moveFade = 0,
          discoveryTime = 0;
    int selectedTop = -1, selectedChild = -1, dragTop = -1, dragChild = -1, scroll = 0,
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        armSource = -1;
    water::Block dragBlock;
    water::ArmOp armBlock = water::ArmOp::Align;
    sf::Vector2f dragOrigin, visual{0, 4};
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    Point3 follower{2.5f, .1f, 3.0f};
    struct Slot {
        int top, child;
        float x, y;
    };
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    std::vector<Slot> slots;
    water::PumpResult pumpResult;
    std::size_t pumpStep = 0;
    bool pumpRunning = false, pumpApply = false;
    // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
    // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
    std::string archiveLine() const {
        auto line = dialogue.subtitle();
        if (!line.empty())
            return line;
        // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
        // Повторяем обработку элементов или шагов. Границы цикла определяют число итераций; в массиве с N элементами последним допустимым индексом обычно является N−1.
        for (auto it = dialogue.cues.rbegin(); it != dialogue.cues.rend(); ++it)
            if (dialogue.elapsed >= it->start)
                return it->text;
        return dialogue.cues.empty() ? "" : dialogue.cues.front().text;
    }
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    std::filesystem::path savePath;
};
} // namespace ooc
