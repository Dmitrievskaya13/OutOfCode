// НАЗНАЧЕНИЕ ФАЙЛА: Game.hpp
// Главный координатор игры. Хранит прогресс, маршрутизирует ввод, обновление и рисунок по номеру главы. Здесь же находится дерево блоков программы игрока: команда может содержать дочерние команды for и if.
// Как читать: сначала смотрите имя функции, затем её входные данные и условия.
// Слова state/world/runtime — состояние/оборудование/временные ресурсы. Рисунок и логика связаны, но это разные операции.

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "SafeText.hpp"
#include "Core.hpp"
#include "Navigation.hpp"
#include "Broadcast.hpp"
#include "Atmosphere.hpp"
#include "WaterRuntime.hpp"
#include "BioRuntime.hpp"
#include "NetworkRuntime.hpp"
#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <memory>

namespace ooc {
// Entity — общий предок видимых объектов мира. position — координаты объекта
// в сцене, name — текст, который видит игрок при наведении.
class Game;
class Entity {
  public:
    sf::Vector2f position;
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    std::string name;
    Entity(sf::Vector2f p, std::string n) : position(p), name(std::move(n)) {}
    virtual ~Entity() = default;
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    virtual void draw(Game &) const = 0;
};
// Interactable добавляет действие interact(). Так блокнот, щиток, терминал и
// предметы можно хранить в одном списке objects и обрабатывать одинаково.
class Interactable : public Entity {
  public:
    using Entity::Entity;
    virtual void interact(Game &) = 0;
};
// Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
// Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
class Device : public Interactable {
  public:
    int kind;
    Device(sf::Vector2f p, std::string n, int k) : Interactable(p, std::move(n)), kind(k) {}
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void draw(Game &) const override;
    void interact(Game &) override;
};
// Конкретные устройства сохраняют общий интерфейс Device и прежние коды действий.
class ElectricalPanel final : public Device {
public:
    ElectricalPanel(sf::Vector2f p, std::string n) : Device(p, std::move(n), 1) {}
    void interact(Game &) override;
};
class RadioReceiver final : public Device {
public:
    RadioReceiver(sf::Vector2f p, std::string n) : Device(p, std::move(n), 5) {}
    void interact(Game &) override;
};
class ProgramTerminal final : public Device {
public:
    ProgramTerminal(sf::Vector2f p, std::string n) : Device(p, std::move(n), 2) {}
    void interact(Game &) override;
};
class Collectible final : public Interactable {
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
  public:
    bool secret;
    Collectible(sf::Vector2f p, std::string n, bool s) : Interactable(p, std::move(n)), secret(s) {}
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void draw(Game &) const override;
    void interact(Game &) override;
};
// Readable — читаемый документ: третий конкретный наследник Interactable.
// Иерархия: Entity (уровень 1) -> Interactable (2) -> Device/Collectible/Readable (3).
class Readable final : public Interactable {
  public:
    // Координаты и название передаются общему предку; отдельной копии этих полей нет.
    Readable(sf::Vector2f p, std::string n) : Interactable(p, std::move(n)) {}
    void draw(Game &) const override;
    void interact(Game &) override;
};
// ProgramEditor хранит дерево блоков программы. roots — блоки верхнего уровня;
// вложенные for/if живут в Block::children. selected — путь к выбранному блоку,
// например {1, 0} означает «первый дочерний блок второго корневого блока».
class ProgramEditor {
  public:
    std::vector<Block> roots;
    std::vector<int> selected;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int scroll = 0;
    Block *node(const std::vector<int> &path);
    std::vector<Block> *siblings();
    void add(Op);
    // Изменяем содержимое коллекции: добавляем, удаляем или очищаем элементы. После удаления нельзя продолжать использовать прежние индексы или указатели без проверки.
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    void erase();
    void move(int);
    bool drop(Block block, std::vector<int> source, std::vector<int> parent, int index);
};
// Game — главный координатор. Он владеет окном SFML, состояниями всех глав,
// интерфейсом, сохранениями и переводит действия игрока в изменения State.
// Отрисовка, логика воды/биосферы/связи вынесены в отдельные .cpp/.hpp файлы,
// чтобы этот класс не превращался в одну неразборчивую программу.
class Game {
    // Один планшет принадлежит игре и переживает смену комнат. Номер выбранного
    // корпуса нужен лишь до закрытия карты. Прогресс берём из состояния глав.
    struct Atlas {
        int selected = 0;
        int online = 0;
        int tab = 0;
        bool available = false;
    } atlas;
    bool atlasReady() const;
    void toggleAtlas();
    void atlasOverlay();
    void atlasMap(float x, float y, float scale, float pulse, bool interactive);
    void atlasRecords();
    int chapter = 1;
    WaterRuntime water;
    BioRuntime bio;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    NetworkRuntime net;
    // FinalState хранит прогресс заключительной главы. Отдельная структура
    // не смешивает четыре восстановленных контура с состояниями прошлых глав.
    struct FinalState {
        std::array<bool, 4> connected{};
        std::array<float, 4> charge{};
        std::vector<std::string> thoughts;
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
        bool coreSeen = false, firstHint = false;
        float roomBlend = 0;
        float arrival = 0, lighting = 0;
        int slide = 0, nextSlide = -1;
        // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        bool spaceHeld = false;
        float slideFade = 0;
        int nextStation = 0;
        bool robotLinked = false, checked = false, running = false, city = false;
        // Обрабатываем стабильность контура. Это запас работоспособности, а не процент прохождения; ошибочное применение может уменьшить его, а ремонтный модуль восстанавливает запас в пределах максимума.
        // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
        int stability = 100;
        float sequence = 0;
    } finalState;
    std::array<sf::Texture, 5> openingImages;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    int openingStep = 0, openingNext = -1;
    float openingFade = 0;
    bool openingHeld = false;
    void startOpening();
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void advanceOpening();
    void drawOpening();

