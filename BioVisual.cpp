// Рисование третьей главы: фон, предметы, подсветки, интерфейс и визуальная реакция механизмов.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <SFML/OpenGL.hpp>
#include <cmath>
namespace ooc {
namespace {
const sf::Color paper(237, 232, 218), dim(151, 164, 163), teal(102, 193, 177), red(204, 64, 55),
    gold(220, 169, 100), ink(8, 17, 20);
void quad(Point3 a, Point3 b, Point3 c, Point3 d) {
    glBegin(GL_QUADS);
    glTexCoord2f(0, 1);
    glVertex3f(a.x, a.y, a.z);
    glTexCoord2f(1, 1);
    glVertex3f(b.x, b.y, b.z);
    glTexCoord2f(1, 0);
    glVertex3f(c.x, c.y, c.z);
    glTexCoord2f(0, 0);
    glVertex3f(d.x, d.y, d.z);
    glEnd();
}
std::string code(Op op, int count, bool robot) {
    if (robot) {
        switch (op) {
        case Op::Loop:
            return "for (int i=0; i<" + std::to_string(count) + "; ++i) {";
        case Op::Spin:
            return "move();";
        case Op::LightsOff:
            return "turnLeft();";
        case Op::CoolingOn:
            return "turnRight();";
        case Op::IfModule:
            return "if (pathClear()) move();";
        default:
            return "?";
        }
    }
    switch (op) {
    case Op::IfModule:
        return "if (ready()) {";
    case Op::Loop:
        return "for (int i=0; i<" + std::to_string(count) + "; ++i) {";
    case Op::Diagnose:
        return "diagnoseFan(i);";
    case Op::Activate:
        return "startFan(i);";
    case Op::Seal:
        return "startExhaust();";
    case Op::Vent:
        return "equalizeStep();";
    case Op::IfCool:
        return "if (pressureOK()) {";
    case Op::Connect:
        return "supplyCityAir();";
    default:
        return "?";
    }
}
std::string help(Op op, bool robot) {
    if (op == Op::Loop)
        return "Повторить вложенные команды N раз. + и − меняют число повторений. После } команда находится вне цикла.";
    if (robot) {
        if (op == Op::IfModule)
            return "Если впереди свободно — один шаг. При препятствии робот остаётся на месте.";
        if (op == Op::Spin)
            return "Один шаг в направлении робота. Столкновение останавливает программу.";
        return "Повернуть на 90 градусов. Позиция робота не меняется.";
    }
    switch (op) {
    case Op::IfModule:
        return "Проверить готовность датчика, механизма или фильтра. Команды внутри выполняются только при готовом контуре.";
    case Op::Diagnose:
        return "Проверить вентилятор с номером i. Используйте цикл из трёх повторений.";
    case Op::Activate:
        return "Запустить вентилятор i после его диагностики.";
    case Op::Seal:
        return "Включить вытяжку после подготовки фильтра и вентиляции.";
    case Op::Vent:
        return "Один шаг выравнивания давления. После включения вытяжки нужны ровно три шага.";
    case Op::IfCool:
        return "Выполнить вложенные команды, только если давление находится в рабочем диапазоне.";
    case Op::Connect:
        return "Открыть городскую линию после вытяжки и выравнивания давления.";
    default:
        return "";
    }
}
bool container(Op op, bool robot) {
    return op == Op::Loop || (!robot && (op == Op::IfModule || op == Op::IfCool));
}
} 
void Game::bioCard() {
    box(0, 0, 1280, 800, sf::Color(3, 3, 5));
    centered("ГЛАВА 03", 206, 16, red);
    line({573, 257}, {707, 257}, red, 2);
    centered("ВТОРОЕ", 292, 73, paper);
    centered("ДЫХАНИЕ", 374, 73, red);
    centered("Б И О С Ф Е Р А", 498, 15, dim);
    box(521, 574, 238, 2, sf::Color(52, 34, 35));
    box(521, 574, 238 * std::clamp(intro / 3.4f, 0.f, 1.f), 2, red);
    centered("ПРОБЕЛ — ПРОПУСТИТЬ", 736, 10, dim);
}
// Собираем изображение комнаты по текущему состоянию оборудования и положению камеры.
void Game::bioScene() {
    if (bio.state.city) {
        bioFinale();
        return;
    }
    canvas.setActive(true);
    glViewport(0, 0, 1280, 800);
    glClearColor(.03f, .05f, .04f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double top = .08 * std::tan(54. * 3.14159265 / 360);
    glFrustum(-top * 1.6, top * 1.6, -top, top, .08, 40);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(-camera.pitch * 180 / 3.14159265f, 1, 0, 0);
    glRotatef(camera.yaw * 180 / 3.14159265f, 0, 1, 0);
    glTranslatef(-camera.x, -camera.y, -camera.z);
    roomExposure = 1;
    roomArchitecture();
    glDisable(GL_TEXTURE_2D);
    glColor3f(.27f, .32f, .29f);
    quad({-6, .006f, 0}, {6, .006f, 0}, {6, .006f, 8}, {-6, .006f, 8});
    glColor3f(.17f, .24f, .22f);
    glBegin(GL_LINES);
    for (int tile = 0; tile < 13; ++tile) {
        float x = -6 + float(tile);
        glVertex3f(x, .008f, 0);
        glVertex3f(x, .008f, 8);
    }
    for (int tile = 0; tile < 9; ++tile) {
        glVertex3f(-6, .008f, float(tile));
        glVertex3f(6, .008f, float(tile));
    }
    glEnd();
    glEnable(GL_TEXTURE_2D);
    sf::Texture::bind(&bio.rooms[bio.state.room]);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glColor3f(1, 1, 1);
    quad({-6, 0, 0}, {6, 0, 0}, {6, 4.5f, 0}, {-6, 4.5f, 0});
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    int next = bioHintTarget();
    auto p = bioPoint(next);
    float pulse = .35f + .65f * (.5f + .5f * std::sin(bio.clock * 3.4f));
    for (int i = 0; i < 8; ++i) {
        float r = .12f + i * .034f;
        glColor4f(1, .67f, .27f, .08f * pulse);
        quad({p.x - r, p.y - r, .18f}, {p.x + r, p.y - r, .18f}, {p.x + r, p.y + r, .18f},
             {p.x - r, p.y + r, .18f});
    }
    if (bio.state.room == 0 && (!bio.state.sensorReady() || !bio.sensorDoorClosed)) {
        for (int i = 0; i < 18; ++i) {
            float age = std::fmod(bio.clock * .5f + i * .21f, 3.f),
                  x = -.5f + std::sin(i * 2.1f + age) * (.2f + age * .08f), y = 1.5f + age * .55f,
                  r = .2f + age * .10f;
            glBegin(GL_TRIANGLE_FAN);
            glColor4f(.8f, .92f, .89f, (1 - age / 3) * .16f);
            glVertex3f(x, y, .3f);
            glColor4f(.8f, .92f, .89f, 0);
            for (int k = 0; k <= 20; ++k) {
                float a = k * 6.2831853f / 20;
                glVertex3f(x + std::cos(a) * r, y + std::sin(a) * r, .3f);
            }
            glEnd();
        }
    }
    if (bio.state.room == 1) {
        if (!bio.state.isolated && !bio.state.panelCleared) {
            glLineWidth(2);
            glBegin(GL_LINES);
            for (int i = 0; i < 35; ++i) {
                float a = i * 2.4f, age = std::fmod(bio.clock + i * .019f, .85f);
                glColor4f(1, .65f, .18f, 1 - age / .85f);
                float x = -.3f + std::cos(a) * age * .55f,
                      y = .9f + std::sin(a) * age * .5f - age * age * .3f;
                glVertex3f(x, y, .2f);
                glVertex3f(x - .08f * std::cos(a), y - .08f * std::sin(a), .2f);
            }
            glEnd();
            glLineWidth(1);
        }
        if (bio.state.ventilating || (bio.running && bio.apply)) {
            int fans = bio.state.ventilating ? 3
                       : bio.step ? int(std::count(bio.result.steps[bio.step - 1].fans.begin(),
                                                   bio.result.steps[bio.step - 1].fans.end(), true))
                                  : 0;
            for (int i = 0; i < fans; ++i) {

}
        }
    }
    glEnable(GL_TEXTURE_2D);
    sf::Texture::bind(&water.robot);
    glColor4f(1, 1, 1, 1);
    float rx = camera.x + 1.0f, rz = std::max(.45f, camera.z - 3.0f);
    float sx = std::cos(camera.yaw) * .48f, sz = std::sin(camera.yaw) * .48f;
    quad({rx - sx, .02f, rz - sz}, {rx + sx, .02f, rz + sz}, {rx + sx, .75f, rz + sz},
         {rx - sx, .75f, rz - sz});
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    sf::Texture::bind(nullptr);
    canvas.resetGLStates();
    gradient(0, 0, 1280, 150, sf::Color(0, 0, 0, 110), sf::Color::Transparent);
    gradient(0, 680, 1280, 120, sf::Color::Transparent, sf::Color(0, 0, 0, 100));
    // Пока двери лифта открываются, положение створок зависит от прошедшего времени.
    if (bio.opening < 3.4f) {
        float q = std::clamp((bio.opening - .5f) / 2.5f, 0.f, 1.f);
        imageAsset(water.liftOpen, 0, 0, 1280, 800,
                   sf::Color(255, 255, 255, sf::Uint8(255 * (1 - q))));
        float width = 640 * (1 - q);
        sf::Sprite door(water.liftClosed);
        door.setScale(1280.f / water.liftClosed.getSize().x, 800.f / water.liftClosed.getSize().y);
        sf::View old = canvas.getView();
        if (width > 0) {
            sf::View left(sf::FloatRect(0, 0, width, 800));
            left.setViewport({0, 0, width / 1280, 1});
            canvas.setView(left);
            canvas.draw(door);
            sf::View right(sf::FloatRect(1280 - width, 0, width, 800));
            right.setViewport({1 - width / 1280, 0, width / 1280, 1});
            canvas.setView(right);
            canvas.draw(door);
            canvas.setView(old);
        }
        if (q < .6f)
            centered("СЕКТОР 03 · БИОСФЕРА", 50, 18, paper);
    }
}
// Поверх сцены выводим состояние главы и доступные действия. Открытая панель меняет доступность элементов.
void Game::bioHud() {
    if (bio.state.city)
        return;
    text("ГЛАВА 03", 32, 27, 11, red);
    text("ВТОРОЕ ДЫХАНИЕ", 32, 48, 23, paper);
    text(bio.state.room == 0   ? "ОРАНЖЕРЕЯ"
         : bio.state.room == 1 ? "ВЕНТИЛЯЦИОННАЯ"
                               : "ПУЛЬТ ОЧИСТКИ",

32, 78, 11, dim);
    rounded(1040, 25, 207, 59, 5, sf::Color(0, 0, 0, 125));
    text("СТАБИЛЬНОСТЬ", 1055, 40, 10, paper);
    text(std::to_string(bio.state.stability) + "%", 1173, 38, 21, teal);
    if (panel.empty()) {
        if (bio.state.room == 0 && !bio.state.note) drawItemGlow(bioPoint(0));
        if (bio.state.room == 0 && !bio.state.probe) drawItemGlow(bioPoint(2));
        if (false ) {
        rounded(25, 102, 670, 65, 5, sf::Color(0, 0, 0, 125));
        text("СЕЙЧАС", 40, 113, 9, teal);
        wrapped(bioObjective(), 40, 134, 640, 17, paper);
        }
        int hint = bio.state.room == 0   ? (!bio.state.note                                ? 0
                                            : !bio.state.probe && (!bio.state.sensorReady() || !bio.sensorDoorClosed) ? 2
                                            : (!bio.state.sensorReady() || !bio.sensorDoorClosed)                     ? 1
                                                                                           : 3)
                   : bio.state.room == 1 ? (!bio.state.isolated       ? 4
                                            : !bio.state.panelCleared ? 5
                                            : !bio.state.ventilating  ? 6
                                                                      : 3)

: (!bio.state.manual          ? 0
                                            : !bio.state.filterReady() ? 7
                                                                       : 6);
        if (false ) {
            auto p = bioPoint(hint);
            float dx = p.x - camera.x, dy = p.y - camera.y, dz = p.z - camera.z;
            float forward = std::sin(camera.yaw) * dx - std::cos(camera.yaw) * dz;
            float depth = dy * std::sin(camera.pitch) + forward * std::cos(camera.pitch);
            if (depth > .2f) {
                float side = std::cos(camera.yaw) * dx + std::sin(camera.yaw) * dz,
                      vertical = dy * std::cos(camera.pitch) - forward * std::sin(camera.pitch);
                float sx = 640 + side / depth * 785, sy = 400 - vertical / depth * 785;
                if (sx > 45 && sx < 1235 && sy > 190 && sy < 590) {
                    float pulse = .5f + .5f * std::sin(bio.clock * 2.4f);
                    sf::CircleShape ring(14 + 4 * pulse, 48);
                    ring.setOrigin(14 + 4 * pulse, 14 + 4 * pulse);
                    ring.setPosition(sx, sy);
                    ring.setFillColor(sf::Color(222, 170, 76, 35));
                    ring.setOutlineThickness(2);
                    ring.setOutlineColor(sf::Color(240, 196, 118, 220));
                    canvas.draw(ring);
                    float lx = std::clamp(sx - 145, 35.f, 945.f);
                    rounded(lx, sy + 26, 300, 34, 4, sf::Color(0, 0, 0, 145));
                    text(bioName(hint), lx + 11, sy + 34, 14, gold);
                }
            }
        }
        int target = bioTarget();
        circle(640, 400, 2, target >= 0 ? paper : dim);
        if (target >= 0) {
            rounded(410, 447, 480, 48, 5, sf::Color(0, 0, 0, 130));
            text("E", 427, 460, 16, gold);
            text(bioName(target), 461, 460, 16, paper);
        }
        drawHeroThought();
        if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0) {
            rounded(810, 102, 437, 112, 5, sf::Color(0, 0, 0, 125));
            text("ДЕЙСТВИЕ", 828, 113, 9, teal);
            wrapped(notification, 828, 134, 400, 16, paper);
        }
        if (iconButton(0, 1007, 718, "I", "Инвентарь"))
            panel = "bioInventory";
        if (iconButton(1, 1069, 718, "J", "Журнал и записи"))
            panel = "bioJournal";
        if (false )
            panel = "bioControls";
        if (iconButton(3, 1193, 718, "F5", "Сохранить третью главу"))
            saveBio();
        text("WASD  ДВИЖЕНИЕ    МЫШЬ  ОСМОТР    E  ДЕЙСТВИЕ    TAB  КУРСОР", 32, 759, 10, dim);
    }
    if (bio.radio.active && !bio.radio.subtitle().empty()) {
        rounded(166, 620, 948, 82, 5, sf::Color(0, 0, 0, 130));
        text("РАДИО · ГОРОДСКАЯ СЛУЖБА", 186, 630, 10, dim);
        wrapped(bio.radio.subtitle(), 186, 650, 905, 18, paper);
    }
}
// Собираем изображение документа с текстом на отдельной поверхности для показа крупным планом.
void Game::bioNote(bool pump) {
    bio.note.create(1120, 700);
    bio.note.clear();
    sf::Sprite book(notebookTexture);
    book.setScale(1120.f / notebookTexture.getSize().x, 700.f / notebookTexture.getSize().y);
    bio.note.draw(book);
    // Размещаем строки в координатах страницы, чтобы надписи совпадали с изображением бумаги.
    auto write = [&](const std::string &s, float x, float y, unsigned size,
                     sf::Color c = sf::Color(65, 55, 43)) {
        sf::Text t(safeText(s), handFont.getInfo().family.empty() ? font : handFont, size);
        t.setPosition(x, y);
        t.setFillColor(c);
        t.setRotation(-1.2f);
        bio.note.draw(t);
    };
    write(pump ? "Подача воздуха в город" : "Снова туман в оранжерее", 140, 125, 28);
    std::vector<std::string> left =

        pump ? std::vector<std::string>{"На втором манометре — перегрузка.",
                                        "Не трогать хорошие кассеты!",
                                        "1. Остановить участок № 2.",
                                        "2. Достать грязную кассету.",

                                        "3. Поставить чистую и закрыть.",
                                        "Вытяжку включать первой.",
                                        "Давление: ровно 3 коротких шага.",
                                        "Городскую линию — только потом."}
             : std::vector<std::string>{
                   "Вентиляция не принимает показания.",  "На датчике конденсат, контакты сырые.",
                   "Сначала перекрыть распылитель!",      "Открыть кожух, просушить контакты,",
                   "поставить сменный элемент из шкафа.", "У вентилятора сорвало панель.",

"Привод обесточить рубильником.",      "В канал пустить R-02 с пульта."};
    for (int i = 0; i < int(left.size()); ++i)
        write(left[i], 140, 190 + i * 43.f, 20,
              i == 2 || i == 6 ? sf::Color(143, 61, 49) : sf::Color(65, 55, 43));
    write(pump ? "Черновик оператора" : "После освобождения лопастей", 603, 125, 25);
    std::vector<std::string> right =
        pump ? std::vector<std::string>{"if (ready()) {",
                                        "  startExhaust();",
                                        "  for (int i=0; i<3; ++i) {",
                                        "    equalizeStep();",
                                        "  }",
                                        "  if (pressureOK()) {",
                                        "    supplyCityAir();",
                                        "  }",
                                        "}"}
             : std::vector<std::string>{"if (ready()) {",
                                        "  for (int i=0; i<3; ++i) {",
                                        "    diagnoseFan(i);",
                                        "    startFan(i);",
                                        "  }",
                                        "}",
                                        "R-02: вперёд 4, налево, вперёд 2.",
                                        "У фиксатора: выровнять, опустить,",
                                        "отпустить захват, проверить."};
    for (int i = 0; i < int(right.size()); ++i)
        write(right[i], 604, 190 + i * 36.f, 19);
    write("Проверить. Потом запускать!", 604, 555, 23, sf::Color(143, 61, 49));
    write("Лебедева. Смена 03.", 145, 596, 20);
    bio.note.display();
}
// Разворачиваем дерево в строки с отступами. Путь каждой строки связывает её с исходным блоком.
void Game::bioRows(std::vector<Block> &a, std::vector<int> path, int depth, float &y) {
    bool robot = panel == "bioRobot", editable = !bio.running && !bio.robotRunning;
    for (int i = 0; i < int(a.size()); ++i) {
        auto p = path;
        p.push_back(i);
        auto &b = a[i];
        float x = 420 + depth * 20.f;
        dropSlots.push_back({path, i, x, y - 3});
        if (y > 170 && y < 575) {
            rounded(x, y, 414 - depth * 20.f, 33, 3,
                    editor.selected == p ? sf::Color(62, 86, 94) : sf::Color(33, 54, 63), teal);
            text(code(b.op, b.count, robot), x + 9, y + 8, 13, paper);
            if (sf::FloatRect(x, y, 330 - depth * 20.f, 33).contains(mouse)) {
                tooltip = help(b.op, robot);
                if (clicked && editable) {
                    editor.selected = p;
                    dragging = true;
                    dragBlock = b;
                    dragSource = p;
                    dragOrigin = mouse;
                }
            }
            if (b.op == Op::Loop) {
                bool minus = button(765, y, 31, 30, "−"), plus = button(803, y, 31, 30, "+");
                if (editable && (minus || plus))
                    b.count = std::clamp(b.count + (plus ? 1 : -1), 1, 6);
            }
        }
        y += 40;
        if (container(b.op, robot)) {
            float start = y;
            bioRows(b.children, p, depth + 1, y);
            line({x + 7, start}, {x + 7, y}, teal, 2);
            text("}", x + 7, y, 18, dim);
            y += 29;
        }
    }
    dropSlots.push_back({path, int(a.size()), 420 + depth * 20.f, y - 3});
}
// Связываем команды палитры с позициями вставки. Вложенность влияет на отступ и место переноса блока.
void Game::bioEditor() {
    bool robot = panel == "bioRobot", editable = !bio.running && !bio.robotRunning;
    frame(robot           ? "ПУЛЬТ R-02 / СЕРВИСНЫЙ КАНАЛ"
          : bio.mode == 0 ? "ВЕНТИЛЯЦИЯ / ПОСЛЕДОВАТЕЛЬНЫЙ ПУСК"
                          : "ОЧИСТКА / ГОРОДСКАЯ ЛИНИЯ",
          "Перетаскивайте мышью. Отступ и } показывают тело цикла. Проверка безопасна.");
    std::vector<Op> palette =
        robot ? std::vector<Op>{Op::Spin, Op::LightsOff, Op::CoolingOn, Op::IfModule, Op::Loop}
        : bio.mode == 0
            ? std::vector<Op>{Op::IfModule, Op::Loop, Op::Diagnose, Op::Activate}

: std::vector<Op>{Op::IfModule, Op::Loop, Op::Seal, Op::Vent, Op::IfCool, Op::Connect};
    for (int i = 0; i < int(palette.size()); ++i) {
        float y = 205 + i * 57.f;
        auto op = palette[i];
        bool hover = sf::FloatRect(70, y, 325, 46).contains(mouse);
        rounded(70, y, 325, 46, 4, sf::Color(33, 54, 63), hover ? paper : dim);
        text(code(op, 3, robot), 82, y + 13, 14, paper);
        if (hover) {
            tooltip = help(op, robot);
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
    sf::View view(sf::FloatRect(415, 199, 424, 363));
    view.setViewport({415 / 1280.f, 199 / 800.f, 424 / 1280.f, 363 / 800.f});
    canvas.setView(view);
    float rowY = 208.f - float(editor.scroll);
    bioRows(editor.roots, {}, 0, rowY);
    canvas.setView(canvas.getDefaultView());
    if (editor.roots.empty())
        wrapped("Перетащите команды сюда. У for и if есть отдельное тело для вложенных действий.",
                450, 290, 345, 20, dim);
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
            text(code(dragBlock.op, dragBlock.count, robot), mouse.x + 20, mouse.y + 19, 13, paper);
        } else {
            float delta = std::abs(mouse.x - dragOrigin.x) + std::abs(mouse.y - dragOrigin.y);
            if (editable && target && (dragSource.empty() || delta > 8))
                editor.drop(dragBlock, dragSource, target->parent, target->index);
            else if (editable && dragSource.empty() && delta < 8) {
                editor.selected.clear();
                editor.roots.push_back(dragBlock);
            }
            dragging = false;
        }
    }
    if (button(420, 620, 195, 38, "Удалить блок") && editable)
        editor.erase();
    if (button(630, 620, 205, 38, "Очистить") && editable)
        editor = {};
    if (button(70, 620, 325, 38, robot ? "Вернуться к каналу" : "Рукописная записка") && editable) {
        if (robot) {
            bio.state.route = editor.roots;
            panel = "bioChannel";
        } else {
            bioNote(bio.mode == 1);
            panel = "bioNote";
        }
    }
    if (robot) {
        const auto &s = bio.robotRunning && !bio.robotApply ? bio.preview : bio.state;
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 5; ++col) {
                float x = 870 + col * 63.f, y = 245 + row * 63.f;
                rounded(x, y, 59, 59, 3,
                        s.walkable(col, row) ? sf::Color(43, 65, 67) : sf::Color(93, 51, 42), dim);
                if (col == 4 && row == 0)
                    text("ЦЕЛЬ", x + 7, y + 22, 10, gold);
                text(std::string(1, char('A' + col)) + std::to_string(row + 1), x + 4, y + 3, 10,
                     dim);
            }
        imageAsset(water.robot, 871 + s.robotX * 63.f, 257 + s.robotY * 63.f, 58, 40);
        const char *dirs[] = {"СЕВЕР ↑", "ВОСТОК →", "ЮГ ↓", "ЗАПАД ←"};
        text(dirs[s.robotDir], 870, 455, 17, teal);
        wrapped(bio.robotLog, 870, 488, 313, 17, paper);
    } else {
        const bio::Snapshot *s = bio.step > 0 && bio.step <= bio.result.steps.size()
                                     ? &bio.result.steps[bio.step - 1]
                                     : nullptr;
        text("СОСТОЯНИЕ КОНТУРА", 870, 205, 15, teal);
        wrapped(bio.mode == 0 ? (bio.state.panelCleared ? "ПАНЕЛЬ УБРАНА / ДАТЧИК ГОТОВ"
                                                        : "СНАЧАЛА ОСВОБОДИТЕ ЛОПАСТИ")
                              : (bio.state.filterReady() ? "ФИЛЬТР № 2 ЗАМЕНЁН"

: "ФИЛЬТР № 2 ТРЕБУЕТ ЗАМЕНЫ"),
                870, 242, 310, 16, paper);
        if (bio.mode == 0)
            for (int i = 0; i < 3; ++i) {
                circle(909 + i * 98.f, 355, 25, s && s->fans[i] ? teal : sf::Color(47, 64, 67));
                text(std::to_string(i + 1), 904 + i * 98.f, 345, 17, paper);
            }
        else {
            text("ДАВЛЕНИЕ: " + std::to_string(s ? s->pressure : 0) + " / 3", 870, 343, 19, teal);
            text(s && s->exhaust ? "ВЫТЯЖКА: ВКЛЮЧЕНА" : "ВЫТЯЖКА: ОЖИДАНИЕ", 870, 382, 15, paper);
        }
        wrapped(s ? s->message

                  : "Начните с проверки готовности. Порядок действий записан в тетради инженера.",
                870, 435, 310, 18, paper);
    }
    bool check = button(866, 620, 157, 40, "Проверить"),
         apply = button(1034, 620, 163, 40, "Запустить");
    // При проверке показываем шаги без применения. Отдельная команда запуска разрешает менять состояние.
    if (editable && check)
        bioRun(false);
    if (editable && apply)
        bioRun(true);
}
void Game::networkRobotRows(std::vector<Block> &a, std::vector<int> path, int depth, float &y) {
    bool robot = true, editable = !net.robotRunning;
    for (int i = 0; i < int(a.size()); ++i) {
        auto p = path;
        p.push_back(i);
        auto &b = a[i];
        float x = 420 + depth * 20.f;
        dropSlots.push_back({path, i, x, y - 3});
        if (y > 170 && y < 575) {
            rounded(x, y, 414 - depth * 20.f, 33, 3,
                    (net.robotRunning && net.robotPC>0 && net.robotPC<=net.robotPaths.size() && net.robotPaths[net.robotPC-1]==p) ? sf::Color(115,90,38) : editor.selected == p ? sf::Color(62, 86, 94) : sf::Color(33, 54, 63), teal);
            text(code(b.op, b.count, robot), x + 9, y + 8, 13, paper);
            if (sf::FloatRect(x, y, 330 - depth * 20.f, 33).contains(mouse)) {
                tooltip = help(b.op, robot);
                if (clicked && editable) {
                    editor.selected = p;
                    dragging = true;
                    dragBlock = b;
                    dragSource = p;
                    dragOrigin = mouse;
                }
            }
            if (b.op == Op::Loop) {
                bool minus = button(765, y, 31, 30, "−"), plus = button(803, y, 31, 30, "+");
                if (editable && (minus || plus))
                    b.count = std::clamp(b.count + (plus ? 1 : -1), 1, 6);
            }
        }
        y += 40;
        if (container(b.op, robot)) {
            float start = y;
            networkRobotRows(b.children, p, depth + 1, y);
            line({x + 7, start}, {x + 7, y}, teal, 2);
            text("}", x + 7, y, 18, dim);
            y += 29;
        }
    }
    dropSlots.push_back({path, int(a.size()), 420 + depth * 20.f, y - 3});
}
void Game::networkRobotEditor() {
    bool robot = true, editable = !net.robotRunning;
    frame("R-02 / ПРОГРАММА МАРШРУТА", "Цель: соединитель E1. Старт A3, препятствие C2. Соберите программу из блоков.");
    std::vector<Op> palette={Op::Spin,Op::LightsOff,Op::CoolingOn,Op::IfModule,Op::Loop};
    for (int i = 0; i < int(palette.size()); ++i) {
        float y = 205 + i * 57.f;
        auto op = palette[i];
        bool hover = sf::FloatRect(70, y, 325, 46).contains(mouse);
        rounded(70, y, 325, 46, 4, sf::Color(33, 54, 63), hover ? paper : dim);
        text(code(op, 3, robot), 82, y + 13, 14, paper);
        if (hover) {
            tooltip = help(op, robot);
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
    sf::View view(sf::FloatRect(415, 199, 424, 363));
    view.setViewport({415 / 1280.f, 199 / 800.f, 424 / 1280.f, 363 / 800.f});
    canvas.setView(view);
    float rowY = 208.f - float(editor.scroll);
    networkRobotRows(editor.roots, {}, 0, rowY);
    canvas.setView(canvas.getDefaultView());
    if (editor.roots.empty())
        wrapped("Перетащите команды сюда. У for и if есть отдельное тело для вложенных действий.",
                450, 290, 345, 20, dim);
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
            text(code(dragBlock.op, dragBlock.count, robot), mouse.x + 20, mouse.y + 19, 13, paper);
        } else {
            float delta = std::abs(mouse.x - dragOrigin.x) + std::abs(mouse.y - dragOrigin.y);
            if (editable && target && (dragSource.empty() || delta > 8))
                editor.drop(dragBlock, dragSource, target->parent, target->index);
            else if (editable && dragSource.empty() && delta < 8) {
                editor.selected.clear();
                editor.roots.push_back(dragBlock);
            }
            dragging = false;
        }
    }
    if (button(420, 620, 195, 38, "Удалить блок") && editable)
        editor.erase();
    if (button(630, 620, 205, 38, "Очистить") && editable)
        editor = {};
    if (button(70,620,325,38,"Закрыть пульт") && editable) {net.robotProgram=editor.roots;panel.clear();}
    const auto &rs=net.robotPreviewMode?net.robotPreview:net.state;
    if(!net.robotRunning && net.state.robotX==4 && net.state.robotY==0 && !net.state.connector) {
        net.state.connector=true;saveNetwork();
        net.robotLog="R-02 уже у E1. Соединитель закреплён; перейдите к терминалу линий.";
    }
    text(net.robotPreviewMode?"ПРОВЕРКА: РЕАЛЬНЫЙ РОБОТ НЕ ПЕРЕМЕЩЁН":"РЕАЛЬНОЕ ПОЛОЖЕНИЕ R-02",870,247,9,teal);
    wrapped("ЦЕЛЬ: соединитель E1. Старт A3. Препятствие C2.",870,192,320,17,gold);
    for(int y=0;y<3;++y) for(int x=0;x<5;++x) {
        float px=870+x*63.f,py=270+y*63.f;
        rounded(px,py,59,59,4,!rs.walkable(x,y)?sf::Color(100,45,40):x==4&&y==0?sf::Color(88,95,35):sf::Color(35,65,67),x==4&&y==0?gold:dim);
        text(std::string(1,char('A'+x))+std::to_string(y+1),px+4,py+3,10,paper);
        if(x==4&&y==0){glow(px+30,py+30,28,sf::Color(245,210,90,45));text("ЦЕЛЬ",px+6,py+32,11,gold);}
        if(x==0&&y==2)text("СТАРТ",px+4,py+35,10,teal);
        if(!rs.walkable(x,y))text("×",px+22,py+25,18,paper);
    }
    imageAsset(water.robot,871+rs.robotX*63.f,283+rs.robotY*63.f,58,40);
    const char *dirs[]={"СЕВЕР ↑","ВОСТОК →","ЮГ ↓","ЗАПАД ←"};
    text(dirs[rs.robotDir],870,472,17,teal);
    wrapped(net.robotLog,870,510,315,16,paper);
    net.robotProgram=editor.roots;
    bool check = button(866, 620, 157, 40, "Проверить"),
         apply = button(1034, 620, 163, 40, "Запустить");
    if (editable && check)
        networkRobotRun(false);
    if (editable && apply)
        networkRobotRun(true);
}
// Имя открытой панели определяет, какое оборудование показать крупным планом и где обрабатывать щелчки.
void Game::bioModal() {
    if (bio.state.city || panel.empty())
        return;
    auto &s = bio.state;
    box(0, 0, 1280, 800, sf::Color(0, 0, 0, 105));
    if (panel == "bioTerminal" || panel == "bioRobot")
        bioEditor();
    else if (panel == "bioNote") {
        imageAsset(bio.note.getTexture(), 76, 45, 1120, 700);
    } else if (panel == "bioCabinet") {
        frame("ШКАФ БОТАНИКА", "Предметы можно взять нажатием на них. Шкаф доступен повторно.");
        imageState(bio.cabinetStates,(!s.probe && !s.sensorReady())?0:1,1,2,90,185,1090,450);
        const sf::FloatRect probe(480,320,330,160), kit(100,590,140,90);
        if (!s.probe && !s.sensorReady() && probe.contains(mouse)) {
            tooltip = "Взять сменный цилиндрический элемент датчика влажности.";
            if (clicked) { s.probe=true; notify("Сменный элемент в инвентаре. Установите его в датчик в центре комнаты."); saveBio(); }
        }
        if (!s.kitTaken) {
            repairKitArt(100,590,140,90);
            if (kit.contains(mouse)) {
                tooltip="Взять ремонтный модуль: +20% стабильности.";
                if (clicked) { s.kit=s.kitTaken=true; notify("Ремонтный модуль в инвентаре."); saveBio(); }
            }
        }
    // Крупный план датчика отражает уже снятые детали и доступные этапы ремонта.
    } else if (panel == "bioSensor") {
        frame("ДАТЧИК ВЛАЖНОСТИ", "Нажимайте на детали самого датчика. Следующая деталь подсвечена.");
        const int sensorFrame = s.sensorReady() ? (bio.sensorDoorClosed ? 5 : 4) :
            !s.sprayOff ? 0 : s.sensorStage == 0 ? 1 : s.sensorStage == 1 ? 2 : 3;
        const auto size = bio.sensorStates.getSize();
        const float cellW = size.x / 2.f * .60f, cellH = size.y / 3.f * .98f;
        const float scale = std::min(1100.f/cellW,500.f/cellH);
        const sf::FloatRect picture(90+(1100-cellW*scale)/2,185+(500-cellH*scale)/2,cellW*scale,cellH*scale);
        auto drawState = [&](int index, sf::Uint8 alpha) {
            imageRegion(bio.sensorStates,{float(index%2)/2+.25f/2,float(index/2)/3+.01f/3,.60f/2,.98f/3},
                        90,185,1100,500,sf::Color(255,255,255,alpha));
        };
        if (bio.sensorBlend < 1 && bio.sensorPreviousFrame >= 0) drawState(bio.sensorPreviousFrame,255);
        drawState(sensorFrame,bio.sensorPreviousFrame >= 0 ? sf::Uint8(255*bio.sensorBlend) : 255);
        const int action = !s.sprayOff ? 0 : s.sensorStage == 0 ? 1 : s.sensorStage == 1 ? 2 :
                           !s.sensorReady() ? 3 : !bio.sensorDoorClosed ? 4 : -1;
        const char *steps[]={"Перекройте распылитель: нажмите на красный вентиль слева.",
            "Откройте защитный кожух: нажмите на круглую ручку дверцы.",
            "Снимите старый элемент и просушите контакты: нажмите на клеммы справа.",
            "Вставьте сменный элемент: нажмите на пустое гнездо под шкалой.",
            "Закройте кожух: нажмите на открытую дверцу справа."};
        if (action >= 0) {
            const sf::FloatRect parts[]={{.16f,.61f,.19f,.25f},{.56f,.42f,.22f,.30f},
                {.51f,.45f,.19f,.22f},{.33f,.53f,.18f,.34f},{.78f,.12f,.20f,.78f}};
            const auto uv=parts[action];
            const sf::FloatRect hit(picture.left+uv.left*picture.width,picture.top+uv.top*picture.height,
                                   uv.width*picture.width,uv.height*picture.height);
            const bool hover=hit.contains(mouse);
            if (bio.sensorBlend >= 1) {
                const float pulse=.5f+.5f*std::sin(bio.clock*3);
                rounded(hit.left,hit.top,hit.width,hit.height,8,
                        sf::Color(90,220,170,sf::Uint8(5+9*pulse)),sf::Color(120,220,180,sf::Uint8(70+80*pulse)));
                if (hover) tooltip=steps[action];
            }
            text(action==3 && !s.probe ? "Сменный элемент нужно взять в шкафу ботаника справа." : steps[action],95,693,16,paper);
            if (clicked && hover && bio.sensorBlend >= 1) {
                const bool success = action == 4 || s.serviceSensor(action);
                if (success) {
                    bio.sensorPreviousFrame=sensorFrame;
                    bio.sensorBlend=0;
                    if (action==1 || action==3) bio.sensorDoorClosed=false;
                    if (action==4) {
                        bio.sensorDoorClosed=true;
                        notify("Датчик исправен. Пройдите в вентиляционную через дверь справа.");
                        think("Готово. Теперь в вентиляционную — дверь справа.");
                    }
                    atmosphere.effect(4,14);
                    saveBio();
                } else notify("Возьмите сменный элемент в шкафу ботаника и вернитесь к гнезду датчика.");
                clicked=false;
            }
        } else text("Влажность 58% · датчик исправен. Дальше — дверь справа, в вентиляционную.",95,693,16,teal);
    } else if (panel == "bioChannel" || panel == "bioRobotDone") {
        frame("R-02 / СЕРВИСНЫЙ КАНАЛ", "Управление манипулятором — нажатием на детали изображения.");
        const bool arrived=s.robotX==4 && s.robotY==0;
        int armFrame=s.panelCleared?3:s.robotLowered?2:s.robotAligned?1:0;
        imageState(bio.channelStates,armFrame,2,2,90,185,1100,440);
        auto size=bio.channelStates.getSize();
        const float cw=size.x/2.f,ch=size.y/2.f,scale=std::min(1100.f/cw,440.f/ch);
        const sf::FloatRect image(90+(1100-cw*scale)/2,185+(440-ch*scale)/2,cw*scale,ch*scale);
        if (!arrived) {
            text("Сначала доведите R-02 из A3 к фиксатору E1. Пульт маршрута — кнопка ниже.",95,646,16,paper);
            if (button(90,670,400,40,"Открыть пульт маршрута R-02")) {
                panel="bioRobot";editor={};editor.roots=s.route;
                bio.robotLog="Цель E1. Препятствие C2. Старт A3, направление восток.";
            }
        } else if (!s.panelCleared) {
            const int action=!s.robotAligned?0:!s.robotLowered?1:2;
            const char *steps[]={"Выпрямите манипулятор: нажмите на сложенную руку робота.",
                "Подведите захват к фиксатору: нажмите на наконечник руки.",
                "Освободите фиксатор: нажмите на защёлку вверху справа."};
            const sf::FloatRect uv[]={{.23f,.30f,.18f,.32f},{.54f,.31f,.15f,.24f},{.73f,.12f,.13f,.22f}};
            const auto area=uv[action];
            const sf::FloatRect hit(image.left+image.width*area.left,image.top+image.height*area.top,image.width*area.width,image.height*area.height);
            const float pulse=.5f+.5f*std::sin(bio.clock*3);
            rounded(hit.left,hit.top,hit.width,hit.height,9,sf::Color(110,220,160,sf::Uint8(8+8*pulse)),sf::Color(180,235,170));
            text(steps[action],95,646,16,paper);
            if (hit.contains(mouse)) {
                tooltip=steps[action];
                if (clicked) {
                    if (action==0) s.robotAligned=true;
                    else if (action==1) s.robotLowered=true;
                    else {
                        s.panelCleared=true;
                        panel="bioRobotDone";
                        notify("Канал свободен. Откройте пульт вентиляции и запустите три вентилятора.");
                    }
                    atmosphere.effect(4,14);
                    saveBio();clicked=false;
                }
            }
        } else {
            text("Канал свободен. Следующий шаг — запуск трёх вентиляторов на пульте.",95,646,16,teal);
            if (button(800,670,380,40,"Открыть пульт вентиляции")) bioUse(6);
        }
    // Состояние кассеты определяет вид фильтра и доступные места для установки детали.
    } else if (panel == "bioFilter") {
        frame("ФИЛЬТРУЮЩИЕ КАССЕТЫ", "Сравните манометры. Исправные кассеты менять не нужно.");
        imageAsset(bio.filtersClose, 80, 185, 625, 390);
        if (s.filterStage == 1)
            rounded(338, 270, 120, 225, 6, sf::Color(14, 26, 27, 235), gold);
        if (s.filterStage >= 2) {
            sf::Sprite clean(bio.filtersClose, sf::IntRect(245, 220, 260, 460));
            clean.setPosition(337, 271);
            clean.setScale(120.f / 260, 225.f / 460);
            canvas.draw(clean);
        }
        for (int i = 0; i < 3; ++i) {
            float x = 100 + i * 200.f;
            rounded(x, 575, 185, 35, 4, sf::Color(0, 0, 0, 165));
            text(std::to_string(i + 1) +
                     (i == 1 && !s.filterReady() ? ": ПЕРЕПАД 82" : ": ПЕРЕПАД 18"),
                 x + 8, 585, 12, i == 1 && !s.filterReady() ? red : teal);
        }
        if (!s.filterTaken && button(735, 205, 455, 43, "Взять чистую кассету из отсека")) {
            s.cleanFilter = s.filterTaken = true;
            notify("Чистая кассета добавлена в инвентарь.");
            saveBio();
        }
        std::vector<std::string> a = {"Остановить участок № 2", "Достать грязную кассету № 2",
                                      "Вставить чистую кассету № 2",
                                      "Закрыть корпус и открыть участок"};
        for (int i = 0; i < 4; ++i)
            if (button(735, 280 + i * 67.f, 455, 47, a[i])) {
                if (s.serviceFilter(i)) {
                    notify(s.filterReady() ? "Перепад давления нормализовался. Фильтры готовы."
                                           : "Действие выполнено.");
                    saveBio();

} else
                    notify("Проверьте порядок обслуживания и наличие чистой кассеты.");
            }
    } else if (panel == "bioInventory") {
        frame("ИНВЕНТАРЬ", "Предметы и состояние оборудования");
        rounded(90,190,1090,140,8,sf::Color(12,27,29),dim);
        imageRegion(bio.cabinetStates,{.43f,.20f,.17f,.10f},110,208,190,100);
        text("Элемент датчика влажности",330,215,23,paper);
        wrapped(s.probe ? "В рюкзаке. Установите в обслуженный датчик в оранжерее."
                : s.sensorReady() ? "Установлен. Датчик работает." : "Ищите в шкафу ботаника справа.",330,258,800,19,dim);
        rounded(90,350,1090,140,8,sf::Color(12,27,29),dim);
        imageRegion(bio.filtersClose,{.12f,.20f,.42f,.55f},110,368,190,100);
        text("Чистая кассета фильтра",330,375,23,paper);
        wrapped(s.cleanFilter ? "В рюкзаке. Заменяет засорённую кассету № 2."
                : s.filterReady() ? "Установлена в блок очистки." : "В нижнем отсеке блока очистки воздуха.",330,418,800,19,dim);
        rounded(90,510,1090,140,8,sf::Color(12,27,29),dim);
        repairKitArt(110,528,190,100);
        text("Ремонтный модуль",330,535,23,paper);
        wrapped(s.kit ? "В рюкзаке: восстанавливает 20% стабильности."
                       : "Нет в рюкзаке. Можно найти в шкафу ботаника.",330,578,500,18,dim);
        if (s.kit && button(835,575,315,44,"Использовать (+20%)")) {
            notify(s.repair()?"Стабильность восстановлена на 20%.":"Стабильность уже полная.");
            saveBio();
        }
    } else if (panel == "bioJournal") {
        frame("ЖУРНАЛ / БИОСФЕРА", "Найденные записи можно перечитывать");
        wrapped(bioObjective(), 100, 215, 1060, 24, paper);
        if (s.note && button(100, 320, 480, 48, "Тетрадь ботаника")) {
            bioNote(false);
            panel = "bioNote";
        }
        if (s.manual && button(650, 320, 480, 48, "Записка о городской линии")) {
            bioNote(true);
            panel = "bioNote";
        }
        if (button(100, 420, 480, 48, "Повторить сообщение по радио")) {
            bio.radio.restart();
            bio.radioTime = 9;
            if (!testMode)
                bio.voice.play();
        }
    } else if (panel == "bioLost") {
        frame("СТАБИЛЬНОСТЬ ПОТЕРЯНА", "Глава остановлена");
        wrapped(
            "Оборудование перешло в защитный режим. Можно начать главу заново или загрузить сохранение.",

            150, 250, 950, 28, paper);
        if (button(200, 430, 390, 55, "Повторить третью главу"))
            startBio();
        if (button(690, 430, 390, 55, "Загрузить сохранение"))
            startBio(true);
    } else {
        frame("УПРАВЛЕНИЕ", "Третья глава — Второе дыхание");
        wrapped(

"WASD — движение. Мышь — осмотр. E — взаимодействие. Tab — свободный курсор. I — инвентарь. J — журнал. F5 — сохранить. F9 — загрузить третью главу. F11 — полный экран. M — звук радио.\n\nБлоки перетаскиваются мышью. Линия вставки показывает место команды. Отступ и } отделяют тело цикла. Кнопки + и − меняют число повторений. «Проверить» использует копию состояния. Ошибка при «Запустить» снимает 20% стабильности. Робот остаётся там, куда приехал.",
            110, 220, 1050, 23, paper);
    }
    if (!bio.running && !bio.robotRunning && panel != "bioLost" &&
        button(1090, 74, 130, 37, "Закрыть")) {
        if (panel == "bioRobot")
            s.route = editor.roots;
        if (panel == "bioTerminal") {
            if (bio.mode == 0)
                s.ventilation = editor.roots;
            else
                s.air = editor.roots;
        }
        panel.clear();
        dragging = false;
        cursorFree = false;
        saveBio();
    }
    if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0) {
        rounded(45, 722, 1190, 54, 4, sf::Color(0, 0, 0, 175));
        wrapped(notification, 60, 734, 1150, 15, paper);
    }
}
// По времени от начала финала выбираем стадию анимации и момент появления итогового экрана.
void Game::bioFinale() {
    float t = bio.ending;
    if (t < 10) {
        imageAsset(bio.cityArt, 0, 0, 1280, 800);
        float clear = std::clamp(t / 7.f, 0.f, 1.f);
        box(0, 0, 1280, 800, sf::Color(155, 177, 169, sf::Uint8((1 - clear) * 155)));
        for (int i = 0; i < 28; ++i) {
            float x = std::fmod(t * 105 + i * 58.f, 1280.f), y = 180 + std::sin(i * 1.7f) * 70;
            line({x, y}, {x + 45, y}, sf::Color(170, 223, 207, sf::Uint8(50 * clear)), 2);
        }
        imageAsset(water.robot, 930, 570, 245, 166);
        gradient(0, 0, 1280, 210, sf::Color(0, 0, 0, 180), sf::Color::Transparent);
        text("ГОРОДСКАЯ СЛУЖБА / ВОЗДУХООБМЕН В НОРМЕ", 40, 45, 19, teal);
        wrapped(t < 5 ? "Вентиляционные башни снова работают. Дымка над городом рассеивается."
                      : "ГЕРОЙ: Свет есть. Вода есть. Теперь и дышать можно.",
                40, 90, 1100, 24, paper);
        rounded(85, 630, 780, 80, 6, sf::Color(0, 0, 0, 155));
        wrapped(
            t < 5 ? "R-02: бип-бип!"
                  : "Три сектора получали аварийные команды из центрального узла… Случайный сбой?",

105, 649, 735, 21, paper);
    } else {
        box(0, 0, 1280, 800, sf::Color(3, 3, 5));
        centered("ГЛАВА 03 ПРОЙДЕНА", 190, 18, red);
        centered("ВТОРОЕ ДЫХАНИЕ", 260, 61, paper);
        centered("Система очистки воздуха восстановлена.", 365, 23, teal);
        centered("R-02 остаётся с героем.", 440, 20, dim);
        if (button(140, 635, 460, 50, "Повторить третью главу"))
            startBio();
        if (button(680, 635, 460, 50, "Перейти в четвёртую главу")) {
            saveBio();
            startNetwork();
        }
    }
}

} 
