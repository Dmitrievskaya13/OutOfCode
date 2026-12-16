
//Хранит прогресс, маршрутизирует ввод, обновление и рисунок по номеру главы. Здесь же находится дерево блоков программы игрока: команда может содержать дочерние команды for и if

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
#include <cstdlib>
#include <iostream>
#ifdef _WIN32
#include <windows.h>
#endif


namespace ooc { //пространство имен чтоб ничего не конфликтовало
    //видна только в game.cpp и принимает операцию типа ОП


static bool container(Op op) { return op <= Op::IfCool; } //идет ли операция раньше чем IfCool, т.е. является ли контейнером, а не обычным действием
//это для терминала, чтоб нельзя было вложить что-то в обычную функцию например


//указатель на блок, Функция node принадлежит классу ProgramEditor, принимает список чисел и адрес
Block *ProgramEditor::node(const std::vector<int> &p) {

    //list = текущий список блоков roots — список верхних, корневых блоков программы
    auto *list = &roots;
    Block *b = nullptr;

    //Для каждого числа i внутри пути p выполнить
    for (int i : p) {

        //есть ли такой номер блока
        if (i < 0 || i >= int(list->size()))
            return nullptr;

        b = &(*list)[i]; //блок i текущего списка сохранить в b
        list = &b->children; //переход на следующие блоки в коде
    }

    return b;
}


//возвращает список блоков
std::vector<Block> *ProgramEditor::siblings() {

    if (selected.empty()) //selected — путь к выделенному блоку, если он пустой, то берем список верхних блоков программы
        return &roots;

    //создаём копию пути и убираем последний номер
    auto p = selected;
    p.pop_back();

    auto *b = node(p); //найти родительский блок
    return b ? &b->children : &roots; //если нашли, то вернуть блоки в нём
}



void ProgramEditor::add(Op op) {
    //если верхних блоков меньше 25, то можно ещё добавить
    if (roots.size() > 24)
        return;
    //путь не пустой и что-то выбрано, но такой блок удалили - снять выделение
    if (!selected.empty() && !node(selected))
        selected.clear();
    //выбранный блок в переменной б
    auto *b = node(selected);
    //Если блок существует и в него можно положить другие блоки (фор или иф)
    if (b && container(b->op)) {
        if (selected.size() < 7 && b->children.size() < 12) 
            b->children.push_back({op}); //если не много места ещё занято, то добавить новый блок внутрь
    } else if (selected.empty()) //если не выбрано, то добавление просто в программу

        roots.push_back({op});
    else {
        auto *list = siblings();
        list->insert(list->begin() + selected.back() + 1, {op});

        ++selected.back(); // иначе добавить в программу блок и выделить его, как новый, чтоб вставлять после него 
    }
}



void ProgramEditor::erase() {
    
    if (selected.empty())//если путь пуст - ничего
        return;
    if (!node(selected)) { //если уже удалили блок - снять выделение
        selected.clear();
        return;
    }
    auto *list = siblings();//найти список где лежит блок
    list->erase(list->begin() + selected.back());//перейти по указателю и выбрать функцию erase (номер перед 1 элементом списка + выбранный блок номер)
    selected.clear();
}


void ProgramEditor::move(int delta) {
    if (selected.empty())
        
        return;
    if (!node(selected)) {
        selected.clear();
        return;
    }
     
    auto *list = siblings();
    int a = selected.back(), b = a + delta; //определить позиции блоков
    if (b >= 0 && b < int(list->size())) { //если возможно смещение, то свап - поменять местами
        std::swap((*list)[a], (*list)[b]);
        
        selected.back() = b; //выделен тот же блок
        //selected — это список чисел, в котором хранится путь к выбранному блоку. back - последний выделенный блок
    }
}

//сам блок, место до, место после и индекс в списке
bool ProgramEditor::drop(Block block, std::vector<int> source, std::vector<int> parent, int index) {
     
    //[&] - функция может использовать переменные из drop()
    //вернет указатель на список блоков
    auto listAt = [&](const std::vector<int> &path) -> std::vector<Block> * {
        if (path.empty())
            return &roots;
        auto *b = node(path);
         
        return b && container(b->op) ? &b->children : nullptr; //мне лень это описывать...........
    };

    //listAt(parent) возвращает список блоков, куда игрок пытается положить блок.
    auto *destination = listAt(parent);
    if (!destination || index < 0 || index > int(destination->size()) || parent.size() > 6) //можно ли это сделать
        return false;

    if (!source.empty()) { //если блок уже есть в программе

        auto *original = node(source); //Находим блок в его старом месте
        if (!original)//Если блока в старом месте уже нет — отменить перетаскивание
            return false;
        if (parent.size() >= source.size() &&
            std::equal(source.begin(), source.end(), parent.begin()))//нельзя перетащить блок внутрь него самого
            return false;
        
        block = *original; //block = тот блок, который сейчас тащим мышью

        auto siblingsPath = source; //берётся путь старого блока и убирается последний номер
        siblingsPath.pop_back();
        int old = source.back(); //old — старый номер блока среди соседей
        
        if (parent == siblingsPath && index > old)
            --index; //если мы перетаскиваем блок в этом же списке но ниже
        if (parent.size() > siblingsPath.size() &&
            std::equal(siblingsPath.begin(), siblingsPath.end(), parent.begin()) &&
            parent[siblingsPath.size()] > old)
            --parent[siblingsPath.size()];
        listAt(siblingsPath)->erase(listAt(siblingsPath)->begin() + old);

    } else if (roots.size() >= 24) //если source пустой и блоков ещё не слишком много
        return false;

    destination = listAt(parent); //список также делаем
    destination->insert(destination->begin() + index, std::move(block)); //вставка блока в новое место
    selected = parent; //выделяем блок после нового списка уже
    selected.push_back(index);
    return true;
}


//конструктор Game один раз выполняется когда мы создаем игру в Game

Game::Game(bool testing) //тестинг отвечает на вопрос тестовый ли это запуск
    : window(sf::VideoMode(1100, 688), "OUT OF CODE", sf::Style::Default), testMode(testing) { //двоеточие после конструктора начальная настройка переменных класса
    //ширина: 1100 пикселей
    //высота: 688 пикселей, потом заголовок и дефолтное окно виндовс где есть крестик закрытия есть сворачивание есть разворачивание можно менять размер окна. переданное значение testing внутри переменной testMode
    mainMenu = !testing; //обычная игра, меню не нужно
    fullscreen = false;
    configureWindow(); //отдельная функция, которая настраивает созданное окно
    if (!canvas.create(1280, 800, sf::ContextSettings(24, 8, 4))) //canvas — не окно игры. Это внутренний холст, на котором игра сначала рисует кадр
        //холст 1280, 800, холст 24 — глубина изображения для 3D; 8  — дополнительный буфер для графических эффектов; 4  — сглаживание краёв.
        throw std::runtime_error("Could not create render canvas"); //если не вышло сохдать
    canvas.setSmooth(true); //Включает сглаживание, когда изображение с холста растягивается или уменьшается

    if (!font.loadFromFile("assets/fonts/InterfaceSans.ttf") ||
        !codeFont.loadFromFile("assets/fonts/Interface.ttf") ||
        !headingFont.loadFromFile("assets/fonts/Heading.ttf"))
        throw std::runtime_error("Missing game fonts"); //если не нашли шрифты


    handFont.loadFromFile("C:/Windows/Fonts/segoepr.ttf"); //загрузка циклом трёх фонов
    const char *art[] = {"entrance.png", "distribution.png", "generator.png"};
    for (int i = 0; i < 3; ++i) {
        if (!backgrounds[i].loadFromFile(std::string("assets/art/environments/") + art[i]))
            throw std::runtime_error("Missing room artwork"); //если не нашли, то ошибка
        backgrounds[i].setSmooth(true); //сглаживание для каждой картинки комнаты
    }
    for (int i = 0; i < 2; ++i) { //картинки открытых дверей
        if (!openBackgrounds[i].loadFromFile(i == 0
                                                 ? "assets/art/environments/entrance-open.png"
                                                 : "assets/art/environments/distribution-open.png"))
            throw std::runtime_error("Missing door artwork");
        openBackgrounds[i].setSmooth(true);
    }
    if (!cabinetTexture.loadFromFile("assets/art/ui/cabinet.png") || //кабинет, шкаф, пол картинки
        !notebookTexture.loadFromFile("assets/art/ui/notebook.png") ||
        !floorTexture.loadFromFile("assets/art/materials/floor.png"))
        throw std::runtime_error("Missing equipment artwork");
    if (!equipmentAtlas.loadFromFile("assets/art/ui/fuse-states.png") ||//щиток и телевизор
        !televisionBezel.loadFromFile("assets/art/ui/television.png"))
        throw std::runtime_error("Missing electrical equipment artwork");
    equipmentAtlas.setSmooth(true);
    televisionBezel.setSmooth(true);
    if (!panelCover.loadFromFile("assets/art/ui/panel-cover.png"))
        throw std::runtime_error("Missing panel cover");
    panelCover.setSmooth(true);
    if (!newsAnchor.loadFromFile("assets/art/ui/news-anchor-color.png") || //ремонтный модуль и новости
        !repairKitTexture.loadFromFile("assets/art/ui/repair-kit.png") ||
        !broadcast.load("assets/audio/news_cues.txt")) //текстовый файл с репликами для новостей (субтитры)
        throw std::runtime_error("Missing news or repair kit assets");
    newsAnchor.setSmooth(true);
    repairKitTexture.setSmooth(true);

    if (!newsPicture.create(256, 160)) //маленький внутренний экран для телевизора. Фон, помехи
        throw std::runtime_error("Cannot create TV news render texture (256x160)");
    newsPicture.setSmooth(true);

    const char *wallArt[] = {"left-wall.png", "right-wall.png", "rear-wall.png"}; //три стены
    for (int i = 0; i < 3; ++i) {
        if (!architecturalWalls[i].loadFromFile(std::string("assets/art/environments/") +
                                                wallArt[i]))
            throw std::runtime_error("Missing architectural wall art");
        architecturalWalls[i].setSmooth(true);
    }

    if (!wallTexture.loadFromFile("assets/art/materials/wall.png") || //стена, логотип и фон меню
        !menuCity.loadFromFile("assets/art/menu/city-night.png") ||
        !menuLogo.loadFromFile("assets/art/menu/logo-lockup.png"))
        throw std::runtime_error("Missing wall or menu artwork");
    wallTexture.setSmooth(true);
    wallTexture.setRepeated(true); //повторить текстуру, если поверхность больше
    if (!menuBackdrop.loadFromFile("assets/art/menu/city-dome-menu.png"))
        throw std::runtime_error("Missing dome menu background");
    menuBackdrop.setSmooth(true);
    menuCity.setSmooth(true);
    menuLogo.setSmooth(true);
    cabinetTexture.setSmooth(true);
    notebookTexture.setSmooth(true);
    floorTexture.setSmooth(true);
    floorTexture.setRepeated(true); //повторить текстуру, если поверхность больше

    if (!televisionScreen.create(640, 400)) //окно для телевизора
        throw std::runtime_error("Cannot create television render texture (640x400)");


#ifdef _WIN32
    wchar_t *local = nullptr; //путь к системной папке AppData
    std::size_t len = 0; //длина пути
    _wdupenv_s(&local, &len, L"LOCALAPPDATA"); //Windows-функция где на компе папка LOCALAPPDATA
    savePath = local ? std::filesystem::path(local) / L"OutOfCode" : std::filesystem::path("saves"); //путь в local, сохранения будут лежать здесь, иначе в saves
    free(local); //временную память под путь освободили
#else
    savePath = "saves";
#endif


    if (!testMode) {
        std::error_code ec; //специальный тип для хранения информации об ошибке операционной системы
        std::filesystem::create_directories(savePath, ec); //создать папку по пути savePath, а если возникнет проблема — записать её в ec
        savePath /= "chapter1-fp.sav"; //путь к главе 1
        hasSave = SaveStore::load(savedState, savePath);
        /*Здесь игра пытается загрузить сохранение первой главы.
- SaveStore — класс, который умеет работать с сохранениями.
- load(...) — его функция «загрузить».
- savedState — место, куда будет записано найденное сохранённое состояние игры.
- savePath — где искать файл.
- hasSave — переменная типа bool: true, если файл есть и успешно прочитан; false, если сохранения нет или оно повреждено.
Поэтому позже меню понимает: показывать ли кнопку «Продолжить».*/
    }


    if (radioBuffer.loadFromFile("assets/audio/radio.wav")) { //если удалось найти файл звука для радио
        radio.setBuffer(radioBuffer); //радио - объект, проигрывающий звук из файла 
        radio.setLoop(true); //true означает повторять звук по кругу
        radio.setVolume(testMode ? 0.f : 7.f); //громкость 0 или 7
        radio.setRelativeToListener(true); //радио звучит одинаково громко
        radio.setAttenuation(0); //с расстоянием не меняется
    }
    if (newsBuffer.loadFromFile("assets/audio/emergency-broadcast.wav")) {
        news.setBuffer(newsBuffer);
        news.setLoop(true);
        news.setPosition(-3.6f, 3.05f, .4f); //в 3д позиция телевизора
        news.setMinDistance(3);
        news.setAttenuation(.65f); //а тут уже есть затухание
    }

    water.savePath = savePath.parent_path() / "chapter2-water.sav"; //берем только папку, а имя файла для 2 главы
    if (!testMode) {
        std::ifstream f(water.savePath); //открывается файл сохранения второй главы и называется переменной f, почему f, потому что впадлу было другое придумывать
        water::WaterState candidate;
        water.resumeAvailable = candidate.read(f); //candidate.read(f) пытается прочитать файл f

        std::ifstream c(savePath.parent_path() / "campaign.txt"); //открыть файл с номером последней доступной главы
        int ch = 1; //не удалось открыть или прочитать, по умолчанию считается, что доступна первая глава
        c >> ch; //число из файла c положить в ch
        if (ch == 2 && water.resumeAvailable)
            hasSave = true; //есть сохранение для кнопки «Продолжить»
    }
    if (!testMode) { //тоже самое для остальных глав
        std::ifstream c(savePath.parent_path() / "campaign.txt");
        int ch = 1;
        c >> ch;
        if (ch == 3) {
            bio::Station candidate;
            std::ifstream saved(savePath.parent_path() / "chapter3-bio.sav");
            hasSave = candidate.read(saved);
        }
        if (ch == 4 || ch == 5) {
            network::Station candidate;
            std::ifstream saved(savePath.parent_path() / "chapter4-network.sav");
            hasSave = candidate.read(saved);
        }
    }
    atmosphere.initialize(testMode); //атмосферные эффекты игры
    makeRoom(); //Создаёт начальную игровую комнату первой главы
    think("Ни света, ни связи с диспетчерской… На столе техника могли остаться записи."); //мысли героя на экран
}


sf::View Game::fittedView(sf::Vector2u pixels) { //Это функция класса Game, которая создаёт sf::View. sf::View — «камера» SFML : она определяет, какую область игры мы видим на экране
    (void)pixels;
    sf::View view(sf::FloatRect(0, 0, 1280, 800)); //Создаётся камера view, которая показывает прямоугольную игровую область
    view.setViewport({0.f, 0.f, 1.f, 1.f}); //1.f, 1.f — занять 100% ширины и 100% высоты окна
    return view; //Функция отдаёт созданную камеру туда, где её вызвали window.setView(fittedView(window.getSize()));
}
void Game::configureWindow() { //Это функция, которая приводит окно в нужное состояние после создания или после переключения полноэкранного режима
    if (fullscreen)
        window.setPosition({0, 0}); //Если включён полный экран, окно ставится в координаты (0, 0) — в левый верхний угол главного экрана
    window.setFramerateLimit(60); //Ограничивает игру до 60 кадров в секунду
    window.setKeyRepeatEnabled(false); //Запрещает автоповтор клавиш
    window.setView(fittedView(window.getSize())); //Игра берёт текущий размер окна передаёт его в fittedView(...), получает камеру размером игрового мира 1280 × 800 и назначает её окну
    mouseCaptured = false; //сбрасывается состояние мыши
    focused = true;
    window.setMouseCursorVisible(true);
}
void Game::toggleFullscreen() { //Эта функция вызывается при нажатии кнопки полноэкранного режима
    fullscreen = !fullscreen;
    auto desktop = sf::VideoMode::getDesktopMode(); //Игра узнаёт разрешение рабочего стола пользователя
    sf::VideoMode mode =
        fullscreen ? desktop
                   : sf::VideoMode(std::min(1280u, desktop.width), std::min(800u, desktop.height)); //Если fullscreen == true, используется весь рабочий стол
    window.setMouseCursorGrabbed(false);
    window.create(
        mode,
        mainMenu       ? "OUT OF CODE"
        : chapter == 1 ? "OUT OF CODE | Глава 01"
        : chapter == 2 ? "OUT OF CODE | Глава 02"
        : chapter == 3 ? "OUT OF CODE | Глава 03"
        : chapter == 4 ? "OUT OF CODE | Глава 04"
                       : "OUT OF CODE | Глава 05 — Центральный контур",
        fullscreen ? sf::Style::None : sf::Style::Default); //с рамкой или без
    configureWindow();
    timer.restart();
}
void Game::notify(const std::string &s) { //показывает короткое уведомление s — текст, который передали в функцию;
   // message = s — сохраняет его в общей переменной сообщения;
    //notification = s — сохраняет именно как уведомление;
   // notificationTime = 6 — показывать его 6 секунд;
   // ++notificationSerial — увеличить номер уведомления на 1.
    message = s;
    notification = s;
    notificationTime = 6;
    ++notificationSerial;
}
void Game::autosave(bool force) { //force означает «сохранять принудительно»
    if (chapter == 4) {
        saveNetwork();
        return;
    }
    if (chapter == 3) {
        saveBio();
        return;
    }
    if (chapter == 2) {
        saveWater();
        return;
    }
    //ниже для первой главы
    if (testMode || (!force && !sessionDirty)) //если ничего не поменялось, то не сохранять
        return;
    if (SaveStore::save(state, savePath)) {
        //state — текущее состояние первой главы : комната, инвентарь, открытые двери, решённые задачи и так далее;
        //savePath — путь к chapter1 - fp.sav;
        //SaveStore::save(...) возвращает true, если запись прошла успешно
        savedState = state;
        hasSave = true;
    } else
        notify("Не удалось записать сохранение. Проверьте права папки AppData.");
}
void Game::checkpoint() { //Когда игрок делает что-то важное — например, ставит модуль или открывает проход — игра вызывает эту функцию
    sessionDirty = true; //изменения сделаны
    autosave(); //сохранить
}

void Game::resumeSaved() { //кнопка «Продолжить» в меню
    if (chapter == 4) {
        startNetwork(true);
        return;
    }
    if (!testMode) {
        std::ifstream c(savePath.parent_path() / "campaign.txt");
        int ch = 1;
        c >> ch;
        if (ch == 4 || ch == 5) {
            startNetwork(true);
            return;
        }
    }
    if (chapter == 3) {
        startBio(true);
        return;
    }
    if (!testMode) {
        std::ifstream c(savePath.parent_path() / "campaign.txt");
        int ch = 1;
        c >> ch;
        if (ch == 3) {
            startBio(true);
            return;
        }
    }
    if (chapter == 2) {
        startWater(true);
        return;
    }
    if (water.resumeAvailable) {
        std::ifstream c(savePath.parent_path() / "campaign.txt");
        int ch = 1;
        c >> ch;
        if (ch == 2) {
            startWater(true);
            return;
        }
    }
    if (!hasSave)
        return;
    regulationViewed = false;
    thoughtFlags &= ~16u;
    //16u — один конкретный признак.
    //~16u — «всё, кроме этого признака».
    //&= оставляет все старые признаки, но выключает именно этот.
    
    // Сбрасываются временные процессы и звуки
    applying = false;
    transitionTarget = -1;
    transitionTime = 0;
    rotorSpeed = {};
    news.stop();
    broadcast.stop();
    state = savedState;
    //В savedState ранее была прочитанная копия сохранения. Теперь она становится настоящим текущим состоянием игры
    finaleTime = 0;
    sessionDirty = true;
    contacts = {0, 0, 0};
    digits = {-1, -1, -1, -1};
    panel.clear();
    cursorFree = false;
    intro = 4;
    arrival = 0;
    doorReveal = 0;
    makeRoom(); //Заново создаёт объекты комнаты, но уже на основе загруженного state
    notify("Сохранение загружено. Можно продолжать главу.");
}

bool Game::solved() const { //room == 0 — первая комната; она решена, если открыта дверь opened 
    //вторая комната; она решена, если включено охлаждение cooling
    //иначе это третья комната; она решена, если игра отмечена как пройденная: won
    return state.room == 0 ? state.world.opened : state.room == 1 ? state.world.cooling : state.won;
}
void Game::newGame() { //функция запускается, когда игрок нажимает «Новая игра»
    mainMenu = false;
    chapter = 1;
    water.running = false;//На случай, если игрок до этого был во второй главе всё выключить нафиг
    water.pumpRunning = false;
    water.voice.stop();
    if (!testMode) {
        std::ofstream f(savePath.parent_path() / "campaign.txt"); //Если это не автоматический тест, игра перезаписывает campaign.txt
        f << 1;
    }
    //сбрасываются временные состояния
    regulationViewed = false;
    thoughtFlags = 0;
    applying = false;
    transitionTarget = -1;
    transitionTime = 0;
    rotorSpeed = {};
    finaleTime = 0;
    news.stop();
    broadcast.stop();
    coverLift = 0;
    think("Аварийное отключение всех систем... Поэтому и двери заблокировались.");
    openingThoughts = {
        "Значит, каждый контур придётся восстанавливать отдельно: электричество, воду, воздух и связь.",
        "Темно... В аварийном свете почти ничего не разобрать. Начну с электричества — без питания остальные системы не запустить.",
        "На столе остались записи техника. Посмотрю: возможно, здесь описан порядок восстановления питания."};
    hasSave = true;
    arrival = 0;
    doorReveal = 0;
    state = {};
    editor = {};
    contacts = {0, 0, 0};
    digits = {-1, -1, -1, -1};
    cursorFree = false;
    panel.clear();
    intro = 0; //intro = 0 — первая фраза из openingThoughts ещё не показана
    camera = {};
    notify("Записи техника могут подсказать, с чего начать."); //notify(...) — краткая игровая подсказка
    makeRoom();
    checkpoint();
}
void Game::makeRoom() { //когда начинается новая игра, загружается сохранение или игрок переходит в следующую комнату
    applying = false; //Никакая программа терминала сейчас не выполняется
    observedWorld = state.world; //Создаётся копия состояния оборудования
    rotorAngle = {};
    relayFlash = 0;
    doorReveal = 0;
    arrival = 0;
    objects.clear();
    editor = {};
    simulation = {};
    simulating = false;
    camera = {};
    if (state.room == 0) { //state.room == 0 означает первая комната главы
        objects.push_back( //В список добавляется интерактивный объект — блокнот техника
            std::make_unique<Collectible>(sf::Vector2f(230, 520), "Блокнот техника", false)); //Создаёт объект так, чтобы игра сама за ним следила и позже безопасно его удалила
        objects.push_back(
            std::make_unique<Device>(sf::Vector2f(225, 290), "Посмотреть новости", 7)); //7 - внутренний тип для девайс
        objects.push_back(std::make_unique<Device>(sf::Vector2f(440, 540), "Шкаф резерва", 0));
        objects.push_back(std::make_unique<ElectricalPanel>(sf::Vector2f(690, 520), "Электрощиток"));
    } else if (state.room == 1) {
        objects.push_back(std::make_unique<Device>(sf::Vector2f(650, 550), "Распределитель 2", 4));
        objects.push_back(std::make_unique<RadioReceiver>(sf::Vector2f(110, 565), "Радиоприёмник"));
    } else
        objects.push_back(std::make_unique<Readable>(sf::Vector2f(250, 550), "Регламент пуска"));
    //предметы, которые есть во всех трёх комнатах
    objects.push_back(std::make_unique<ProgramTerminal>(
        sf::Vector2f(
            state.room == 0 ? 870.f //координата терминала зависит от номера комнаты
            : state.room == 1
                ? 940.f
                : 1035.f,
            565),
        "Программный терминал"));
    objects.push_back(std::make_unique<Device>(
        sf::Vector2f(1170, 565), state.room == 2 ? "Панорама города" : "Следующая комната", 3));

    if (state.room == 1 && !state.hidden) //Если это вторая комната и тайник ещё не найден
        objects.push_back(
            std::make_unique<Collectible>(sf::Vector2f(620, 652), "Тайник под трубой", true)); //Создаётся секретный предмет (true)
    if (state.room == 1 && radioOn && radio.getBuffer())
        /*Радио играет, только если одновременно:
1. игрок во второй комнате;
2. radioOn == true, то есть радио включено;
3. radio.getBuffer() не пустой — звуковой файл действительно был загружен.*/

        radio.play();
    else
        radio.stop();
    if (state.room != 0) {
        news.stop();
        broadcast.stop();
    }
    if (state.room == 1)
        think("Треск… Похоже, здесь ещё осталось напряжение.");
    if (state.room == 2)
        think(
            "Нужно запустить турбины. Здесь оставили схему — стоит свериться с порядком запуска.");
}
void Device::interact(Game &g) { g.interact(kind); } //Когда игрок нажал на обычное оборудование, оно передаёт игре свой номер типа
void ElectricalPanel::interact(Game &g) { g.interact(1); }
void RadioReceiver::interact(Game &g) { g.interact(5); }
void ProgramTerminal::interact(Game &g) { g.interact(2); }

void Collectible::interact(Game &g) { g.collect(secret); } //Подбираемый предмет передаёт игре свой признак secret
void Readable::draw(Game &) const {}
void Readable::interact(Game &g) { g.interact(6); }

void Game::collect(bool secret) {
    if (secret) {
        state.repair(); //repair() — вероятно, она повышает стабильность на 20%
        notify("Ремонтный модуль использован: +20% стабильности");
        checkpoint();
    } else {
        state.notebook = true;
        panel = "note"; //панель блокнота
        checkpoint();
    }
}
void Game::interact(int kind) {


    /*0 — шкаф
1 — щиток
2 — терминал
3 — дверь / переход
4 — распределитель
5 — радио
6 — регламент
7 — телевизор
8 — извлечь неисправный модуль
9 — поставить новый модуль*/


    if (transitionTarget >= 0 || applying) //transitionTarget >= 0 — уже идёт переход в другую комнату;
        //applying — оборудование прямо сейчас выполняет программу.
        return;

    switch (kind) {
    case 0:
        if (state.cabinet) //Если state.cabinet == true, шкаф уже открыт. Тогда открывается панель шкафа
            panel = "reserve";
        else {
            panel = "lock"; //панель кодового замка
            digits = {-1, -1, -1, -1};
            digitSlot = 0;
        }
        break;
    case 1:
        panel = "fuse";
        if (!state.faultyModule) //!state.faultyModule означает: неисправный модуль ещё не извлечён
            think(
                "Из щитка летят искры. Сначала придётся снять крышку: она держится на четырёх болтах.");
        break;
    case 2:
        if (state.room == 0 && !state.panelClosed()) { //щиток ещё не собран и не закрыт
            notify("Терминал обесточен. Замените модуль и закройте щиток.");
            break;
        }
        panel = "terminal";
        break;
    case 3:
        if (!solved()) { //solved() — решена ли текущая комната
            notify("Переход заблокирован. Завершите программу этой комнаты.");
            break;
        }
        if (state.room == 0 && !state.tabletTaken) {
            think("На полке в шкафу остался планшет техника. Прихвачу его с собой.");
            break;
        }
        if (state.room < 2) {
            if (doorReveal < .98f) { //Проверяется, почти ли до конца проигралась анимация открытия двери
                notify("Фиксаторы сняты. Дождитесь открытия створок.");
                break;
            }
            transitionTarget = state.room + 1; //Сбрасывается время анимации перехода и отметка о том, что комнату ещё не переключили
            transitionTime = 0;
            transitionSwitched = false;
            atmosphere.effect(6, 24.f); //спецэффекты перехода)))))))))0
        } else
            panel = "win"; //Если это уже третья комната, следующей комнаты нет. Вместо перехода открывается финальная панель "win"
        break;
    case 4:
        if (state.world.repaired)
            notify("Контакты распределителя уже восстановлены.");
        else
            panel = "repair";
        break;
    case 5:
        radioOn = !radioOn;
        if (radioOn)
            radio.play();
        else
            radio.stop();
        notify(
            radioOn
                ? "Радио: «Говорит дежурная линия. Выключите необязательные электроприборы. »"
                : "Радио выключено.");
        break;
    case 6:
        panel = "manual";
        regulationViewed = true;
        thinkOnce(16, "Охлаждение, масло, затем пуск. Порядок ясен — можно задавать программу.");
        break;
    case 7:
        watchNews();
        break;
    case 8:
        if (state.removeFaulty()) {
            notify("Неисправный модуль извлечён и убран в инвентарь.");
            think("Контакты целы. Нужен исправный запасной модуль из шкафа.");
            checkpoint();
        }
        break;
    case 9:
        if (state.install()) {
            notify("Исправный модуль установлен. Осталось вернуть крышку и закрепить винты.");
            think("Питание есть. Закрою щиток — и терминал должен ожить.");
            checkpoint();
        } else
            notify(
                state.world.module ? "Новый модуль уже установлен."
                : !state.panelCoverRemoved ? "Сначала снимите крышку щитка."
                : !state.faultyModule      ? "Сначала извлеките неисправный модуль."
                                           : "Найдите запасной модуль в шкафу.");
        break;
    }
}


void Game::watchNews() {
    state.tvHeard = true; //ставится отметка: герой уже посмотрел новости
    broadcast.restart(); //broadcast — объект субтитров, можно пересмотреть
    news.stop(); //звук новостей. чтоб не начинался с середины
    news.play(); //закрыть открытый интерфейс, если он был
    panel.clear();
    cursorFree = false;//убрать обычный курсор и вернуть управление обзором от первого лица
    think("Чрезвычайная ситуация… Если запущу генераторы, у города появится электричество.");
    checkpoint();
}
void Game::takeCabinetItem(bool repair) { //взятие предмета из шкафа false — запасной модуль true — ремонтный
    bool taken = repair ? state.takeRepairKit() : state.takeModule();
    if (taken) { //предмет действительно был взят
        notify(repair ? "Ремонтный модуль взят: +20% стабильности при использовании из инвентаря."
                      : "Запасной модуль взят.");
        checkpoint();
    } else
        notify("Этот предмет уже забран.");
}
void Game::think(const std::string &s) { //мысли героя
    helpIdle = 0; //сбрасывает таймер бездействия. показать игроку дополнительную подсказку, если он долго ничего не делает
    thought = s;
    thoughtTime = 7; //показывать мысль 7 секунд
}


void Game::syncCursor() {
    bool capture =
        !chapterPause && !testMode && focused && panel.empty() && !cursorFree && intro > 3.4f && //игра не должна стоять на паузе, не тест, окно игры активно, не открыта панель терминала, не показывается вступление
        (chapter == 5   ? (!finalState.running && !finalState.city) //не финальные сцены и не кат сцены
         : chapter == 4 ? (net.state.stability > 0 && !net.state.city)
         : chapter == 3 ? (bio.state.stability > 0 && !bio.state.city)
         : chapter == 2 ? (water.state.stability > 0 && !water.state.lift)
                        : (state.stability > 0 && !state.won)) &&
        transitionTarget < 0; //не идет переход в другую комнату (-1)
    if (capture != mouseCaptured) { //если не совпадает с нужным то, какой сейчас режим мыши
        mouseCaptured = capture;
        window.setMouseCursorGrabbed(capture); //SFML захватывает либо отпускает мышь
        window.setMouseCursorVisible(!capture); //Если мышь захвачена для обзора, её нужно скрыть
        if (capture)
            sf::Mouse::setPosition(window.mapCoordsToPixel({640, 400}), window); //Когда включается обзор, мышь ставится в центр игрового пространства
    }
}
void Game::event() {
    if (chapterPause) {
        pauseEvent(); //если пауза - функция паузы
        return;
    }
    if (mainMenu) {
        menuEvent(); //функция меню
        return;
    }
    if (chapter == 5) {
        finalEvent();
        return;
    }
    if (chapter == 4) {
        networkEvent();
        return;
    }
    if (chapter == 3) {
        bioEvent();
        return;
    }
    if (chapter == 2) {
        waterEvent();
        return;
    }
    bool wasCaptured = mouseCaptured; //была ли мышь захвачена
    sf::Event e; //переменная e, куда SFML будет по очереди записывать события
    clicked = false; //В начале кадра игра считает, что игрок не нажимал и не отпускал кнопку мыши
    released = false;
    while (window.pollEvent(e)) { //Пока у окна есть необработанные события
        if (chapterEscape(e)) //chapterEscape(e) — отдельная проверка общих клавиш, например паузы или выхода в меню
            continue;
        if (e.type == sf::Event::Closed) { //Если игрок нажал крестик окна
            autosave(); //сохраниться и выйти
            window.close();
            return;
        }
        if (e.type == sf::Event::Resized) //Если игрок изменил размер окна, игра пересчитывает камеру
            window.setView(fittedView({e.size.width, e.size.height}));
        if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left) //Если игрок отпустил левую кнопку мыши, игра ставит отметку
            released = true; //Это используется для перетаскивания блоков: когда кнопку отпустили, надо «положить» блок в новое место
        if (e.type == sf::Event::LostFocus) { //Если окно потеряло фокус. Например, игрок нажал Alt + Tab
            dragging = false; //отпустить блок
            focused = false; //окно больше не активно
            mouseCaptured = false;
           window.setMouseCursorGrabbed(false); //Курсор отпускается и становится видимым
            window.setMouseCursorVisible(true);
        }
        if (e.type == sf::Event::GainedFocus) //Если игрок вернулся в окно игры, оно снова активно
            focused = true;
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) { //Если игрок нажал левую кнопку мыши
            if (mouseCaptured)
                useTarget(); //Если мышь захвачена для обзора взаимодецйствовать с предметом
             else
                clicked = true;
        }
        if (e.type == sf::Event::MouseWheelScrolled && panel == "terminal") //Если прокрутили колёсико мыши и сейчас открыт терминал
            editor.scroll = std::clamp(editor.scroll - int(e.mouseWheelScroll.delta) * 35, 0, 1000);
        /*Меняется вертикальная прокрутка программы.
- delta — насколько игрок повернул колесо;
- * 35 — скорость прокрутки;
- std::clamp(..., 0, 1000) не даёт значению уйти ниже 0 или выше 1000*/