  public:
    int testOpening(const std::filesystem::path &);

    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
  private:
    struct ManualArticle {
        int group = 0;
        std::string title, body, image;
    };
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    std::vector<ManualArticle> manualArticles;
    int manualGroup = 0, manualIndex = 0;
    float manualScroll = 0, manualHeight = 0;
    bool manualZoom = false;
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    sf::Texture manualImage;
    std::string manualImageName;
    void loadManual();
    void handbook();
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void handbookEvent(const sf::Event &);

  public:
    int testHandbook(const std::filesystem::path &);

  private:
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    bool chapterPause = false, pauseCursor = false;
    bool chapterEscape(const sf::Event &);
    void pauseEvent();
    void pauseModal();
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    sf::Texture menuBackdrop;
    sf::Texture finalCore;
    std::array<sf::Texture, 4> finalRooms;
    std::array<sf::Texture, 6> finalSlides;
    void startFinalChapter();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void finalEvent();
    void finalUpdate(float);
    void finalScene();
    void finalOverlayScene();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void finalAdvanceSlide();
    void finalHud();
    void finalModal();
    void finalCard();
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void finalUse(int);
    int finalTarget() const;
    void finalButton(float, float, float, float, const std::string &, bool, std::function<void()>);
    // Главное меню существует отдельно от игрового panel: panel открывает
    // терминалы внутри главы, а menuPage переключает полноэкранные разделы до игры.
    bool mainMenu = true;
    int menuPage = 0, menuHelpSheet = 0;
    bool subtitlesEnabled = true;
    void menuEvent();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void menuUpdate(float);
    void menuScene();
    void menuHud();
    void menuModal();
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void openMenu();
    void startMenuChapter(int);
    void drawMenuButton(float, const std::string &, const std::string &, int);
    void startNetwork(bool resume = false);
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void saveNetwork();
    void networkEvent();
    void networkUpdate(float);
    void networkScene();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void networkHud();
    void networkModal();
    void networkCard();
    void networkUse(int);
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int networkTarget() const;
    Point3 networkPoint(int) const;
    std::string networkName(int) const;
    std::string networkObjective() const;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void networkEditor();
    void networkRows(std::vector<network::Instruction> &, std::vector<int>, int, float &);
    void networkRun(bool);
    void networkNote();
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int smokeNetwork(const std::filesystem::path &);
    void startBio(bool resume = false);
    void saveBio();
    void bioEvent();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void bioUpdate(float);
    void bioScene();
    void bioHud();
    void bioModal();
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void bioCard();
    void bioUse(int);
    int bioTarget() const;
    Point3 bioPoint(int) const;
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    std::string bioName(int) const;
    std::string bioObjective() const;
    void bioRoom(int);
    void bioNote(bool);
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void bioEditor();
    void bioRows(std::vector<Block> &, std::vector<int>, int, float &);
    void bioRun(bool);
    void bioFinale();
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void bioRobotStep();
    int smokeBio(const std::filesystem::path &);
    void startWater(bool resume = false);
    void waterAssets();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void saveWater();
    void waterEvent();
    void waterUpdate(float);
    void waterScene();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void waterHud();
    void waterModal();
    void waterCard();
    void waterClose();
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void renderWaterNote();
    std::string waterObjective() const;
    int waterFinalePhase() const;
    void waterStartArchive();
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int waterHintTarget() const;
    void waterUse(int);
    int waterTarget() const;
    Point3 waterPoint(int) const;
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    std::string waterName(int) const;
    void waterRoom(int);
    void waterFinale();
    void waterRobotEditor();
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void waterCamera(float, float, float);
    void waterArm();
    void waterPumpEditor();
    void waterPumpRows(std::vector<Block> &, std::vector<int>, int, float &);
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void waterRobotRun(bool);
    void waterPumpRun(bool);
    int smokeWater(const std::filesystem::path &);
    bool fullscreen = false;
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void toggleFullscreen();
    void configureWindow();
    static sf::View fittedView(sf::Vector2u);
    sf::RenderWindow window;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    sf::RenderTexture canvas;
    sf::Font font, headingFont, codeFont, handFont;
    std::array<sf::Texture, 3> backgrounds, architecturalWalls;
    std::array<sf::Texture, 2> openBackgrounds;
    // Учитываем физическое состояние крышки щитка. Снятая деталь открывает доступ к модулю; после установки крышки нужно закрепить все винты, иначе ремонт ещё не завершён.
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    std::vector<std::string> openingThoughts;
    float coverLift = 0;
    sf::Texture panelCover;
    sf::Texture notebookTexture, cabinetTexture, floorTexture, wallTexture, equipmentAtlas,
        // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
        televisionBezel, newsAnchor, repairKitTexture, menuCity, menuLogo;
    BroadcastPlayback broadcast;
    sf::RenderTexture newsPicture;
    sf::RenderTexture televisionScreen;
    // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    FirstPersonCamera camera;
    sf::SoundBuffer newsBuffer;
    sf::Sound news;
    bool cursorFree = false, mouseCaptured = false, tvMuted = false;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int selectedItem = 0;
    float thoughtTime = 0, saveToast = 0;
    float helpIdle = 0;
    int loadingAction = -1;
    float loadingClock = -1;
    void updateLoading(float dt);
    void drawLoading();
    bool speechActive() const;
    void updateTextFlow(float dt);
    void drawHeroThought();
    void drawItemGlow(Point3 p);
    void drawGuidance();
    std::function<void()> roomFadeAction;
    float roomFadeClock=-1;
    void beginRoomFade(std::function<void()>);
    void updateRoomFade(float);
    void drawRoomFade();
    void waterRoomNow(int);
    void bioRoomNow(int);
    void networkRobotRows(std::vector<Block> &,std::vector<int>,int,float &);
    void networkRobotEditor();
    void networkRobotRun(bool);
    void networkRobotStep();
    int bioHintTarget() const;
    void imageRegion(const sf::Texture &, sf::FloatRect, float, float, float, float, sf::Color = sf::Color::White);
    void imageState(const sf::Texture &, int, int, int, float, float, float, float, sf::Color = sf::Color::White);
    std::string thought;
    State savedState;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    bool sessionDirty = false;
    float notificationTime = 0;
    std::string notification;
    unsigned notificationSerial = 0;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    bool regulationViewed = false;
    bool hasSave = false, walking = false;
    float walkPhase = 0;
    float finaleTime = 0;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void finale();
    float doorReveal = 0, arrival = 0;
    std::string lastInteraction;
    sf::Clock timer;
    // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
    // Управляем звуком или его громкостью. Остановка при переходах предотвращает одновременное воспроизведение несовместимых сцен и голосовых сообщений.
    sf::SoundBuffer radioBuffer;
    sf::Sound radio;
    sf::Vector2f mouse;
    bool clicked = false;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    float elapsed = 0, intro = 0, stepTime = 0;
    std::vector<std::unique_ptr<Interactable>> objects;
    struct DropSlot {
        std::vector<int> parent;
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
        int index;
        float x, y;
    };
    std::vector<DropSlot> dropSlots;
    // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
    // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
    bool dragging = false, released = false;
    Block dragBlock;
    std::vector<int> dragSource;
    sf::Vector2f dragOrigin;
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void editorDrag();
    bool terminalHintActive() const;
    void roomArchitecture();
    void captureArchitecture(const std::filesystem::path &);
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    Atmosphere atmosphere;
    World observedWorld;
    unsigned thoughtFlags = 0;
    bool applying = false;
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    int transitionTarget = -1;
    float transitionTime = 0;
    bool transitionSwitched = false;
    std::array<float, 3> rotorAngle{}, rotorSpeed{};
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    float relayFlash = 0, roomExposure = .8f;
    const World &equipmentWorld() const;
    void startProgram(bool);
    void advanceProgram();
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void revealStep();
    void updateFeedback(float);
    void transitionOverlay();
    void thinkOnce(unsigned, const std::string &);
    // Отделяем проверочный режим от настоящего применения. Симуляция и тесты должны показывать результат без случайного изменения реального прогресса или пользовательского сохранения.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    ProgramEditor editor;
    Result simulation;
    std::size_t step = 0;
    bool simulating = false, radioOn = true, focused = true, testMode = false;
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    std::string panel, message = "Найдите записи техника. Город ждёт электричество.", tooltip;
    std::array<int, 4> digits{{-1, -1, -1, -1}};
    int digitSlot = 0;
    std::array<int, 3> contacts{{0, 0, 0}};
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    std::filesystem::path savePath;
    void event();
    void update(float);
    void scene();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void hud();
    void modal();
    void terminal();
    void cabinet();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void makeRoom();
    void chapterCard();
    void notebook();
    void repairPanel();
    // Выводим изображение на игровой холст. Сам рисунок не меняет прогресс: он лишь показывает текущее состояние оборудования, предметов или интерфейса.
    // Рисуем форму, рамку или подсветку. Эти элементы отделяют кнопки и подсказки от фона; взаимодействие задаётся проверкой мыши, а не самой формой.
    void frame(const std::string &, const std::string &);
    void imageAsset(const sf::Texture &, float, float, float, float, sf::Color = sf::Color::White);
    void rounded(float, float, float, float, float, sf::Color, sf::Color = sf::Color::Transparent);
    void gradient(float, float, float, float, sf::Color, sf::Color);
    // Выводим подпись или пояснение. Координаты задают место на холсте, размер — читаемость; wrapped переносит длинный текст, а centered выравнивает строку по центру.
    // Рисуем форму, рамку или подсветку. Эти элементы отделяют кнопки и подсказки от фона; взаимодействие задаётся проверкой мыши, а не самой формой.
    void hgradient(float, float, float, float, sf::Color, sf::Color);
    void glow(float, float, float, sf::Color);
    void wrapped(const std::string &, float, float, float, unsigned, sf::Color);
    void screw(float, float);
    // Выводим изображение на игровой холст. Сам рисунок не меняет прогресс: он лишь показывает текущее состояние оборудования, предметов или интерфейса.
    // Выводим подпись или пояснение. Координаты задают место на холсте, размер — читаемость; wrapped переносит длинный текст, а centered выравнивает строку по центру.
    void emblem(float, float, float, sf::Color);
    void centered(const std::string &, float, unsigned, sf::Color);
    void moduleArt(int, float, float, float, float);
    void repairKitArt(float, float, float, float);
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void cabinetContents();
    void programHelp();
    void drawNewsSubtitles();
    void inventoryPanel();
    // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
    void journalPanel();
    void controlsPanel();
    void fusePanel();
    void drawIcon(int, float, float, float, sf::Color);
    // Сообщаем игроку результат действия или мысль героя. Уведомление объясняет правило оборудования, а внутренняя реплика поддерживает сюжет и направляет внимание.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    bool iconButton(int, float, float, const std::string &, const std::string &);
    void think(const std::string &);
    void syncCursor();
    void renderBroadcast();
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    Point3 targetPoint(const Interactable &) const;
    Interactable *aimedObject() const;
    void useTarget();
    void watchNews();
    // Объявляем последовательность элементов. array имеет фиксированный размер, vector может менять длину; оба варианта объединяют однотипные данные под общим именем.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    void takeCabinetItem(bool);
    bool button(float, float, float, float, const std::string &, const std::string &help = "");
    void rows(std::vector<Block> &, std::vector<int>, int, float &);
    bool solved() const;
    // Сообщаем игроку результат действия или мысль героя. Уведомление объясняет правило оборудования, а внутренняя реплика поддерживает сюжет и направляет внимание.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    void autosave(bool force = false);
    void checkpoint();
    void resumeSaved();
    void notify(const std::string &);
    // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
    void newGame();

