// Экран «Как играть». Он показывает листы справочника, оглавление и учебные подсказки для механизмов игры.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include "BubbleSort.hpp"
#include <sstream>
#include <stdexcept>
namespace ooc {
// Список статей читается при первом открытии. При возврате к оглавлению используем подготовленные данные.
void Game::loadManual() {
    if (!manualArticles.empty())
        return;
    std::ifstream file("assets/manual/manual.txt");
    std::string line;
    while (std::getline(file, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        if (!line.empty() && line[0] == '@') {
            std::istringstream row(line.substr(1));
            std::string group, title, img;
            std::getline(row, group, '|');
            std::getline(row, title, '|');
            std::getline(row, img);
            manualArticles.push_back({std::stoi(group), title, "", img});
        } else if (!manualArticles.empty())
            manualArticles.back().body += line + "\n";
    }
    if (manualArticles.empty())
        throw std::runtime_error("Missing handbook articles");
}
// Обрабатываем навигацию по справочнику отдельно от ввода в самой игре.
void Game::handbookEvent(const sf::Event &e) {
    if (e.type == sf::Event::MouseWheelScrolled && !manualZoom)
        manualScroll = std::clamp(manualScroll - e.mouseWheelScroll.delta * 85.f, 0.f,
                                  std::max(0.f, manualHeight - 460.f));
    if (e.type == sf::Event::KeyPressed && !manualZoom) {
        if (e.key.code == sf::Keyboard::Down || e.key.code == sf::Keyboard::PageDown)
            manualScroll = std::min(std::max(0.f, manualHeight - 460.f), manualScroll + 180);
        if (e.key.code == sf::Keyboard::Up || e.key.code == sf::Keyboard::PageUp)
            manualScroll = std::max(0.f, manualScroll - 180);
        if (e.key.code == sf::Keyboard::Home)
            manualScroll = 0;
    }
}
// Выбор раздела определяет видимые статьи и содержимое страницы.
void Game::handbook() {
    loadManual();
    const sf::Color ink(232, 239, 237), dim(157, 181, 179), accent(96, 205, 184);
    box(20, 20, 1240, 760, sf::Color(7, 17, 23, 255));
    text("СПРАВОЧНИК OUT OF CODE", 45, 38, 26, ink);
    text("Темы слева · колесо / PgUp / PgDn — прокрутка · клик по картинке — увеличить", 45, 77, 14,
         dim);
    const char *groups[] = {"Как играть", "Теория C++", "Глава 1", "Глава 2",
                            "Глава 3",    "Глава 4",    "Глава 5"};
    for (int g = 0; g < 7; ++g) {
        float x = 45 + g * 170.f;
        bool over = sf::FloatRect(x, 110, 160, 40).contains(mouse);
        rounded(
            x, 110, 160, 40, 5,
            g == manualGroup ? sf::Color(35, 90, 85) : sf::Color(22, 38, 47), over ? ink : accent);
        text(groups[g], x + 12, 122, 15, ink);
        if (!manualZoom && over && clicked) {
            manualGroup = g;
            for (int i = 0; i < int(manualArticles.size()); ++i)
                if (manualArticles[i].group == g) {
                    manualIndex = i;
                    break;
                }
            manualScroll = 0;
        }
    }
    float yy = 175;
    for (int i = 0; i < int(manualArticles.size()); ++i)
        if (manualArticles[i].group == manualGroup) {
            bool over = sf::FloatRect(42, yy, 267, 35).contains(mouse);
            rounded(42, yy, 267, 35, 4,
                    i == manualIndex ? sf::Color(35, 77, 78) : sf::Color(16, 31, 39),
                    over ? accent : sf::Color(43, 64, 68));
            text(manualArticles[i].title, 51, yy + 10, 12, ink);
            if (!manualZoom && over && clicked) {
                manualIndex = i;
                manualScroll = 0;
            }
            yy += 40;
        }
    auto &article = manualArticles[manualIndex];
    text(article.title, 335, 172, 22, ink);
    // Перезагружаем иллюстрацию только при смене файла, а не при прокрутке страницы.
    if (article.image != manualImageName) {
        manualImageName = article.image;
        if (!manualImageName.empty() &&
            !manualImage.loadFromFile("assets/manual/images/" + manualImageName))
            throw std::runtime_error("Missing handbook illustration: " + manualImageName);
        manualImage.setSmooth(true);
    }
    // Сохраняем вид холста до ограничения области прокрутки, чтобы отсечение не затронуло остальной интерфейс.
    auto oldView = canvas.getView();
    sf::View body(sf::FloatRect(325, 210 + manualScroll, 905, 480));
    body.setViewport({325 / 1280.f, 210 / 800.f, 905 / 1280.f, 480 / 800.f});
    canvas.setView(body);
    float imageTop = 222, imageHeight = 0;
    if (!article.image.empty()) {
        auto size = manualImage.getSize();
        float scale = std::min(850.f / size.x, 240.f / size.y);
        imageHeight = size.y * scale;
        sf::Sprite pic(manualImage);
        pic.setPosition(340, imageTop);
        pic.setScale(scale, scale);
        canvas.draw(pic);
        text("Нажмите на изображение, чтобы увеличить", 340, imageTop + imageHeight + 7, 13, dim);
    }
    float y = imageTop + imageHeight + 42;
    std::istringstream paragraphs(article.body);
    std::string paragraph;
    while (std::getline(paragraphs, paragraph)) {
        if (paragraph.empty()) {
            y += 12;
            continue;
        }
        float indent = 8.f * paragraph.find_first_not_of(' ');
        std::istringstream words(paragraph);
        std::string word, row;
        while (words >> word) {
            std::string next = row.empty() ? word : row + " " + word;
            sf::Text measure(safeText(next), font, 19);
            if (measure.getLocalBounds().width > 850 && !row.empty()) {
                text(row, 340 + indent, y, 19, ink);
                y += 29;
                row = word;

            } else
                row = next;
        }
        if (!row.empty()) {
            text(row, 340 + indent, y, 19, ink);
            y += 29;
        }
        y += 12;
    }
    manualHeight = y - 210;
    canvas.setView(oldView);
    // Щелчок по иллюстрации открывает её крупно. Повторный ввод обрабатывается уже в режиме просмотра.
    if (!manualZoom && clicked &&
        sf::FloatRect(340, imageTop - manualScroll, 850, imageHeight).contains(mouse) &&
        sf::FloatRect(325, 210, 905, 480).contains(mouse)) {
        manualZoom = true;
        clicked = false;
    }
    float maxScroll = std::max(0.f, manualHeight - 480);
    box(1235, 210, 4, 480, sf::Color(30, 50, 55));
    box(1235, 210 + (maxScroll > 0 ? manualScroll / maxScroll : 0) * 420, 4, 60, accent);
    if (!manualZoom) {
        if (button(335, 716, 180, 42, "← Предыдущая") && manualIndex > 0) {
            --manualIndex;
            manualGroup = manualArticles[manualIndex].group;
            manualScroll = 0;
        }
        if (button(530, 716, 180, 42, "Следующая →") &&
            manualIndex + 1 < int(manualArticles.size())) {
            ++manualIndex;
            manualGroup = manualArticles[manualIndex].group;
            manualScroll = 0;
        }
        text(std::to_string(manualIndex + 1) + " / " + std::to_string(manualArticles.size()), 750,
             730, 14, dim);
        if (panel == "atlasHandbook") {
            if (button(1000,716,220,42,"К карте")) toggleAtlas();
        } else if (button(1000, 716, 220, 42, "В главное меню"))
            menuPage = 0;
    } else {
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, 240));
        auto z = manualImage.getSize();
        float scale = std::min(1200.f / z.x, 700.f / z.y);
        sf::Sprite pic(manualImage);
        pic.setScale(scale, scale);
        pic.setPosition((1280 - z.x * scale) / 2, (800 - z.y * scale) / 2);
        canvas.draw(pic);
        centered("КЛИК ИЛИ ESC — ЗАКРЫТЬ ИЗОБРАЖЕНИЕ", 756, 14, ink);
        if (clicked) {
            manualZoom = false;
            clicked = false;
        }
    }
}
int Game::testHandbook(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    auto shots = std::filesystem::path("assets/manual/images");
    std::filesystem::create_directories(shots);
    // В тестовом режиме готовим иллюстрации для статей с помощью тех же средств рисования, что и в игре.
    auto diagram = [&](const std::string &name, const std::string &title,
                       const std::vector<std::pair<std::string, std::string>> &cards) {
        canvas.clear(sf::Color(10, 22, 30));
        text(title, 65, 45, 30, sf::Color(233, 245, 241));
        text("OUT OF CODE / КОРОТКАЯ ПАМЯТКА", 65, 92, 14, sf::Color(126, 172, 170));
        for (int i = 0; i < int(cards.size()); ++i) {
            float x = 65 + (i % 2) * 585.f, y = 145 + (i / 2) * 155.f;
            rounded(x, y, 550, 132, 12, sf::Color(22, 48, 58), sf::Color(67, 142, 135));
            text(cards[i].first, x + 22, y + 18, 25, sf::Color(120, 225, 195));
            wrapped(cards[i].second, x + 22, y + 62, 500, 20, sf::Color(230, 239, 236));
        }
        canvas.display();
        if (!canvas.getTexture().copyToImage().saveToFile((shots / name).string()))
            throw std::runtime_error("Cannot create manual diagram");
    };
    diagram("variables.png", "ПЕРЕМЕННАЯ = ИМЯ + ЗНАЧЕНИЕ",
            {{"int a = 3;", "int — целое число · a — имя · 3 — значение"},
             {"a = 8;", "= присваивает новое значение: теперь a равно 8"},
             {"float speed = 2.5f;", "float — число с дробной частью"},
             {"bool ready = true;", "bool — true или false"},
             {"std::string name = \"Нова\";", "std::string — текст"},
             {"const int limit = 5;", "const — менять значение нельзя"}});
    diagram("arithmetic.png", "ДЕЛЕНИЕ И ОСТАТОК — РАЗНЫЕ ВЕЩИ",
            {{"7 / 2 = 3", "Целая часть: 2 помещается в 7 три раза"},
             {"7 % 2 = 1", "Осталось 1: 7 = 2 × 3 + 1"},
             {"7.0 / 2.0 = 3.5", "Деление дробных чисел сохраняет дробь"},
             {"8 % 2 = 0", "Остатка нет: число делится на 2"},
             {"2 + 3 * 4 = 14", "Умножение выполняется раньше сложения"},
             {"(2 + 3) * 4 = 20", "Скобки выполняются первыми"}});
    diagram("compare.png", "ПРИСВОИТЬ ИЛИ СРАВНИТЬ?",
            {{"a = 3;", "Записать значение 3 в a"},
             {"a == 3", "Спросить: a равно трём?"},
             {"a != 3", "Спросить: a НЕ равно трём?"},
             {"a >= 3", "Больше трёх или равно трём"},
             {"ready && powered", "И: должны выполняться оба условия"},
             {"left || right", "ИЛИ: достаточно одного условия"}});
    diagram("functions.png", "ФУНКЦИЯ: ВЫЗОВ → ДЕЙСТВИЕ → РЕЗУЛЬТАТ",
            {{"move();", "Вызов готовой функции: сделать шаг"},
             {"void move() { ... }", "Тело функции: как именно выполняется шаг"},
             {"diagnose(2);", "Аргумент 2: проверить устройство № 3"},
             {"return a + b;", "Вернуть вычисленное значение"},
             {"add(2, 3) → 5", "Два аргумента дают результат 5"},
             {"ready() → true / false", "Функция может отвечать на вопрос"}});
    diagram("condition.png", "IF — ДЕЙСТВИЕ ПО УСЛОВИЮ",
            {{"if (ready)", "Проверяем: система готова?"},
             {"ready = true", "ДА → выполняем startPump()"},
             {"ready = false", "НЕТ → пропускаем тело условия"},
             {"{ startPump(); }", "Команда внутри фигурных скобок"},
             {"После }", "Продолжаем следующие команды"},
             {"Важно", "Сам if не ремонтирует оборудование"}});
    diagram("loop.png", "FOR — ПОВТОРИТЬ ТРИ РАЗА",
            {{"int i = 0", "Начало: счётчик равен нулю"},
             {"i < 3", "Условие: продолжать, пока меньше трёх"},
             {"Тело { move(); }", "Один шаг на каждой итерации"},
             {"++i", "Увеличить счётчик на один"},
             {"i: 0 → 1 → 2", "Три значения — три выполнения"},
             {"i == 3 → СТОП", "Условие ложно: цикл завершён"}});
    diagram("arrays.png", "МАССИВ: ИНДЕКСЫ НАЧИНАЮТСЯ С НУЛЯ",
            {{"a[0] = 82", "Первый элемент"},
             {"a[1] = 76", "Второй элемент"},
             {"a[2] = 0", "Третий элемент"},
             {"a[3] = 91", "Четвёртый элемент"},
             {"a[4] = 68", "Пятый элемент"},
             {"a[5] — ОШИБКА", "В массиве из 5 элементов такого индекса нет"}});
    diagram("nesting.png", "СКОБКИ ПОКАЗЫВАЮТ ВЛОЖЕННОСТЬ",
            {{"for (...) { ... }", "Всё внутри повторяется"},
             {"if (...) { ... }", "Всё внутри выполняется по условию"},
             {"for → if → команда", "Повторить проверку и разрешённое действие"},
             {"Команда после }", "Уже вне закрытого блока"}});
    diagram("stability.png", "СТАБИЛЬНОСТЬ КОНТУРА",
            {{"100%", "Полный запас работоспособности"},
             {"Ошибка: −20", "100 → 80 → 60 → 40 → 20 → 0"},
             {"Ремонт: +20", "60 → 80, но не выше 100"},
             {"0%", "Повторить главу или загрузить сохранение"},
             {"Проверить", "Безопасная симуляция"},
             {"Запустить", "Применить к настоящему оборудованию"}});
    diagram("interact.png", "ВЗЯТЬ ПРЕДМЕТ",
            {{"1. Подойти", "Нужна близкая дистанция до объекта"},
             {"2. Навести прицел", "Посмотреть прямо на предмет"},
             {"3. Нажать E / ЛКМ", "Взять или открыть оборудование"},
             {"4. Проверить I", "Взятая деталь находится в инвентаре"}});
    canvas.clear(sf::Color(10, 22, 30));
    text("УПРАВЛЕНИЕ ГЕРОЕМ", 70, 50, 32, sf::Color::White);
    auto key = [&](float x, float y, const char *label) {
        rounded(x, y, 100, 90, 10, sf::Color(35, 65, 75), sf::Color(100, 210, 185));
        text(label, x + 33, y + 22, 32, sf::Color::White);
    };
    key(205, 170, "W");
    key(95, 270, "A");
    key(205, 270, "S");
    key(315, 270, "D");
    text("Перемещение", 95, 390, 24, sf::Color::White);
    key(660, 170, "E");
    text("Взять / взаимодействовать", 790, 197, 23, sf::Color::White);
    key(660, 290, "I");
    text("Инвентарь", 790, 317, 23, sf::Color::White);
    key(660, 410, "J");
    text("Журнал", 790, 437, 23, sf::Color::White);
    text("МЫШЬ — ОСМОТР", 95, 495, 25, sf::Color(125, 225, 200));
    text("ESC — ВЫХОД / ЗАКРЫТЬ ОКНО", 95, 565, 25, sf::Color(125, 225, 200));
    text("TAB — ОСВОБОДИТЬ КУРСОР", 95, 635, 25, sf::Color(125, 225, 200));
    canvas.display();
    canvas.getTexture().copyToImage().saveToFile((shots / "keyboard.png").string());
    auto save = [&](const char *name) {
        clicked = false;
        intro = 4;
        scene();
        hud();
        modal();
        canvas.display();
        if (!canvas.getTexture().copyToImage().saveToFile((shots / name).string()))
            throw std::runtime_error("Handbook screenshot");
    };
    chapterPause = false;
    newGame();
    intro = 4;
    openingThoughts.clear();
    thoughtTime = notificationTime = 0;
    camera.x = 0;
    camera.z = 6.8f;
    camera.aimAt({0, 2, 0});
    save("c1-room.png");
    panel = "note";
    save("c1-note.png");
    panel = "fuse";
    state.panelScrews.fill(false);
    state.panelCoverRemoved = true;
    coverLift = 1;
    save("c1-cover.png");
    state.faultyModule = state.world.module = true;
    state.panelCoverRemoved = false;
    state.panelScrews.fill(true);
    coverLift = 0;
    panel = "terminal";
    editor.roots = {{Op::IfModule, 1, {{Op::Seal}, {Op::Loop, 3, {{Op::Vent}}}, {Op::Open}}}};
    save("c1-program.png");
    state.room = 1;
    state.world.repaired = true;
    state.world.opened = true;
    makeRoom();
    panel = "terminal";
    editor.roots = {
        {Op::Loop, 4, {{Op::Diagnose}, {Op::IfDiagnosed, 1, {{Op::Activate}}}}},
        {Op::LightsOff},
        {Op::CoolingOn}};
    save("c1-distributors.png");
    state.room = 2;
    state.world.cooling = true;
    state.world.active.fill(true);
    makeRoom();
    panel = "terminal";
    editor.roots = {{Op::IfCool, 1, {{Op::Loop, 3, {{Op::Lubricate}, {Op::Spin}}}, {Op::Connect}}}};
    save("c1-turbines.png");
    startWater();
    intro = 4;
    panel = "waterFilter";
    save("c2-filter.png");
    water.state.robot.activate();
    panel = "waterRobot";
    save("c2-robot.png");
    water.state.room = 2;
    water.state.installed = true;
    water.state.filterStage = 4;
    water.state.valves = {1, 2, 1};
    panel = "waterPump";
    waterUse(32);
    editor.roots = {
        {Op::IfModule,
         1,

         {{Op::Loop, 3, {{Op::Spin}}}, {Op::Loop, 3, {{Op::Vent}}}, {Op::Connect}}}};
    save("c2-pump.png");
    startBio();
    intro = bio.opening = 4;
    panel = "bioSensor";
    save("c3-sensor.png");
    bioRoom(1);
    panel = "bioRobot";
    editor.roots = {{Op::Loop, 4, {{Op::Spin}}}, {Op::LightsOff}, {Op::Loop, 2, {{Op::Spin}}}};
    save("c3-robot.png");
    panel = "bioTerminal";
    bio.state.sensorStage = 3;
    bio.state.isolated = true;
    bio.state.panelCleared = true;
    bio.mode = 0;
    editor.roots = bio::solution(0);
    save("c3-program.png");
    bioRoom(2);
    panel = "bioTerminal";
    bio.state.ventilating = true;
    bio.state.filterStage = 3;
    bio.mode = 1;
    editor.roots = bio::solution(1);
    save("c3-air.png");
    startNetwork();
    intro = 4;
    panel = "netReceiverPanel";
    save("c4-receiver.png");
    net.state.room = 1;
    panel = "netRobot";
    save("c4-robot.png");
    panel = "netTerminal";
    net.program = network::solution(1);
    save("c4-program.png");
    net.state.room = 2;
    panel = "netMap";
    net.state.tune(2);
    save("c4-map.png");
    startFinalChapter();
    finalState.arrival = 4;
    panel.clear();
    save("c5-room.png");
    finalState.city = true;
    finalState.slide = 5;
    save("c5-end.png");
    canvas.clear(sf::Color(9, 20, 27));
    centered("ПУЗЫРЬКОВАЯ СОРТИРОВКА", 70, 28, sf::Color::White);
    auto result = network::bubble({network::SortOp::Outer, network::SortOp::Inner,
                                   network::SortOp::Compare, network::SortOp::Swap});
    for (int i = 0; i < 4; ++i) {
        auto frame = result.frames[i * 2];
        for (int j = 0; j < 5; ++j) {
            float x = 250 + j * 150.f, y = 170 + i * 125.f;
            rounded(x, y, 100, 75, 6,
                    j == frame.j || j == frame.j + 1 ? sf::Color(45, 130, 120)
                                                     : sf::Color(35, 50, 70));
            text(std::to_string(frame.values[j]), x + 35, y + 20, 30);
        }
        text(frame.message, 80, 255 + i * 125.f, 16);
    }
    canvas.display();
    canvas.getTexture().copyToImage().saveToFile((shots / "sort.png").string());
    mainMenu = true;
    menuPage = 2;
    panel.clear();
    loadManual();
    for (int i = 0; i < int(manualArticles.size()); ++i) {
        manualIndex = i;
        manualGroup = manualArticles[i].group;
        manualScroll = 0;
        handbook();
        canvas.display();
        if (!canvas.getTexture().copyToImage().saveToFile(
                (dir / ("article-" + std::to_string(i) + ".png")).string()))
            throw std::runtime_error("Manual page");
        if (!manualArticles[i].image.empty() &&
            !std::filesystem::exists(shots / manualArticles[i].image))
            throw std::runtime_error("Manual image missing");
    }
    manualIndex = 19;
    manualGroup = 2;
    manualScroll = 0;
    clicked = false;
    handbook();
    // Проверяем длинную статью, где нижняя часть доступна только после прокрутки.
    if (manualHeight <= 480)
        throw std::runtime_error("Manual article must scroll");
    sf::Event wheel;
    wheel.type = sf::Event::MouseWheelScrolled;
    wheel.mouseWheelScroll.delta = -2;
    handbookEvent(wheel);
    if (manualScroll <= 0)
        throw std::runtime_error("Manual scroll control");
    manualScroll = 0;
    mouse = {400, 300};
    clicked = true;
    handbook();
    if (!manualZoom)
        throw std::runtime_error("Manual image zoom");
    clicked = true;
    handbook();
    if (manualZoom)
        throw std::runtime_error("Manual image closes");
    clicked = false;
    mouse = {600, 130};
    clicked = true;
    handbook();
    clicked = false;
    if (manualGroup != 3)
        throw std::runtime_error("Manual category navigation");
    const bool previousSave = hasSave, previousWater = water.resumeAvailable;
    hasSave = water.resumeAvailable = false;
    mainMenu = true;
    menuPage = 0;
    mouse = {300, 310};
    clicked = true;
    menuScene();
    clicked = false;
    if (!mainMenu || menuPage != 0)
        throw std::runtime_error("Continue must be disabled without save");
    canvas.display();
    canvas.getTexture().copyToImage().saveToFile((dir / "menu-no-save.png").string());
    hasSave = true;
    menuScene();
    canvas.display();
    canvas.getTexture().copyToImage().saveToFile((dir / "menu-with-save.png").string());
    menuPage = 4;
    menuScene();
    canvas.display();
    canvas.getTexture().copyToImage().saveToFile((dir / "about-project.png").string());
    hasSave = previousSave;
    water.resumeAvailable = previousWater;
    return 0;
}
} 