        if (e.type != sf::Event::KeyPressed)//Если событие было не клавишей — например движением мыши, — цикл переходит к следующему событию
            continue;
        if (e.key.code == sf::Keyboard::F11 || (e.key.code == sf::Keyboard::Enter && e.key.alt)) {
            toggleFullscreen(); //Игра переключает полноэкранный режим если ф11 нажали
            wasCaptured = false;
            continue;
        }
        if (transitionTarget >= 0) //Если сейчас идёт переход между комнатами, игра игнорирует все остальные нажатия клавиш
            continue;
        if (applying) { //applying означает: программа терминала сейчас реально применяется к оборудованию
            if (e.key.code == sf::Keyboard::Tab)
                panel = panel == "terminal" ? "" : "terminal"; //работать можно только с терминалом
            if (e.key.code == sf::Keyboard::Escape)
                notify("Выполняется пуск оборудования. Дождитесь завершения.");
            continue;
        }
        if (state.won) { //если уже конец 1 главы
            if (e.key.code == sf::Keyboard::Space)
                finaleTime = std::max(finaleTime, 10.f); //Пробел продлевает или включает финальную сцену как минимум до 10 секунд
            continue;
        }
        if (e.key.code == sf::Keyboard::Space && intro < 3.4f) //Если игрок нажимает пробел, пока вступление ещё идёт, игра сразу пропускает его до состояния, когда можно управлять героем
            intro = 3.4f;
        if (e.key.code == sf::Keyboard::Escape) {
            dragging = false; //Сначала игра отменяет перетаскивание блока, если игрок его двигал
            if (!panel.empty()) {
                if (panel == "programHelp") //Если открыта специальная справка терминала, Esc возвращает не в игру, а к терминалу
                    panel = "terminal";
                else
                    panel.clear(); //закрывает панель и возвращает игрока в комнату
                simulating = false;
                cursorFree = false;
            } else if (broadcast.active) { //Если панели нет, но сейчас идут телевизионные новости, то остановить их и вернуться к обзору
                broadcast.stop();
                cursorFree = false;
            } else
                cursorFree = !cursorFree; //Если нет ни панели, ни новостей, Esc просто переключает свободный курсор
        }
        if (e.key.code == sf::Keyboard::Tab && panel.empty()) //Tab делает то же самое, но только если панель не открыта
            cursorFree = !cursorFree;
        if (e.key.code == sf::Keyboard::I) { //I открывает или закрывает инвентарь
            simulating = false;
            panel = panel == "inventory" ? "" : "inventory";
            selectedItem = 0;
        }
        if (e.key.code == sf::Keyboard::J) { //журнал
            simulating = false;
            panel = panel == "journal" ? "" : "journal";
        }
        if (e.key.code == sf::Keyboard::T)
            toggleAtlas();
        if (e.key.code == sf::Keyboard::M && state.room == 0) //убрать звук тв
            tvMuted = !tvMuted;
        if (e.key.code == sf::Keyboard::R && panel == "reserve") //взять модуль в шкафу в 1 главе
            takeCabinetItem(true);
        if (e.key.code == sf::Keyboard::F9) //перейти к продолжению
            resumeSaved();
        if (e.key.code == sf::Keyboard::F5) { //сохранение
            autosave(true);
            saveToast = 3;
        }
        if (e.key.code == sf::Keyboard::E && intro > 3.4f) { //после окончания кат сцены работает. взять что-то или взаимодействовать
            if (panel == "reserve") {
                if (!state.carrying && !state.world.module)
                    takeCabinetItem(false);
                else if (!state.cabinetRepairTaken)
                    takeCabinetItem(true);
            } else if (panel == "fuse") {
                if (!state.faultyModule)
                    interact(8);
                else if (!state.world.module)
                    interact(9);
            } else if (panel.empty())
                useTarget();
        }
    }
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window)); //Игра узнаёт, где находится мышь в пикселях окна
    syncCursor(); //Вызывается функция, которую мы разобрали: она освобождает или захватывает курсор
    if (mouseCaptured) { //Если мышь захвачена для обзора от первого лица, начинается поворот камеры
        const auto anchor = window.mapCoordsToPixel({640, 400});
        const auto cursor = sf::Mouse::getPosition(window);
        if (wasCaptured) { //Если мышь была захвачена ещё до обработки событий
            const auto delta = cursor - anchor; //насколько мышь ушла от центра
            camera.look(float(delta.x), float(delta.y)); //повернуть камеру туда
        }
        sf::Mouse::setPosition(anchor, window); //вернуть в центр мышь
    }
}
void Game::update(float dt) { //dt - сколько прошло секунд с прошлого кадра
    if (chapterPause) //нет обновлений если пауза
        return;
    if (mainMenu) {
        menuUpdate(dt);
        return;
    }
    if (chapter == 5) {
        finalUpdate(dt);
        return;
    }
    if (chapter == 4) {
        networkUpdate(dt);
        return;
    }
    if (chapter == 3) {
        bioUpdate(dt);
       return;
    }
    if (chapter == 2) {
        waterUpdate(dt);
        return;
    }
    /*Три таймера увеличиваются на прошедшее время:
- elapsed — общее время работы первой главы;
- intro — время вступления;
- arrival — время анимации появления/входа в комнату.*/
    elapsed += dt;
    intro += dt;
    arrival += dt;
    if (panel.empty() && intro > 3.4f) { //Пока игрок не открыл интерфейс и вступление закончено, обновляется текст внизу экрана
        updateTextFlow(dt);
        if (thoughtTime <= 0 && !speechActive())
        notificationTime = std::max(0.f, notificationTime - dt); //уведомление не пересекается с мыслью героя
    }
    saveToast = std::max(0.f, saveToast - dt); //Уменьшается время показа иконки/надписи сохранения
    walking = false; //В начале каждого кадра игра считает, что герой не идёт. Позже, если он действительно сдвинулся, значение поменяется на true
    if (transitionTarget >= 0) { //переход в другуб комнату - времчя увеличивается
        transitionTime += dt;
        if (transitionTime >= .8f && !transitionSwitched) { //Через 0.8 секунды, если комнату ещё не поменяли
            /*Устанавливается номер новой комнаты.
Создаются её предметы через makeRoom().
Ставится отметка, что переключение уже произошло.
Создаётся сохранение.*/
            state.room = transitionTarget;
            makeRoom();
            transitionSwitched = true;
            checkpoint();
        }
        if (transitionTime >= 1.6f) { //переход закончили
            transitionTarget = -1;
            transitionTime = 0;
        }
    }
    if (state.stability == 0) //Если стабильность стала равна нулю — открывается экран проигрыша
        panel = "lose";
    else if (state.won) {
        panel = "win"; //если первая глава пройдена, то идем дальше
        if (focused)
             finaleTime += dt;
        radio.stop();
        news.stop();
        broadcast.stop();
        dragging = false; //Нельзя продолжать перетаскивать блоки или запускать симуляцию терминала после победы
        simulating = false;
    }
    coverLift +=
        std::clamp((state.panelCoverRemoved ? 1.f : 0.f) - coverLift, -dt * 2.5f, dt * 2.5f); //std::clamp ограничивает скорость движения крышки щитка
    if (focused && panel.empty() && intro > 3.4f && thoughtTime <= 0 && !openingThoughts.empty()) {
        /*окно активно;
никакая панель не открыта;
вступление уже можно пропустить;
текущая мысль закончилась;
в списке ещё есть вступительные мысли; 
Берётся первая мысль из списка и показываетс*/
        think(openingThoughts.front());
        openingThoughts.erase(openingThoughts.begin());
    }
    if (solved() && state.room < 2) //Если задача комнаты решена и это ещё не третья комната постепенно открывается дверь
        doorReveal = std::min(1.f, doorReveal + dt * .45f);
    if (focused && panel.empty() && !cursorFree && intro > 3.4f && !testMode &&
        transitionTarget < 0) {
        /*Герой может ходить, только если:
- окно активно;
- интерфейс закрыт;
- курсор не освобождён;
- вступление завершилось;
- это не тест;
- не идёт переход в другую комнату.*/
        float forward = (sf::Keyboard::isKeyPressed(sf::Keyboard::W) ? 1.f : 0.f) -
                        (sf::Keyboard::isKeyPressed(sf::Keyboard::S) ? 1.f : 0.f);
        float side = (sf::Keyboard::isKeyPressed(sf::Keyboard::D) ? 1.f : 0.f) -
                     (sf::Keyboard::isKeyPressed(sf::Keyboard::A) ? 1.f : 0.f);
       float oldX = camera.x, oldZ = camera.z;
        camera.move(forward, side, dt);
        walking = std::abs(camera.x - oldX) + std::abs(camera.z - oldZ) > .0001f;
        if (walking)
           walkPhase += dt * 7;
    }
    if (state.room == 0 && intro > 3.4f && news.getBuffer()) {
        /*Новости работают, только если:
- герой в первой комнате;
- вступление закончилось;
- файл новости был успешно загружен.*/
        if (news.getStatus() != sf::Sound::Playing)
            news.play();
        auto direction = camera.direction();
        sf::Listener::setPosition(camera.x, camera.y, camera.z);
        sf::Listener::setDirection(direction.x, direction.y, direction.z);
        news.setVolume(tvMuted || testMode ? 0.f : 68.f);
    } else
        news.stop();
    if (broadcast.active) {
        if (state.room != 0)
            broadcast.stop();
        else if (testMode)
            broadcast.advance(dt);
        else if (news.getStatus() == sf::Sound::Playing) {
            float current = news.getPlayingOffset().asSeconds();
            if (current + .15f < broadcast.elapsed)
                broadcast.stop(); //Субтитры перематываются на ту же секунду, что и звук
            else
                broadcast.seek(current);
        } else
            broadcast.stop();
    }
     if (panel != "terminal")
        dragging = false;
    if (simulating && focused) {
        stepTime += dt;
        while (stepTime >= .7f && simulating) {
            stepTime -= .7f;
            advanceProgram();
        }
    }
    updateFeedback(dt);
    syncCursor();
}
const World &Game::equipmentWorld() const {
    if (applying && step > 0 && step <= simulation.steps.size())
        return simulation.steps[step - 1].world;
    return state.world;
}
void Game::thinkOnce(unsigned flag, const std::string &words) {
    if (!(thoughtFlags & flag)) {
        thoughtFlags |= flag;
        think(words);
    }
}



