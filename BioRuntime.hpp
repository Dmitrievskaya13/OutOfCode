// НАЗНАЧЕНИЕ ФАЙЛА: BioRuntime.hpp
// Временные ресурсы биосферы: текстуры, звуки, текущая программа и состояние воспроизведения. Их не нужно путать с постоянными результатами ремонта в Station.
// Как читать: сначала смотрите имя функции, затем её входные данные и условия.
// Слова state/world/runtime — состояние/оборудование/временные ресурсы. Рисунок и логика связаны, но это разные операции.

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "BioState.hpp"
namespace ooc {
// Runtime-данные нужны только запущенной главе о биосфере. В отличие от
// BioState (который сохраняется), текстуры, таймеры и временные результаты
// предпросмотра безопасно исчезают при перезапуске главы.
struct BioRuntime {
    bio::Station state, preview;
    bio::Result result;
    std::array<sf::Texture, 3> rooms;
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    sf::Texture sensorClose, filtersClose, cityArt, cabinetStates, sensorStates, channelStates;
    sf::RenderTexture note;
    bool loaded = false, running = false, apply = false, robotRunning = false, robotApply = false;
    // Дверца — визуальный этап ремонта; старые сохранения исправного датчика открываются с закрытым кожухом.
    bool sensorDoorClosed = true;
    int sensorPreviousFrame = -1;
    float sensorBlend = 1;
    int mode = 0;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    std::size_t step = 0, robotPC = 0;
    float clock = 0, stepClock = 0, opening = 0, ending = 0, radioTime = 0;
    unsigned hints = 0;
    std::vector<Op> robotInstructions;
    // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
    std::string robotLog;
    sf::SoundBuffer radioBuffer;
    sf::Sound voice;
    BroadcastPlayback radio;
};
// Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
} // namespace ooc
