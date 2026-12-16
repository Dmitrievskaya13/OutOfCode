// Интерфейс и логика программных заданий второй главы: редакторы, блоки, действия робота и проверка решения.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
namespace ooc {
namespace {
const sf::Color paper(237, 232, 218), dim(151, 164, 163), teal(102, 193, 177), red(204, 64, 55),
    gold(220, 169, 100), ink(8, 17, 20);
std::string pumpCode(Op op, int n = 3) {
    switch (op) {
    case Op::Loop:
        return "for (int i=0; i<" + std::to_string(n) + "; ++i) {";
    case Op::IfModule:
        return "if (ready()) {";
    case Op::Spin:
        return "startPump(i);";
    case Op::Vent:
        return "openValveStep();";
    case Op::Connect:
        return "supplyCityWater();";
    default:
        return "?";
    }
}
std::string pumpHelp(Op op) {
    switch (op) {
    case Op::Loop:
        return "Повторить тело N раз. + и − меняют число повторений. Индекс i — номер насоса.";
    case Op::IfModule:
        return "Выполнить тело, если фильтр готов, картридж установлен и клапаны направлены к городу.";
    case Op::Spin:
        return "Запустить насос i. Используйте в цикле с тремя повторениями: по одному для каждого насоса.";
    case Op::Vent:
        return "Открыть главный клапан на один шаг после запуска трёх насосов. Нужно ровно три шага.";
    case Op::Connect:
        return "Подать воду в город. Выполняется после запуска насосов и полного открытия клапана.";
    default:
        return "";
    }
}
std::string robotCaption(water::Op op) {
    switch (op) {
    case water::Op::Move:
        return "Шаг вперёд";
    case water::Op::Left:
        return "Поворот влево";
    case water::Op::Right:
        return "Поворот вправо";
    case water::Op::Take:
        return "Взять картридж";
    case water::Op::Install:
        return "Вернуться в позицию выдачи";
    case water::Op::IfClear:
        return "Если впереди свободно — шаг";
    case water::Op::For:
        return "Повторить действия";
    }
    return "";
}
void clip(sf::RenderTexture &c, sf::FloatRect r) {
    sf::View v(r);
    v.setViewport({r.left / 1280, r.top / 800, r.width / 1280, r.height / 800});
    c.setView(v);
}
} 
// Пульт показывает либо реального робота, либо копию из проверки. Масштаб клетки зависит от размера окна камеры.
void Game::waterCamera(float x, float y, float tile) {
    auto &r = water.previewMode ? water.preview : water.state.robot;
    auto dims = water.terrain.getSize();
    int tw = int(dims.x / 2), th = int(dims.y / 2);
    for (int row = 0; row < 5; ++row)
        for (int col = 0; col < 7; ++col) {
            water::Cell cell{col, row};
            bool gate = (cell == water::Cell{3, 3} && !r.bypassOn()) ||
                        (cell == water::Cell{6, 2} && r.mission() != water::Mission::Fetch);
            int index = gate ? 2 : r.walkable(cell) ? 0 : 1;
            sf::Sprite s(water.terrain, sf::IntRect((index % 2) * tw, (index / 2) * th, tw, th));
            s.setPosition(x + col * tile, y + row * tile);
            s.setScale(tile / tw, tile / th);
            canvas.draw(s);
            if (water.grid) {
                box(x + col * tile, y + row * tile, tile, tile, sf::Color::Transparent, 1,
                    sf::Color(165, 192, 192, 70));
                text(std::string(1, char('A' + col)) + std::to_string(row + 1), x + col * tile + 3,
                     y + row * tile + 2, tile > 65 ? 12 : 9, paper);
            }
            if (gate)
                text(cell.x == 3 ? "D4" : "G3", x + col * tile + tile * .3f,
                     y + row * tile + tile * .4f, 11, gold);
            if (cell == r.obstacle())
                box(x + col * tile, y + row * tile, tile, tile, sf::Color(210, 67, 54, 85), 1, red);
        }
    if (r.mission() == water::Mission::Fetch)
        imageAsset(water.cartridge, x + 6 * tile + tile * .12f, y + tile * .28f, tile * .77f,

                   tile * .5f);
    auto z = water.robot.getSize();
    sf::Sprite s(water.robot);
    s.setOrigin(z.x * .5f, z.y * .5f);
    s.setPosition(x + (water.visual.x + .5f) * tile, y + (water.visual.y + .5f) * tile);
    s.setScale(tile * .93f / z.x, tile * .75f / z.y);
    s.setRotation(r.direction() * 90.f - 90.f);
    canvas.draw(s);
    if (r.carrying())
        imageAsset(water.cartridge, x + water.visual.x * tile, y + water.visual.y * tile,
                   tile * .44f, tile * .28f);
    if (tile > 65) {
        for (int i = 0; i < 7; ++i)
            text(std::string(1, char('A' + i)), x + (i + .5f) * tile, y - 22, 13, dim);
    }
}
// Связываем команды палитры с позициями вставки. Вложенность влияет на отступ и место переноса блока.
void Game::waterRobotEditor() {
    auto &level = water.state.robot;
    bool busy = water.running;
    bool editable =
        (level.mission() == water::Mission::Fetch || level.mission() == water::Mission::Return) &&
        !busy;
    frame(
        "ПУЛЬТ R-02 / МАРШРУТ",

water.previewMode
            ? "БЕЗОПАСНАЯ ПРОВЕРКА / состояние настоящего робота не меняется"
            : "Новый запуск — с текущей позиции R-02. Перетащите команды; после } команда находится вне цикла.");
    text("КОМАНДЫ", 73, 173, 11, dim);
    text("ПРОГРАММА", 401, 173, 11, dim);
    text("СЕРВИСНАЯ КАМЕРА", 855, 173, 11, teal);
    for (int i = 0; i < water::OpCount; ++i) {
        auto op = water::Op(i);
        float y = 204 + i * 47.f;
        bool hover = sf::FloatRect(70, y, 300, 41).contains(mouse);
        rounded(70, y, 300, 41, 4, hover ? sf::Color(53, 77, 81) : sf::Color(27, 43, 49),
                hover ? paper : sf::Color(63, 88, 91));
        text(water::opCode(op), 82, y + 3, 12, paper);
        text(robotCaption(op), 82, y + 23, 10, dim);
        if (hover) {
            tooltip = water::opHelp(op);
            if (clicked && editable) {
                water.dragging = true;
                water.dragTop = water.dragChild = -1;
                water.dragBlock = {op, op == water::Op::For ? 3 : 1, {}};
                water.dragOrigin = mouse;
            }
        }
    }
    rounded(390, 198, 445, 365, 5, ink, sf::Color(58, 81, 86));
    water.slots.clear();
    clip(canvas, {391, 199, 442, 362});
    float y = 208.f - water.scroll;
    const auto &program = level.program();
    auto &view = water.previewMode ? water.preview : level;
    // Для каждой позиции запоминаем номер внешней команды и место внутри цикла. Это различает вставку перед скобкой и после неё.
    auto slot = [&](int t, int c, float x, float yy) { water.slots.push_back({t, c, x, yy}); };
    auto row = [&](const water::Block &b, int t, int child, float x, float yy) {
        bool selected = t == water.selectedTop && child == water.selectedChild;
        bool active = t == view.activeTop() && child == view.activeChild();
        rounded(x, yy, 745 - x, 32, 4,
                active                   ? sf::Color(105, 85, 44)
                : b.op == water::Op::For ? sf::Color(61, 67, 108)
                                         : sf::Color(31, 64, 74),
                selected ? paper : sf::Color(76, 99, 109));
        std::string code = b.op == water::Op::For
                               ? "for (int i=0; i<" + std::to_string(b.repeat) + "; ++i) {"
                               : water::opCode(b.op);
        text(code, x + 9, yy + 7, 12, paper);
        if (yy > 198 && yy < 535 && sf::FloatRect(x, yy, 745 - x, 32).contains(mouse)) {
            tooltip = water::opHelp(b.op);
            if (clicked && !busy) {
                water.selectedTop = t;
                water.selectedChild = child;
                if (editable) {
                    water.dragging = true;
                    water.dragTop = t;
                    water.dragChild = child;
                    water.dragBlock = b;
                    water.dragOrigin = mouse;
                }
            }
        }
        if (b.op == water::Op::For && yy > 198 && yy < 535) {
            bool minus = button(750, yy, 32, 30, "−"), plus = button(791, yy, 32, 30, "+");
            if (editable && (minus || plus)) {
                level.changeRepeat(t, plus ? 1 : -1);
                water.previewMode = false;
                saveWater();
            }
        }
    };
    for (int i = 0; i < int(program.size()); ++i) {
        auto b = program[i];
        slot(i, -1, 400, y - 3);
        row(b, i, -1, 400, y);
        y += 41;
        if (b.op == water::Op::For) {
            float start = y;
            for (int j = 0; j < int(b.body.size()); ++j) {
                slot(i, j, 425, y - 3);
                row(b.body[j], i, j, 425, y);
                y += 39;
            }
            slot(i, int(b.body.size()), 425, y - 3);
            line({411, start}, {411, y}, sf::Color(96, 115, 174), 2);
            text("}", 408, y, 18, dim);
            y += 30;
        }
    }
    slot(int(program.size()), -1, 400, y - 3);
    canvas.setView(canvas.getDefaultView());
    if (program.empty())
        wrapped("Перетащите блок сюда. Цикл открывает отдельное тело для вложенных действий.", 430,
                312, 345, 18, dim);
    // Пока кнопка мыши нажата, показываем переносимый блок. При отпускании ищем подходящую позицию вставки.
    if (water.dragging) {
        const WaterRuntime::Slot *target = nullptr;
        float best = 1e9f;
        if (sf::FloatRect(391, 199, 442, 362).contains(mouse))
            for (auto &s : water.slots)
                if (s.y >= 199 && s.y < 558) {
                    float score = std::abs(mouse.y - s.y) + std::abs(mouse.x - s.x - 12) * .22f;
                    if (score < best) {
                        best = score;
                        target = &s;
                    }
                }
        if (target) {
            line({target->x, target->y}, {827, target->y}, teal, 3);
            text(target->child < 0 ? "УРОВЕНЬ ПРОГРАММЫ" : "ВНУТРИ ЦИКЛА", 400, 576, 11, teal);
        }
        if (!released) {
            rounded(mouse.x + 12, mouse.y + 12, 285, 32, 4, sf::Color(42, 68, 81), paper);
            text(water::opCode(water.dragBlock.op), mouse.x + 20, mouse.y + 19, 12, paper);
        } else {
            bool success = false;
            float delta =
                std::abs(mouse.x - water.dragOrigin.x) + std::abs(mouse.y - water.dragOrigin.y);
            if (target && editable) {
                if (water.dragTop < 0)
                    success = level.insert(target->top, target->child, water.dragBlock);
                else if (delta > 8)
                    success =
                        level.moveBlock(water.dragTop, water.dragChild, target->top, target->child);
            } else if (water.dragTop < 0 && delta < 8 && editable)
                success = level.insert(int(level.program().size()), -1, water.dragBlock);
            if (success) {
                water.previewMode = false;
                saveWater();
            }
            water.dragging = false;
        }
    }
    text("КОЛЕСО — ПРОКРУТКА  /  СКОБКА } ЗАКРЫВАЕТ ЦИКЛ", 399, 597, 10, dim);
    bool erase = button(395, 621, 205, 36, "Удалить выбранный"),
         clear = button(611, 621, 214, 36, "Очистить программу");
    if (editable && erase && water.selectedTop >= 0) {
        level.remove(water.selectedTop, water.selectedChild);
        water.previewMode = false;
        water.selectedTop = water.selectedChild = -1;
        saveWater();
    }
    if (editable && clear) {
        level.clear();
        water.previewMode = false;
        saveWater();
    }
    waterCamera(856, 214, 47);
    const char *dirs[] = {"СЕВЕР ↑", "ВОСТОК →", "ЮГ ↓", "ЗАПАД ←"};
    text(std::string(1, char('A' + view.robot().x)) + std::to_string(view.robot().y + 1) + " · " +
             dirs[view.direction()],
         855, 465, 16, teal);
    text(view.carrying() ? "КАРТРИДЖ В ЗАХВАТЕ" : "ЗАХВАТ ПУСТ", 855, 496, 12, gold);
    if (view.iterationCount() > 0)
        text("ПОВТОР " + std::to_string(view.iteration()) + " / " +
                 std::to_string(view.iterationCount()),
             855, 522, 12, teal);
    wrapped(view.log(), 855, 544, 335, 13, paper);
    if (button(70, 570, 300, 38, "Камера · крупный план"))
        panel = "waterCamera";
    if (button(70, 620, 300, 38, "Помощь со схемой проходов"))
        panel = "waterHelp";
    if (!busy) {
        bool check = button(855, 620, 157, 40, "Проверить"),
             apply = button(1025, 620, 171, 40, "Запустить");
        // При проверке показываем шаги без применения. Отдельная команда запуска разрешает менять состояние.
        if (editable && check)
            waterRobotRun(false);
        if (editable && apply)
            waterRobotRun(true);
    } else if (button(855, 620, 340, 40, water.paused ? "Продолжить выполнение" : "Приостановить"))
        water.paused = !water.paused;
}
// Для манипулятора используется свой список команд. Проверка и реальное выполнение могут показывать разные положения захвата.
void Game::waterArm() {
    auto &level = water.state.robot;
    auto &view = water.previewMode ? water.preview : level;
    bool editable = !water.running && level.mission() == water::Mission::AtDock;
    frame("R-02 / МАНИПУЛЯТОР",
          "Выровнять груз → опустить → отпустить → проверить контакт. Блоки можно переставлять.");
    for (int i = 0; i < 4; ++i) {
        auto op = water::ArmOp(i);
        float y = 220 + i * 65.f;
        bool hover = sf::FloatRect(75, y, 335, 49).contains(mouse);
        rounded(75, y, 335, 49, 4, sf::Color(32, 57, 67), hover ? paper : teal);
        text(water::armCode(op), 88, y + 13, 15, paper);
        if (hover) {
            tooltip = water::armHelp(op);
            if (clicked && editable) {
                water.armDragging = true;
                water.armBlock = op;
                water.armSource = -1;
                water.dragOrigin = mouse;
            }
        }
    }
    rounded(440, 195, 425, 370, 8, ink, dim);
    const auto list = level.armProgram();
    float y = 216.f;
    for (int i = 0; i < int(list.size()); ++i) {
        rounded(455, y, 393, 42, 4,
                i == view.armPC() - 1 ? sf::Color(113, 86, 43) : sf::Color(38, 62, 74),
                i == water.selectedTop ? paper : dim);
        text(water::armCode(list[i]), 468, y + 12, 15, paper);
        if (sf::FloatRect(455, y, 393, 42).contains(mouse)) {
            tooltip = water::armHelp(list[i]);
            if (clicked && editable) {
                water.selectedTop = i;
                water.armDragging = true;
                water.armSource = i;
                water.armBlock = list[i];
                water.dragOrigin = mouse;
            }
        }
        y += 53;
    }
    if (list.empty())
        wrapped("Перетащите команды в порядке выполнения.", 480, 295, 335, 21, dim);
    // Перетаскивание команд захвата обрабатываем отдельно от маршрута по клеткам.
    if (water.armDragging) {
        int index = std::clamp(int(std::round((mouse.y - 213) / 53)), 0, int(list.size()));
        bool inside = sf::FloatRect(442, 198, 420, 360).contains(mouse);
        if (inside)
            line({452, 213 + index * 53.f}, {848, 213 + index * 53.f}, teal, 3);
        if (!released) {
            rounded(mouse.x + 10, mouse.y + 10, 340, 35, 4, sf::Color(38, 62, 74), paper);
            text(water::armCode(water.armBlock), mouse.x + 18, mouse.y + 18, 14, paper);

} else {
            float delta =
                std::abs(mouse.x - water.dragOrigin.x) + std::abs(mouse.y - water.dragOrigin.y);
            if (editable && (inside || (water.armSource < 0 && delta < 8))) {
                auto a = list;
                if (!inside)
                    index = int(a.size());
                if (water.armSource >= 0) {
                    a.erase(a.begin() + water.armSource);
                    if (index > water.armSource)
                        --index;
                }
                if (a.size() < 6) {
                    a.insert(a.begin() + index, water.armBlock);
                    level.clearArm();
                    for (auto op : a)
                        level.appendArm(op);
                    water.previewMode = false;
                    saveWater();
                }
            }
            water.armDragging = false;
        }
    }
    int armState = view.mission() == water::Mission::Delivered ? 5 :
                   view.released() ? 4 : view.lowered() ? 3 : view.aligned() ? 2 : 1;
    imageState(water.dockStates,armState,2,3,890,220,315,270);
    const char *stages[]={"Подготовка кассеты","Кассета открыта","Груз выровнен","Груз опущен","Захват открыт","Контакт проверен"};
    wrapped(stages[armState],905,475,285,20,teal);
    wrapped(view.log(), 910, 550, 275, 15, paper);
    bool remove = button(455, 590, 190, 40, "Удалить блок"),
         clear = button(655, 590, 190, 40, "Очистить");
    if (editable && remove && water.selectedTop >= 0) {
        level.removeArm(water.selectedTop);
        water.previewMode = false;
        water.selectedTop = -1;
        saveWater();
    }
    if (editable && clear) {
        level.clearArm();
        water.previewMode = false;
        saveWater();
    }
    bool check = button(75, 600, 155, 44, "Проверить"),
         apply = button(242, 600, 168, 44, "Запустить");
    // При проверке выполняем команды на копии робота, чтобы не менять положение захвата.
    if (editable && (check || apply)) {
        water.previewMode = check;
        water.preview = level;
        auto &r = check ? water.preview : level;
        water.armMode = true;
        water.stepClock = 0;
        water.paused = false;
        if (r.beginArm())
            water.running = true;
        else {
            notify(r.log());
            if (apply) {
                water.state.error();
                saveWater();
            }
        }
    }
    if (level.mission() == water::Mission::Delivered &&
        button(905, 625, 290, 40, "Вернуться к кассете")) {
        water.previewMode = false;
        panel = "waterDock";
    }
}
// Разворачиваем дерево в строки с отступами. Путь каждой строки связывает её с исходным блоком.
void Game::waterPumpRows(std::vector<Block> &list, std::vector<int> path, int depth, float &y) {
    bool editable = !water.pumpRunning && !water.state.waterOn;
    for (int i = 0; i < int(list.size()); ++i) {
        auto p = path;
        p.push_back(i);
        auto &b = list[i];
        float x = 420 + depth * 20.f;
        dropSlots.push_back({path, i, x, y - 3});
        bool active = water.pumpStep > 0 && water.pumpStep <= water.pumpResult.steps.size() &&
                      water.pumpResult.steps[water.pumpStep - 1].path == p;
        rounded(x, y, 760 - x, 32, 4,
                active                 ? sf::Color(115, 90, 43)
                : b.op == Op::Loop     ? sf::Color(60, 65, 104)
                : b.op == Op::IfModule ? sf::Color(99, 70, 42)
                                       : sf::Color(34, 68, 73),
                editor.selected == p ? paper : sf::Color(77, 99, 108));
        text(pumpCode(b.op, b.count), x + 9, y + 7, 12, paper);
        if (y >= 200 && y < 532 && sf::FloatRect(x, y, 760 - x, 32).contains(mouse)) {
            tooltip = pumpHelp(b.op);
            if (clicked && editable) {
                editor.selected = p;
                dragging = true;
                dragBlock = b;
                dragSource = p;
                dragOrigin = mouse;
            }
        }
        if (b.op == Op::Loop && y >= 200 && y < 532) {
            bool minus = button(765, y, 31, 30, "−"), plus = button(803, y, 31, 30, "+");
            if (editable && (minus || plus)) {
                b.count = std::clamp(b.count + (plus ? 1 : -1), 1, 6);
                saveWater();
            }
        }
        y += 40;
        if (b.op == Op::Loop || b.op == Op::IfModule) {
            float start = y;
            waterPumpRows(b.children, p, depth + 1, y);
            line({x + 7, start}, {x + 7, y}, teal, 2);
            text("}", x + 7, y, 18, dim);
            y += 29;
        }
    }
    dropSlots.push_back({path, int(list.size()), 420 + depth * 20.f, y - 3});
}
void Game::waterPumpEditor() {
    bool editable = !water.pumpRunning && !water.state.waterOn;
    frame("ТЕРМИНАЛ НАСОСНОЙ СТАНЦИИ",
          water.pumpApply && water.pumpRunning
              ? "ПРИМЕНЕНИЕ К ОБОРУДОВАНИЮ / дождитесь завершения"
              : "Проверка безопасна. Ошибка при запуске: −20% стабильности.");
    std::vector<Op> palette{Op::IfModule, Op::Loop, Op::Spin, Op::Vent, Op::Connect};
    for (int i = 0; i < int(palette.size()); ++i) {
        float y = 210 + i * 61.f;
        auto op = palette[i];
        bool hover = sf::FloatRect(70, y, 325, 49).contains(mouse);
        rounded(70, y, 325, 49, 4, sf::Color(33, 54, 63), hover ? paper : dim);
        text(pumpCode(op), 83, y + 10, 15, paper);
        if (hover) {
            tooltip = pumpHelp(op);
            if (clicked && editable) {
                dragging = true;
                dragBlock = {op, op == Op::Loop ? 3 : 1, {}};
                dragSource.clear();
                dragOrigin = mouse;
            }
        }
    }
    rounded(414, 198, 427, 367, 6, ink, dim);
    dropSlots.clear();
    clip(canvas, {415, 199, 424, 363});
    float y = 208.f - float(editor.scroll);
    waterPumpRows(editor.roots, {}, 0, y);
    canvas.setView(canvas.getDefaultView());
    if (editor.roots.empty())
        wrapped(

"Перетащите условие и команды. Отступ и } показывают, какие действия находятся внутри.",
            450, 295, 345, 20, dim);
    // Плавающая копия блока следует за курсором. Изменение дерева происходит после выбора места вставки.
    if (dragging) {
        const DropSlot *target = nullptr;
        float best = 1e9f;
        if (sf::FloatRect(415, 199, 424, 363).contains(mouse))
            for (auto &s : dropSlots)
                if (s.y >= 199 && s.y < 560) {
                    float score = std::abs(mouse.y - s.y) + std::abs(mouse.x - s.x - 15) * .22f;
                    if (score < best) {
                        best = score;
                        target = &s;
                    }
                }
        if (target) {
            line({target->x, target->y}, {832, target->y}, teal, 3);
            text(target->parent.empty() ? "УРОВЕНЬ ПРОГРАММЫ" : "ВНУТРИ ТЕЛА FOR / IF", 420, 577,
                 10, teal);
        }
        if (!released) {
            rounded(mouse.x + 12, mouse.y + 12, 305, 32, 4, sf::Color(42, 68, 80), paper);
            text(pumpCode(dragBlock.op, dragBlock.count), mouse.x + 20, mouse.y + 19, 13, paper);
        } else {
            bool changed = false;
            float delta = std::abs(mouse.x - dragOrigin.x) + std::abs(mouse.y - dragOrigin.y);
            if (editable && target && (dragSource.empty() || delta > 8))
                changed = editor.drop(dragBlock, dragSource, target->parent, target->index);
            else if (editable && dragSource.empty() && delta < 8) {
                editor.selected.clear();
                editor.add(dragBlock.op);
                if (dragBlock.op == Op::Loop)
                    editor.roots.back().count = 3;
                changed = true;
            }
            dragging = false;
            if (changed) {
                water.pumpResult = {};
                water.pumpStep = 0;
                saveWater();
            }
        }
    }
    bool erase = button(420, 620, 195, 38, "Удалить блок"),
         clear = button(630, 620, 205, 38, "Очистить");
    if (editable && erase) {
        editor.erase();
        saveWater();
    }
    if (editable && clear) {
        editor = {};
        saveWater();
    }
    text("ГОТОВНОСТЬ КОНТУРА", 870, 202, 15, teal);
    text(water.state.filterReady() ? "ФИЛЬТРЫ: ГОТОВЫ" : "ФИЛЬТРЫ: НЕ ГОТОВЫ", 870, 245, 12, paper);
    text(water.state.installed ? "КАРТРИДЖ: НА СВЯЗИ" : "КАРТРИДЖ: НЕТ СВЯЗИ", 870, 272, 12, paper);
    text(water.state.routed() ? "МАГИСТРАЛЬ: ГОТОВА" : "МАГИСТРАЛЬ: ПЕРЕКРЫТА", 870, 299, 12,
         paper);
    const water::PumpStep *s = water.pumpStep > 0 && water.pumpStep <= water.pumpResult.steps.size()

? &water.pumpResult.steps[water.pumpStep - 1]
                                   : nullptr;
    for (int i = 0; i < 3; ++i) {
        float x = 900 + i * 98.f;
        circle(x, 375, 25, s && s->pumps[i] ? teal : sf::Color(47, 64, 67));
        text(std::to_string(i + 1), x - 5, 365, 17, paper);
    }
    text("ГЛАВНЫЙ КЛАПАН: " + std::to_string(s ? s->valve : 0) + " / 3", 870, 430, 13, teal);
    wrapped(
        s ? s->message
          : "Сверьтесь с запиской на пюпитре. Сначала три насоса, затем три шага клапана, после — подача в город.",
        870, 470, 315, 19, paper);
    if (button(70, 600, 325, 44, "Записка инженера о пуске"))
        panel = "waterManual";
    bool check = button(866, 620, 157, 40, "Проверить"),
         apply = button(1034, 620, 163, 40, "Запустить");
    if (editable && check)
        waterPumpRun(false);
    if (editable && apply)
        waterPumpRun(true);
}

} 