void Game::startProgram(bool apply) {
    if (simulating || applying)
        return;
    simulation = Interpreter{}.run(editor.roots, state.world, state.room);
    step = 0;
    stepTime = 0;
    dragging = false;
    applying = false;
    if (apply && !simulation.ok) {
        state.apply(simulation);
        step = simulation.steps.size();
        simulating = false;
        notify(simulation.message + " Стабильность −20%.");
        atmosphere.effect(4, 18.f, .5f);
        revealStep();
        checkpoint();
        return;
    }
    applying = apply;
    simulating = true;
    notify(apply ? "Выполнение программы: оборудование включается по шагам."
                 : "Безопасная проверка модели: оборудование не изменяется.");
}
void Game::advanceProgram() {
    if (!simulating)
        return;
    if (step < simulation.steps.size()) {
        ++step;
        revealStep();
        return;
    }
    simulating = false;
    if (applying) {
        state.apply(simulation);
        applying = false;
        notify(simulation.message);
        checkpoint();
    } else
        notify(simulation.ok ? "Проверка завершена. Теперь можно запустить программу."
                             : simulation.message);
}
void Game::revealStep() {
    if (!step || step > simulation.steps.size())
        return;
    const auto &target = simulation.steps[step - 1].path;
    if (target.empty())
        return;
    float y = 0;
    std::function<void(const std::vector<Block> &, std::vector<int>)> visit =
        [&](const auto &list,
            auto path) {
            for (int i = 0; i < int(list.size()); ++i) {
                auto p = path;
                p.push_back(i);
                if (p == target) {
                    float screen = 202 + y - editor.scroll;
                    if (screen < 200 || screen > 492)
                        editor.scroll = std::max(0, int(y) - 120);
                }
                y += 37;
                if (container(list[i].op)) {
                    visit(list[i].children, p);
                    y += 28;
                }
            }
        };
    visit(editor.roots, {});
}
void Game::updateFeedback(float dt) {
    const auto &w = equipmentWorld();
    relayFlash = std::max(0.f, relayFlash - dt);
    if (w.module && !observedWorld.module) {
        atmosphere.effect(4);
        atmosphere.effect(7, 17.f);
        relayFlash = 1;
    }
    if (w.repaired && !observedWorld.repaired) {
        atmosphere.effect(4);
        atmosphere.effect(7, 17.f);
        relayFlash = 1;
        thinkOnce(2, "Контакт есть. Треск стих.");
    }
    if (w.pressure < observedWorld.pressure) {
        atmosphere.effect(5, 27.f);
        relayFlash = .4f;
        thinkOnce(1, "Работает. Главное — не переборщить с давлением.");
    }
    if ((w.opened && !observedWorld.opened) || (w.cooling && !observedWorld.cooling)) {
        atmosphere.effect(4);
        atmosphere.effect(6, 26.f);
        relayFlash = 1;
    }
    if (w.cooling && !observedWorld.cooling)
        thinkOnce(4, "Вентиляция ожила. Мощности на охлаждение хватило.");
    int spinning = 0;
    for (int i = 0; i < 3; ++i) {
        if (w.active[i] && !observedWorld.active[i]) {
            atmosphere.effect(4, 22.f, 1.f + i * .08f);
            relayFlash = .5f;
        }
        if (w.spin[i])
            ++spinning;
        if (w.spin[i] && !observedWorld.spin[i]) {
            atmosphere.effect(6, 22.f, 1.f + i * .12f);
            thinkOnce(8, "Первая турбина набирает обороты. Остальные — в том же порядке.");
        }
        float target = state.room == 2 && w.spin[i] ? 2.8f + i * .23f : 0;
        rotorSpeed[i] += (target - rotorSpeed[i]) * std::min(1.f, dt * .7f);
        // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
        // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
        rotorAngle[i] += rotorSpeed[i] * dt;
    }
    if (w.active[3] && !observedWorld.active[3]) {
        atmosphere.effect(4, 22.f, 1.2f);
        // Используем состояние соответствующего контура: предметы, выполненные этапы и работу механизмов. Важно менять именно свой сектор, чтобы не затронуть прогресс другой главы.
        // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
        relayFlash = .5f;
    }
    float targetExposure =
        state.room == 0 ? (w.module ? 1.f : .78f)
        : state.room == 1
            ? (w.lights ? .96f : .74f)
            // Работаем с камерой или целью под прицелом. Координаты и направление определяют, виден ли предмет и подошёл ли герой достаточно близко для взаимодействия.
            // Ограничиваем значение допустимым диапазоном. Это защищает интерфейс, проценты, индексы и анимации от выхода за предусмотренные границы.
            : .82f + spinning * .06f;
    roomExposure += (targetExposure - roomExposure) * std::min(1.f, dt * 1.2f);
    observedWorld = w;
    auto d = camera.direction();
    // Работаем с камерой или целью под прицелом. Координаты и направление определяют, виден ли предмет и подошёл ли герой достаточно близко для взаимодействия.
    // Используем состояние соответствующего контура: предметы, выполненные этапы и работу механизмов. Важно менять именно свой сектор, чтобы не затронуть прогресс другой главы.
    sf::Listener::setPosition(camera.x, camera.y, camera.z);
    sf::Listener::setDirection(d.x, d.y, d.z);
    bool faulty =
        state.room == 0 ? !state.faultyModule && !w.module : state.room == 1 && !w.repaired;
    // Обрабатываем стабильность контура. Это запас работоспособности, а не процент прохождения; ошибочное применение может уменьшить его, а ремонтный модуль восстанавливает запас в пределах максимума.
    // Используем состояние соответствующего контура: предметы, выполненные этапы и работу механизмов. Важно менять именно свой сектор, чтобы не затронуть прогресс другой главы.
    atmosphere.update(dt, state.room, w.module, w.cooling, faulty, spinning, walking,
                      focused && intro > 3.4f && !state.won && state.stability > 0, !panel.empty());
}
void Game::transitionOverlay() {
    // Рисуем форму, рамку или подсветку. Эти элементы отделяют кнопки и подсказки от фона; взаимодействие задаётся проверкой мыши, а не самой формой.
    // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
    if (transitionTarget < 0)
        return;
    float alpha = transitionTime < .8f ? transitionTime / .8f : (1.6f - transitionTime) / .8f;
    box(0, 0, 1280, 800,
        // Ограничиваем значение допустимым диапазоном. Это защищает интерфейс, проценты, индексы и анимации от выхода за предусмотренные границы.
        // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
        sf::Color(0, 0, 0, static_cast<sf::Uint8>(std::clamp(alpha, 0.f, 1.f) * 255)));
}
int Game::smoke(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    int checks = 0;
    auto expect = [&](bool value, const char *label) {
        ++checks;
        if (!value)
            // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
            // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
            throw std::runtime_error(label);
    };
    auto snap = [&](const char *name) {
        clicked = false;
        // Выводим изображение на игровой холст. Сам рисунок не меняет прогресс: он лишь показывает текущее состояние оборудования, предметов или интерфейса.
        scene();
        hud();
        modal();
        canvas.display();
        // Записываем результат или сохранение в файл. Прогресс хранится отдельно от рисунка: повторная загрузка должна восстановить факты о ремонте, а не изображение окна.
        // Выводим изображение на игровой холст. Сам рисунок не меняет прогресс: он лишь показывает текущее состояние оборудования, предметов или интерфейса.
        expect(canvas.getTexture().copyToImage().saveToFile((dir / name).string()), "screenshot");
    };
    // Изолированная проверка не затрагивает сохранения игрока.
    if (dir.filename()=="atlas-check") {
        intro=4;
        state=State{};
        toggleAtlas();
        expect(panel.empty(), "atlas locked");
        state.cabinet=true;
        panel="reserve";
        snap("atlas-shelf.png");
        mouse={965,365};clicked=true;modal();
        expect(state.tabletTaken && panel.empty(),"atlas taken");
        State restored;
        expect(SaveStore::save(state,dir/"atlas-test.sav") &&
               SaveStore::load(restored,dir/"atlas-test.sav") && restored.tabletTaken,"atlas save");
        toggleAtlas();
        snap("atlas-off.png");
        expect(panel=="atlas" && atlas.online==0,"atlas offline");
        for (chapter=2;chapter<=5;++chapter) {
            atlasOverlay();
            expect(atlas.online==chapter-1,"atlas sector count");
        }
        mouse={570,490};clicked=true;atlasOverlay();
        expect(atlas.selected==3,"atlas selection");
        snap("atlas-online.png");
        panel.clear();chapter=1;state=State{};thoughtTime=0;
        return 0;
    }
    auto finish = [&]() {
        for (int i = 0; i < 220 && simulating; ++i)
            // Используем состояние соответствующего контура: предметы, выполненные этапы и работу механизмов. Важно менять именно свой сектор, чтобы не затронуть прогресс другой главы.
            // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
            update(.71f);
    };
    auto crossDoor = [&]() {
        int previousRoom = state.room;
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        // Используем состояние соответствующего контура: предметы, выполненные этапы и работу механизмов. Важно менять именно свой сектор, чтобы не затронуть прогресс другой главы.
        doorReveal = 1;
        useTarget();
        expect(transitionTarget >= 0 && state.room == previousRoom,
               "door starts transition without teleport");
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        // Учитываем время в секундах. Умножение на dt делает движение и анимацию независимыми от числа кадров, а таймеры определяют момент следующего этапа.
        update(.81f);
        expect(transitionSwitched, "room changes at fade midpoint");
        update(.81f);
        expect(transitionTarget < 0, "room fade completes");
    };
    // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    auto click = [&](float x, float y) {
        mouse = {x, y};
        clicked = true;
        modal();
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Повторяем обработку элементов или шагов. Границы цикла определяют число итераций; в массиве с N элементами последним допустимым индексом обычно является N−1.
        clicked = false;
    };
    auto aim = [&](int kind) {
        for (const auto &object : objects) {
            // Выбираем действие по условию или текущему состоянию. Пропущенная ветвь не выполняет ремонт сама собой: необходимые признаки должны быть подготовлены предыдущими шагами.
            auto *device = dynamic_cast<Device *>(object.get());
            auto *item = dynamic_cast<Collectible *>(object.get());
            if ((device && device->kind == kind) || (kind == 6 && dynamic_cast<Readable *>(object.get())) ||
                (kind == -1 && item && !item->secret)) {
                auto p = targetPoint(*object);
                // Работаем с камерой или целью под прицелом. Координаты и направление определяют, виден ли предмет и подошёл ли герой достаточно близко для взаимодействия.
                camera.x = p.x;
                camera.z = 2.35f;
                camera.aimAt(p);
                return;
            }
        }
        // Обрабатываем стабильность контура. Это запас работоспособности, а не процент прохождения; ошибочное применение может уменьшить его, а ремонтный модуль восстанавливает запас в пределах максимума.
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        throw std::runtime_error("Missing test target");
    };
    expect(state.room == 0 && state.stability == 100 && !state.notebook && !state.world.module,
           "launch starts a fresh chapter");
    // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
    {
        ProgramEditor e;
        e.roots = {{Op::Loop, 3, {{Op::Vent}}}};
        expect(
            e.drop({Op::Open}, {}, {}, 1) && e.roots.size() == 2 &&
                // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
                // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
                e.roots[0].children.size() == 1,
            "drop outside loop stays outside");
        expect(e.drop({Op::Seal}, {}, {0}, 0) && e.roots[0].children[0].op == Op::Seal,
               "drop inside loop");
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        expect(e.drop({}, {0, 1}, {}, 1) && e.roots[1].op == Op::Vent, "move action out of loop");
        expect(!e.drop({}, {0}, {0}, 0) && e.roots[0].children.size() == 1,
               "reject recursive self drop");
        expect(
            e.drop({}, {0}, {}, 3) && e.roots.back().children.size() == 1,
            // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
            // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
            "move subtree intact");
        e.roots = {{Op::Seal}, {Op::Loop, 2, {}}};
        expect(e.drop({}, {0}, {1}, 0) && e.roots[0].children[0].op == Op::Seal,
               "rebase destination after removal");
    }
    // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
    // Отделяем проверочный режим от настоящего применения. Симуляция и тесты должны показывать результат без случайного изменения реального прогресса или пользовательского сохранения.
    {
        panel = "terminal";
        testMode = false;
        clicked = true;
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        mouse = {200, 220};
        modal();
        clicked = false;
        expect(dragging && editor.roots.empty(), "palette press begins drag without adding");
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        mouse = {440, 203};
        released = true;
        modal();
        released = false;
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        expect(editor.roots.size() == 1 && editor.roots[0].op == Op::Loop,
               "palette release inserts loop");
        clicked = true;
        mouse = {200, 353};
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        modal();
        clicked = false;
        mouse = {460, 237};
        released = true;
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        modal();
        released = false;
        expect(editor.roots[0].children.size() == 1 && editor.roots[0].children[0].op == Op::Vent,
               "drag palette into loop body");
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        clicked = true;
        mouse = {200, 397};
        modal();
        clicked = false;
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
        mouse = {440, 302};
        snap("00-drag-insertion.png");
        released = true;
        modal();
        // Проверяем попадание мыши в зону элемента и факт клика/отпускания. Только подходящее сочетание разрешает изменить состояние; простое наведение служит подсветкой.
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        released = false;
        expect(editor.roots.size() == 2 && editor.roots[1].op == Op::Open,
               "drop after closing brace escapes loop");
        testMode = true;
        // Работаем с программой игрока как с деревом блоков. Вложенные команды принадлежат родительскому for/if, поэтому перенос контейнера должен сохранять его содержимое.
        // Изменяем содержимое коллекции: добавляем, удаляем или очищаем элементы. После удаления нельзя продолжать использовать прежние индексы или указатели без проверки.
        panel.clear();
        editor = {};
        dragging = false;
    }
    // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
    {
        auto view = fittedView({1920, 1080});
        auto v = view.getViewport();
        expect(
            v.left == 0 && v.top == 0 && v.width == 1 && v.height == 1,
            // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
            "wide display uses the full window");
        auto tall = fittedView({1080, 1920}).getViewport();
        expect(tall.top == 0 && tall.height == 1 && tall.width == 1,
               "portrait display uses the full window");
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        auto native = fittedView({1920, 1200}).getViewport();
        expect(native.left == 0 && native.top == 0 && native.width == 1 && native.height == 1,
               "16:10 uses full display");
        window.setView(view);
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        auto center = window.mapCoordsToPixel({640, 400});
        auto mapped = window.mapPixelToCoords(center);
        expect(std::abs(mapped.x - 640) < 2 && std::abs(mapped.y - 400) < 2,
               "captured mouse centers in scaled viewport");
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        // Подготавливаем значения для следующей операции. int применяют для целых индексов и счётчиков, float/double — для координат и времени; const запрещает случайное изменение.
        auto buttonPixel = window.mapCoordsToPixel({1000, 635});
        auto buttonPoint = window.mapPixelToCoords(buttonPixel);
        expect(sf::FloatRect(866, 620, 305, 34).contains(buttonPoint),
               "scaled mouse reaches terminal button");
        // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
        auto left = window.mapPixelToCoords({0, int(window.getSize().y / 2)});
        expect(std::abs(left.x) < .001f, "window edge maps to interface edge");
        configureWindow();
        expect(
            window.getView().getSize() == sf::Vector2f(1280, 800),
            // Описываем интерфейс или устройство типа. Данные отвечают за состояние объекта, методы — за действия; virtual/override позволяют обращаться к разным наследникам через общий интерфейс.
            "window configuration restores virtual scene");
    }
    auto originalSavePath = savePath;
    savePath = dir / "startup-test.sav";
    // Обрабатываем стабильность контура. Это запас работоспособности, а не процент прохождения; ошибочное применение может уменьшить его, а ремонтный модуль восстанавливает запас в пределах максимума.
    // Используем состояние соответствующего контура: предметы, выполненные этапы и работу механизмов. Важно менять именно свой сектор, чтобы не затронуть прогресс другой главы.
    State previous;
    previous.room = 1;
    previous.stability = 80;
    previous.notebook = true;
    // Записываем результат или сохранение в файл. Прогресс хранится отдельно от рисунка: повторная загрузка должна восстановить факты о ремонте, а не изображение окна.
    // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
    previous.faultyModule = true;
    previous.world.module = true;
    previous.world.opened = true;
    expect(SaveStore::save(previous, savePath), "startup fixture");
    // Отделяем проверочный режим от настоящего применения. Симуляция и тесты должны показывать результат без случайного изменения реального прогресса или пользовательского сохранения.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    testMode = false;
    sessionDirty = false;
    autosave();
    State preserved;
    // Записываем результат или сохранение в файл. Прогресс хранится отдельно от рисунка: повторная загрузка должна восстановить факты о ремонте, а не изображение окна.
    // Обрабатываем стабильность контура. Это запас работоспособности, а не процент прохождения; ошибочное применение может уменьшить его, а ремонтный модуль восстанавливает запас в пределах максимума.
    expect(SaveStore::load(preserved, savePath) && preserved.room == 1 && preserved.stability == 80,
           "untouched fresh session preserves old save");
    testMode = true;
    savedState = preserved;
    // Обрабатываем стабильность контура. Это запас работоспособности, а не процент прохождения; ошибочное применение может уменьшить его, а ремонтный модуль восстанавливает запас в пределах максимума.
    // Проверяем обязательное условие. Если оно нарушено, выполнение этой операции прекращается с диагностикой: продолжать с неверными данными было бы опаснее.
    hasSave = true;
    resumeSaved();
    expect(state.room == 1 && state.stability == 80, "explicit continue restores checkpoint");
    state = {};
    // Отделяем проверочный режим от настоящего применения. Симуляция и тесты должны показывать результат без случайного изменения реального прогресса или пользовательского сохранения.
    // Храним логические признаки: true означает выполненное условие, false — невыполненное. Такие признаки помогают не повторять уже завершённые действия.
    sessionDirty = false;
    makeRoom();
    testMode = false;
    autosave(true);
    State explicitSave;
    expect(SaveStore::load(explicitSave, savePath) && explicitSave.room == 0 &&
               explicitSave.stability == 100,
           "explicit save writes fresh session");
    testMode = true;
    savePath = originalSavePath;
    std::filesystem::remove(dir / "startup-test.sav");
    hasSave = true;
    savedState = previous;
    notificationTime = 0;
    {
        Atmosphere audio;
        audio.initialize(true);
        audio.update(.5f, 0, false, false, true, 0, true, true, false);
        expect(audio.footsteps == 1 && audio.events == 1, "walking emits a muted test footstep");
        audio.update(1, 0, false, false, true, 0, false, true, false);
        expect(audio.footsteps == 1, "stationary camera emits no footsteps");
    }
    intro = 1;
    chapterCard();
    canvas.display();
    expect(canvas.getTexture().copyToImage().saveToFile((dir / "00-chapter.png").string()),
           "chapter card");
    intro = 4;
    camera.x = -2.8f;
    camera.z = 5.6f;
    camera.aimAt({-2.f, 2.f, 0});
    snap("01-first-person.png");
    aim(7);
    useTarget();
    expect(panel.empty() && state.tvHeard && broadcast.active, "news start without modal");
    broadcast.advance(10);
    useTarget();
    expect(broadcast.starts == 2 && broadcast.elapsed == 0, "news E restarts every time");
    snap("02-television.png");
    aim(2);
    useTarget();
    expect(broadcast.active && panel.empty() && notificationTime > 0,
           "equipment notification visible during news");
    auto serial = notificationSerial;
    useTarget();
    expect(notificationSerial == serial + 1, "repeated action refreshes notification");
    snap("02-news-and-notification.png");
    aim(7);
    broadcast.advance(broadcast.duration() + 1);
    expect(!broadcast.active, "subtitles finish");
    useTarget();
    expect(broadcast.active && broadcast.starts == 3, "news replay after end");
    broadcast.stop();
    aim(1);
    useTarget();
    expect(panel == "fuse", "fuse ray interaction");
    snap("03-faulty-module.png");
    click(920, 548);
    expect(state.faultyModule && !state.world.module, "remove defective module UI");
    snap("04-empty-socket.png");
    panel.clear();
    cursorFree = true;
    mouse = {1030, 742};
    clicked = true;
    hud();
    clicked = false;
    expect(panel == "inventory", "inventory icon opens actual window");
    snap("05-inventory-faulty.png");
    panel.clear();
    cursorFree = false;
    aim(-1);
    useTarget();
    expect(state.notebook && panel == "note", "notebook ray interaction");
    snap("06-notebook.png");
    panel.clear();
    aim(0);
    useTarget();
    snap("07-lock.png");
    click(260, 400);
    click(260, 400);
    click(680, 400);
    click(890, 400);
    click(600, 560);
    expect(state.cabinet && !state.carrying, "cabinet lock");
    snap("08-reserve.png");
    click(950, 395);
    expect(state.tabletTaken, "atlas pickup");
    click(350, 350);
    expect(state.carrying, "take spare module");
    panel.clear();
    useTarget();
    expect(panel == "reserve", "cabinet reopens after spare pickup");
    click(650, 540);
    expect(state.hasRepairKit, "cabinet repair kit pickup");
    click(650, 540);
    expect(state.hasRepairKit, "no second repair pickup");
    panel = "inventory";
    selectedItem = 1;
    snap("09-inventory-two-modules.png");
    panel.clear();
    aim(1);
    useTarget();
    click(920, 548);
    expect(state.world.module && !state.carrying, "install new module UI");
    snap("10-module-installed.png");
    panel.clear();
    aim(0);
    useTarget();
    expect(panel == "reserve", "cabinet reopens after installation");
    snap("10-cabinet-revisited.png");
    panel.clear();
    aim(2);
    useTarget();
    editor.roots = {{Op::Open}};
    click(290, 637);
    expect(state.stability == 80, "program penalty");
    expect(simulation.steps.back().path == std::vector<int>{0} && simulation.steps.back().error,
           "failed application locates red command");
    snap("10b-program-error.png");
    editor = {};
    panel = "inventory";
    selectedItem = 1;
    click(800, 635);
    expect(state.stability == 100 && !state.hasRepairKit, "repair kit used from inventory");
    snap("10-repair-used.png");
    panel = "terminal";
    click(200, 308);
    click(200, 265);
    click(500, 250);
    click(200, 220);
    click(500, 288);
    click(818, 289);
    click(818, 289);
    click(200, 351);
    click(500, 250);
    click(200, 395);
    expect(editor.roots.size() == 2 && editor.roots[1].children.size() == 2, "nested editor");
    expect(editor.roots[1].children[0].count == 3, "loop count plus");
    click(781, 289);
    expect(editor.roots[1].children[0].count == 2, "loop count minus");
    click(818, 289);
    click(1000, 635);
    expect(panel == "programHelp", "program guide opens");
    snap("11-program-guide.png");
    click(1180, 90);
    expect(panel == "terminal" && !editor.roots.empty(), "guide returns preserving program");
    snap("11-terminal.png");
    click(110, 636);
    for (int i = 0; i < 30; ++i)
        update(.8f);
    expect(simulation.ok && !state.world.opened && state.stability == 100, "safe simulation");
    snap("12-simulation.png");
    auto quietEffects = atmosphere.events;
    startProgram(false);
    for (int i = 0; i < 5; ++i)
        update(.71f);
    expect(
        !applying && state.world.pressure == 3 && simulation.steps[step - 1].loops.size() == 1 &&
            atmosphere.events == quietEffects,
        "loop preview leaves equipment and mechanical events unchanged");
    snap("12b-active-block.png");
    finish();
    click(290, 636);
    expect(applying && !state.world.opened, "application animates before committing");
    focused = false;
    update(.8f);
    expect(step == 0 && applying, "application pauses on lost focus");
    focused = true;
    update(.71f);
    expect(!state.world.opened, "partial application does not save partial world");
    for (int i = 0; i < 3; ++i)
        update(.71f);
    expect(equipmentWorld().pressure == 2 && state.world.pressure == 3,
           "equipment playback advances before atomic commit");
    auto blocksBefore = editor.roots.size();
    click(200, 220);
    expect(editor.roots.size() == blocksBefore && !dragging, "running program cannot be edited");
    click(1000, 635);
    expect(panel.empty() && applying, "observe equipment leaves application running");
    aim(1);
    snap("12c-observe-equipment.png");
    panel = "terminal";
    finish();
    expect(state.world.opened, "door program");
    panel.clear();
    aim(3);
    update(1);
    expect(doorReveal > 0 && doorReveal < 1, "door opens gradually");
    snap("13a-door-opening.png");
    doorReveal = 1;
    snap("13-open-door.png");
    crossDoor();
    expect(state.room == 1, "room 2 ray exit");
    expect(!terminalHintActive(), "terminal cue waits for physical repair");
    snap("14-distribution.png");
    aim(4);
    useTarget();
    click(340, 370);
    click(600, 370);
    click(860, 370);
    snap("15-physical-repair.png");
    click(600, 540);
    expect(state.world.repaired, "physical repair");
    expect(terminalHintActive(), "repaired distributor enables subtle terminal cue");
    collect(true);
    expect(state.stability == 100, "hidden repair module");
    aim(2);
    useTarget();
    editor.roots = solution(1);
    click(290, 636);
    finish();
    expect(state.world.cooling, "cooling");
    expect(!terminalHintActive(), "distribution cue stops after cooling");
    panel.clear();
    aim(3);
    crossDoor();
    expect(state.room == 2, "generator room");
    expect(!terminalHintActive(), "generator cue waits for regulation viewing");
    snap("16-generator.png");
    aim(6);
    useTarget();
    expect(panel == "manual" && regulationViewed && terminalHintActive(),
           "reading regulation enables terminal cue");
    panel.clear();
    cursorFree = true;
    mouse = {1090, 740};
    clicked = true;
    hud();
    clicked = false;
    expect(panel == "journal", "journal icon");
    snap("17-journal.png");
    mouse = {1150, 740};
    clicked = true;
    hud();
    clicked = false;
    expect(panel == "atlas", "atlas icon");
    snap("18-controls.png");
    mouse = {1210, 740};
    clicked = true;
    hud();
    clicked = false;
    expect(saveToast > 0, "save icon confirmation");
    cursorFree = false;
    panel.clear();
    aim(2);
    useTarget();
    editor.roots = solution(2);
    click(290, 636);
    for (int i = 0; i < 4; ++i)
        update(.71f);
    expect(rotorSpeed[0] > 0 && !state.won, "first turbine accelerates during application");
    snap("18b-turbine-startup.png");
    click(1000, 635);
    expect(panel.empty(), "observe turbine startup");
    camera.x = -1.2f;
    camera.z = 5.8f;
    camera.aimAt({-.5f, 1.9f, 0});
    snap("18c-moving-turbines.png");
    finish();
    expect(state.won, "chapter completion");
    expect(!terminalHintActive(), "terminal cue stops on completion");
    panel = "win";
    finaleTime = 0;
    update(.3f);
    expect(panel == "win" && finaleTime > .2f, "finale starts automatically after grid connection");
    snap("19a-city-dark.png");
    for (int i = 0; i < 4; ++i)
        update(1);
    expect(finaleTime > 4, "finale progresses");
    snap("19b-city-lighting.png");
    for (int i = 0; i < 7; ++i)
        update(1);
    expect(finaleTime > 10 && state.won, "finale reaches completion");
    expect(rotorSpeed[0] > 0 && rotorSpeed[1] > 0 && rotorSpeed[2] > 0,
           "three turbines accelerate");
    snap("19-finale.png");
    state.stability = 0;
    panel = "lose";
    snap("20-failure.png");
    click(600, 465);
    expect(state.stability == 100 && !state.faultyModule && finaleTime == 0,
           "chapter restart resets cinematic");
    {
        intro = 4;
        panel.clear();
        state.notebook = true;
        state.stability = 80;
        editor.roots = {{Op::Seal}};
        float yawBefore = camera.yaw;
        toggleFullscreen();
        auto desktop = sf::VideoMode::getDesktopMode();
        expect(fullscreen && window.getSize() == sf::Vector2u(desktop.width, desktop.height),
               "fullscreen uses actual desktop resolution");
        scene();
        hud();
        modal();
        canvas.display();
        window.clear();
        window.draw(sf::Sprite(canvas.getTexture()));
        sf::Texture displayCapture;
        expect(displayCapture.create(window.getSize().x, window.getSize().y),
               "fullscreen capture allocation");
        displayCapture.update(window);
        auto image = displayCapture.copyToImage();
        auto sampled = image.getPixel(window.getSize().x / 2, window.getSize().y / 2);
        expect(int(sampled.r) + sampled.g + sampled.b > 30,
               "fullscreen scene contains rendered content");
        window.display();
        expect(image.saveToFile((dir / "00-fullscreen-display.png").string()),
               "fullscreen frame survives window recreation");
        auto center = window.mapCoordsToPixel({640, 400});
        expect(std::abs(center.x - int(desktop.width / 2)) <= 1 &&
                   std::abs(center.y - int(desktop.height / 2)) <= 1,
               "fullscreen cursor targets screen center");
        toggleFullscreen();
        expect(!fullscreen && window.isOpen() && state.notebook && state.stability == 80 &&
                   editor.roots.size() == 1 && camera.yaw == yawBefore,
               "window toggle preserves chapter and program");
    }
    captureArchitecture(dir);
    std::cout << "PASS: " << checks << " first-person interface and rendering checks\n";
    return 0;
}