  public:
    State state;
    // startNetwork остался внутренним именем подсистемы связи, но в сюжете
    // эта история теперь четвёртая. beginChapter4 используется из main.cpp.
    explicit Game(bool testing = false);
    int run(const std::string &capture = "");
    int smoke(const std::filesystem::path &);
    void beginChapter1() {
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        newGame();
    }
    void beginChapter2() {
        mainMenu = false;
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        startWater();
    }
    void beginChapter3() {
        mainMenu = false;
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        startBio();
    }
    void beginChapter4() {
        mainMenu = false;
        // Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
        startNetwork();
    }
    void beginChapter5() { startFinalChapter(); }
    // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int testFinal(const std::filesystem::path &);
    int testNetwork(const std::filesystem::path &p) { return smokeNetwork(p); }
    // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    int testBio(const std::filesystem::path &p) { return smokeBio(p); }
    int testWater(const std::filesystem::path &p) {
        // Выводим подпись или пояснение. Координаты задают место на холсте, размер — читаемость; wrapped переносит длинный текст, а centered выравнивает строку по центру.
        // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
        return smokeWater(p);
    }
    void text(const std::string &, float, float, unsigned = 20,
              sf::Color = sf::Color(234, 225, 199));
    // Рисуем форму, рамку или подсветку. Эти элементы отделяют кнопки и подсказки от фона; взаимодействие задаётся проверкой мыши, а не самой формой.
    // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
    void box(float, float, float, float, sf::Color, float outline = 0,
             sf::Color edge = sf::Color(105, 130, 123));
    void circle(float, float, float, sf::Color);
    void line(sf::Vector2f, sf::Vector2f, sf::Color, float = 2);
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    // Возвращаем результат вызывающему коду или завершаем текущую функцию. Дальнейшие строки этой ветви после return уже не выполняются.
    void interact(int);
    void collect(bool);
    float time() const { return elapsed; }
};
// Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
} // namespace ooc
