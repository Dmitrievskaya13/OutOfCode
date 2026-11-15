// НАЗНАЧЕНИЕ ФАЙЛА: NetworkRuntime.hpp
// Временные данные четвёртой главы: изображения, звук, выбранный блок редактора и шаг анимации. Runtime дополняет модель State ресурсами интерфейса.
// Как читать: сначала смотрите имя функции, затем её входные данные и условия.
// Слова state/world/runtime — состояние/оборудование/временные ресурсы. Рисунок и логика связаны, но это разные операции.

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "NetworkState.hpp"
namespace ooc {
// Временные данные главы о массивах и связи. selected и source — пути внутри
// вложенного дерева блоков: они делают перетаскивание однозначным даже тогда,
// когда команда находится внутри тела for/if.
struct NetworkRuntime {
    network::Station state;
    network::Result result;
    std::array<sf::Texture, 3> rooms;
    sf::Texture wallSurface, floorSurface, ceilingSurface, cabinetStates, receiverStates;
    bool receiverOpen=false, robotRunning=false, robotApply=false, robotPreviewMode=false;
    network::Station robotPreview;
    std::vector<Block> robotProgram;
    std::vector<Op> robotInstructions;
    std::vector<std::vector<int>> robotPaths;
    std::size_t robotPC=0;
    float robotClock=0;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    sf::RenderTexture note;
    std::vector<network::Instruction> program;
    std::vector<int> selected, source;
    network::Instruction dragged;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    struct Slot {
        std::vector<int> parent;
        int index;
        float x, y;
    };
    // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    std::vector<Slot> slots;
    bool loaded = false, dragging = false, running = false, apply = false;
    int scroll = 0;
    std::size_t step = 0;
    // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    sf::Vector2f origin;
    float clock = 0, stepClock = 0, ending = 0;
    BroadcastPlayback radio;
    sf::SoundBuffer voiceBuffer;
    // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    sf::Sound voice;
    int robotRepeat = 4;
    std::string robotLog;
};
// Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
} // namespace ooc