int Game::run(const std::string &capture) {
    if (!capture.empty()) {
        intro = 4;
        elapsed = 3;
        if (capture.find("room2") != std::string::npos)
            state.room = 1;
        if (capture.find("room3") != std::string::npos)
            state.room = 2;
        makeRoom();
        scene();
        hud();
        modal();
        canvas.display();
        return canvas.getTexture().copyToImage().saveToFile(capture) ? 0 : 2;
    }
    while (window.isOpen()) {
        float dt = std::min(timer.restart().asSeconds(), .05f);
        if (loadingClock >= 0) {
            sf::Event pending;
            while (window.pollEvent(pending)) {
                if (pending.type == sf::Event::Closed) window.close();
                if (pending.type == sf::Event::Resized)
                    window.setView(fittedView({pending.size.width,pending.size.height}));
            }
            clicked = released = false;
            updateLoading(dt);
        } else if(roomFadeClock>=0) {
            sf::Event pending;while(window.pollEvent(pending)) if(pending.type==sf::Event::Closed)window.close();
            clicked=released=false;updateRoomFade(dt);
        } else {
            event();
            update(dt);
        }
        tooltip.clear();
        scene();
        if (!chapterPause)
            hud();
        modal();
        if (!chapterPause && !mainMenu && chapter == 1)
            transitionOverlay();
        if (!chapterPause && !mainMenu && intro < 3.4f)
            chapterCard();
        if (!mainMenu && !tooltip.empty()) {
            rounded(42, 727, 1196, 55, 8, sf::Color(15, 19, 20, 245), sf::Color(106, 119, 113));
            wrapped(tooltip, 59, 739, 1159, 16, sf::Color(218, 223, 210));
        }
        if (!chapterPause && !mainMenu && panel != "atlas") atlasOverlay();
        drawRoomFade();
        drawLoading();
        canvas.display();
        window.clear();
        window.draw(sf::Sprite(canvas.getTexture()));
        window.display();
    }
    return 0;
}

// При прямом запуске главы предыдущие системы уже восстановлены.
// В первой главе планшет появляется только после щелчка по нему в шкафу.
bool Game::atlasReady() const {
    if (intro < 3.4f || mainMenu || chapterPause) return false;
    switch (chapter) {
    case 1: return state.tabletTaken && !state.won && state.stability>0 && !applying && transitionTarget<0;
    case 2: return !water.state.lift && water.state.stability>0 && !water.running && !water.pumpRunning;
    case 3: return !bio.state.city && bio.state.stability>0 && !bio.running && !bio.robotRunning;
    case 4: return !net.state.city && net.state.stability>0 && !net.running && !net.robotRunning;
    case 5: return !finalState.city && !finalState.running && finalState.arrival>=2.5f;
    default: return false;
    }
}

void Game::toggleAtlas() {
    if (panel=="atlas") { panel.clear(); return; }
    if (panel=="atlasHandbook" || panel=="atlasRecords" || panel=="atlasInventory") {
        panel="atlas";
        clicked=false;
        return;
    }
    if (!panel.empty() || !atlasReady()) return;
    atlas.selected=std::min(3,chapter-1);
    atlas.tab=0;
    panel="atlas";
    clicked=false;
}

// Один чертёж используется и на экране планшета, и в миниатюре катсцены.
// Все координаты заданы на плане 640 на 420, включая зоны попадания мыши.
void Game::atlasMap(float x,float y,float k,float pulse,bool interactive) {
    using C=sf::Color;
    auto p=[=](float u,float v){return sf::Vector2f(x+u*k,y+v*k);};
    auto path=[&](float a,float b,float c,float d,C color,float w=1){
        line(p(a,b),p(c,d),color,std::max(1.f,w*k));
    };
    auto rect=[&](float a,float b,float w,float h,float r,C fill,C edge){
        rounded(x+a*k,y+b*k,w*k,h*k,r*k,fill,edge);
    };
    const C colors[]={C(255,185,69),C(67,175,255),C(76,226,147),C(195,148,255)};
    const C grid(40,61,73),off(97,119,132),ground(12,23,32);
    rect(0,0,640,420,12,ground,grid);
    for(int i=20;i<640;i+=20) path(float(i),8,float(i),412,C(26,41,52));
    for(int i=20;i<420;i+=20) path(8,float(i),632,float(i),C(26,41,52));
    rect(24,22,592,376,32,C::Transparent,off);
    rect(31,29,578,362,26,C::Transparent,grid);
    for(int i=0;i<4;++i){
        float u=i%2?386.f:62.f,v=i<2?50.f:246.f;
        const bool active=i<atlas.online;
        C c=active?colors[i]:off;
        bool hover=interactive && sf::FloatRect(x+u*k,y+v*k,192*k,124*k).contains(mouse);
        if(hover && clicked) atlas.selected=i;
        bool selected=interactive && i==atlas.selected;
        path(u+96,v+62,320,v+62,c,3);
        path(320,v+62,320,210,c,3);
        if(active){
            auto center=p(u+96,v+62);
            glow(center.x,center.y,112*k,C(c.r,c.g,c.b,52));
            if(pulse>=0 && i==atlas.online-1){
                float r=pulse*18;
                rect(u-r,v-r,192+2*r,124+2*r,10,C::Transparent,C(c.r,c.g,c.b,sf::Uint8(255*(1-pulse))));
            }
        }
        rect(u,v,192,124,9,C(17,30,39),hover||selected?C::White:c);
        rect(u+6,v+6,180,112,5,C(c.r,c.g,c.b,active?45:12),c);
        // Вид сверху. У каждого сектора свой силуэт оборудования.
        if(i==0){
            for(float a:{18.f,68.f,118.f}){
                rect(u+a,v+18,40,87,4,ground,c);
                for(int j=0;j<6;++j) path(u+a+6,v+28+j*13,u+a+34,v+28+j*13,c,3);
            }
            rect(u+164,v+32,10,60,2,c,c);
        } else if(i==1){
            for(float a:{53.f,138.f}){
                auto q=p(u+a,v+62);
                for(float r:{37.f,33.f,9.f,5.f}) circle(q.x,q.y,r*k,(r==37||r==9)?c:ground);
                path(u+a,v+62,u+a+22,v+40,c,3);
            }
        } else if(i==2){
            for(int j=0;j<5;++j){
                float a=u+16+j*33;
                rect(a,v+17,27,90,12,ground,c);
                path(a+13,v+20,a+13,v+104,c);
                for(int n=0;n<4;++n) path(a+3,v+32+n*19,a+24,v+32+n*19,c);
            }
        } else {
            for(float a:{20.f,132.f}) for(float b:{18.f,71.f}) rect(u+a,v+b,40,34,4,ground,c);
            path(u+45,v+31,u+149,v+93,c,3);
            path(u+45,v+93,u+149,v+31,c,3);
            auto q=p(u+96,v+62);
            circle(q.x,q.y,29*k,c);circle(q.x,q.y,25*k,ground);circle(q.x,q.y,8*k,c);
        }
        if(interactive) text("0"+std::to_string(i+1),x+u+78,y+v+127,13,c);
    }
    auto q=p(320,210);
    circle(q.x,q.y,33*k,atlas.online==4?C::White:off);
    circle(q.x,q.y,30*k,ground);
    circle(q.x,q.y,11*k,atlas.online==4?C::White:off);
}

// Момент подключения определяется сценарием, поэтому при загрузке сохранения
// или повторе главы на карте не останутся включёнными будущие сектора.
void Game::atlasOverlay(){
    using C=sf::Color;
    atlas.available=chapter>1 || state.tabletTaken;
    if(!atlas.available) return;
    bool complete=chapter==1?state.won:chapter==2?water.state.waterOn:
                  chapter==3?bio.state.city:chapter==4?net.state.city:true;
    atlas.online=std::min(4,chapter-1+int(complete));
    const char* names[]={"Энергоснабжение","Водоснабжение","Биосфера","Городская связь"};
    const C colors[]={C(255,185,69),C(67,175,255),C(76,226,147),C(195,148,255)};
    const C white(235,240,244),dim(148,166,182);
    if(panel!="atlas"){
        if(!complete || chapter>4 || (chapter==2 && !water.state.lift)) return;
        float t=chapter==1?finaleTime-1:chapter==2?water.ending-6:chapter==3?bio.ending-1:net.ending;
        if(t<0 || t>5.5f) return;
        int n=chapter-1;
        rounded(26,32,302,248,14,C(4,10,15,239),colors[n]);
        text("АТЛАС    /    СЕКТОР  0"+std::to_string(chapter),45,45,13,colors[n]);
        atlasMap(45,73,.41f,std::fmod(t,1.3f)/1.3f,false);
        text(std::string(names[n])+"  •  в сети",45,251,15,white);
        return;
    }
    rounded(0,0,1280,800,0,C(0,0,0,155));
    rounded(89,86,1102,628,31,C(36,43,50),C(118,130,141));
    rounded(99,96,1082,608,24,C(8,13,18),C(57,66,74));
    text("А Т Л А С",149,133,26,white);
    text("СЛУЖЕБНЫЙ ПЛАНШЕТ    /    07",149,173,12,dim);
    if(button(1040,124,100,36,"Закрыть")) {panel.clear(); clicked=false;return;}
    const char* tabs[] = {"КАРТА", "СПРАВОЧНИК", "ЗАПИСИ", "ИНВЕНТАРЬ"};
    for (int i=0;i<4;++i) {
        float x=336.f+i*173.f;
        if (button(x,124,165,36,tabs[i])) {
            atlas.tab=i;
            if (i==1) { manualZoom=false; panel="atlasHandbook"; }
            else if (i==2) panel="atlasRecords";
            else if (i==3) { panel="atlasInventory"; selectedItem=0; }
            clicked=false;
            return;
        }
    }
    atlas.tab=0;
    if(!atlas.online){
        rounded(143,205,994,448,14,C(13,17,21),C(34,40,44));
        circle(640,412,21,C(59,64,69));circle(640,412,18,C(13,17,21));
        line({640,385},{640,410},C(146,150,152),4);
        centered("НЕТ ПИТАНИЯ",464,15,dim);
        return;
    }
    atlasMap(145,223,1,-1,true);
    text("СИСТЕМЫ В СЕТИ     "+std::to_string(atlas.online)+" / 4",821,172,14,dim);
    for(int i=0;i<4;++i){
        float y=223+108.f*i;
        bool over=sf::FloatRect(818,y,316,94).contains(mouse);
        if(over && clicked) atlas.selected=i;
        C c=i<atlas.online?colors[i]:dim;
        rounded(818,y,316,94,10,over||atlas.selected==i?C(30,44,55):C(17,26,34),atlas.selected==i?c:C(45,59,70));
        circle(843,y+29,5,c);
        text(names[i],862,y+16,19,white);
        text(i<atlas.online?"В СЕТИ":"НЕТ СИГНАЛА",862,y+55,13,c);
    }
    text("0"+std::to_string(atlas.selected+1)+"   /   "+names[atlas.selected],148,657,16,white);
}
} // namespace ooc
