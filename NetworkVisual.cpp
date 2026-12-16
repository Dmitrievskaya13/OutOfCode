// Рисование сетевой главы: комната, оборудование, подсказки, интерфейс и финальные визуальные эффекты.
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

using Cmd = network::Command;
using Ins = network::Instruction;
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
std::string code(const Ins &b) {
    switch (b.op) {
    case Cmd::Enable:
        return "receivers[" + std::to_string(b.value) + "].enable();";
    case Cmd::Loop:
        return "for (int i=0; i<" + std::to_string(b.value) + "; ++i) {";
    case Cmd::Diagnose:
        return "lines[i].diagnose();";
    case Cmd::IfReady:
        return "if (lines[i].isReady()) {";
    case Cmd::Connect:
        return "lines[i].connect();";
    case Cmd::IfSignal:
        return "if (signal[i] >= 60) {";
    case Cmd::Report:
        return "districts[i].sendReport();";
    }
    return "?";
}
std::string help(Cmd c) {
    switch (c) {
    case Cmd::Enable:
        return "Включить элемент массива по индексу. Индекс 0 — первый приёмник, индекс 2 — третий. + и − выбирают индекс.";
    case Cmd::Loop:
        return "Повторить тело N раз. i принимает значения от 0 до N−1. Для массива из пяти элементов нужно N=5.";
    case Cmd::Diagnose:
        return "Проверить линию с текущим индексом i. Используйте внутри цикла.";
    case Cmd::IfReady:
        return "Выполнить тело, если линия i прошла диагностику.";
    case Cmd::Connect:
        return "Подключить проверенную линию i.";
    case Cmd::IfSignal:
        return "Проверить значение signal[i]. При сигнале меньше 60 вложенные команды пропускаются.";
    case Cmd::Report:
        return "Отправить отчёт району i. Требуется сигнал не ниже 60.";
    }
    return {};
}
bool container(Cmd c) {
    return c == Cmd::Loop || c == Cmd::IfReady || c == Cmd::IfSignal;
}
std::vector<Ins> *listAt(std::vector<Ins> &roots, const std::vector<int> &path) {
    auto *a = &roots;
    for (int i : path) {
        if (i < 0 || i >= int(a->size()) || !container((*a)[i].op))
            return nullptr;
        a = &(*a)[i].body;
    }
    return a;
}

} 
void Game::networkCard() {
    box(0, 0, 1280, 800, sf::Color(3, 3, 5));
    centered("ГЛАВА 04", 205, 18, red);
    line({570, 260}, {710, 260}, red, 2);
    centered("НА СВЯЗИ", 315, 82, paper);
    centered("ГОРОДСКАЯ СЕТЬ / МАССИВЫ", 480, 17, dim);
    box(520, 574, 240, 2, sf::Color(50, 30, 30));
    box(520, 574, 240 * std::clamp(intro / 3.4f, 0.f, 1.f), 2, red);
    centered("ПРОБЕЛ — ПРОПУСТИТЬ", 738, 10, dim);
}
// Собираем изображение комнаты по текущему состоянию оборудования и положению камеры.
void Game::networkScene() {
    if (net.state.city) {
        imageAsset(net.rooms[2], 0, 0, 1280, 800);
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, 120));
        centered("ГЛАВА 04 ПРОЙДЕНА", 110, 18, red);
        centered("НА СВЯЗИ", 180, 70, paper);
        const char *names[] = {"СЕВЕРНЫЙ РАЙОН", "МЕДИЦИНСКИЙ СЕКТОР", "ЦЕНТРАЛЬНЫЙ РАЙОН",
                               "НАБЕРЕЖНАЯ", "ЮЖНЫЙ РАЙОН"};
        for (int i = 0; i < 5; ++i) {
            float x = 115 + i * 215.f;
            bool answer = net.ending > i * .9f;
            rounded(x, 330, 190, 130, 8, sf::Color(8, 22, 23, 225), answer ? teal : dim);
            drawIcon(2, x + 78, 350, 30, answer ? teal : dim);
            text(names[i], x + 9, 402, 10, paper);
            text(answer ? "ПРИЁМ ПОДТВЕРЖДЁН" : "ОЖИДАНИЕ", x + 12, 430, 11, answer ? teal : dim);
        }
        imageAsset(water.robot, 990, 550, 190, 130);
        centered("«Ну вот. Теперь хотя бы слышим друг друга.»", 550, 24, paper);
        if (button(100, 690, 450, 48, "Повторить четвёртую главу"))
            startNetwork();
        if (button(730, 690, 450, 48, "К центральному процессору")) {
            saveNetwork();
            loadingAction=25;loadingClock=0;clicked=false;
        }
        return;
    }
    canvas.setActive(true);
    glViewport(0, 0, 1280, 800);
    glClearColor(.03f, .04f, .045f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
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
    glEnable(GL_TEXTURE_2D);
    glColor3f(1,1,1);
    sf::Texture::bind(&net.wallSurface);
    glMatrixMode(GL_TEXTURE);glLoadIdentity();glMatrixMode(GL_MODELVIEW);
    quad({-6,0,8},{-6,0,0},{-6,4.5f,0},{-6,4.5f,8});
    quad({6,0,0},{6,0,8},{6,4.5f,8},{6,4.5f,0});
    quad({6,0,8},{-6,0,8},{-6,4.5f,8},{6,4.5f,8});
    sf::Texture::bind(&net.floorSurface);
    glMatrixMode(GL_TEXTURE);glLoadIdentity();glMatrixMode(GL_MODELVIEW);
    for (int ix=0;ix<3;++ix) for (int iz=0;iz<2;++iz) {
        float x=-6+ix*4.f,z=iz*4.f;
        quad({x,0,z+4},{x+4,0,z+4},{x+4,0,z},{x,0,z});
    }
    sf::Texture::bind(&net.ceilingSurface);
    glMatrixMode(GL_TEXTURE);glLoadIdentity();glMatrixMode(GL_MODELVIEW);
    for (int ix=0;ix<2;++ix) for (int iz=0;iz<2;++iz) {
        float x=-6+ix*6.f,z=iz*4.f;
        quad({x,4.5f,z},{x+6,4.5f,z},{x+6,4.5f,z+4},{x,4.5f,z+4});
    }
    glEnable(GL_TEXTURE_2D);
    sf::Texture::bind(&net.rooms[net.state.room]);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
    glColor3f(1, 1, 1);
    quad({-6, 0, 0}, {6, 0, 0}, {6, 4.5f, 0}, {-6, 4.5f, 0});
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    int hint = net.state.room==2 ? 8 :  !net.state.note       ? 0
               : net.state.room == 0 ? (!net.state.spare && net.state.repairStage < 3 ? 2
                                        : net.state.repairStage < 3                   ? 1
                                        : !net.state.receiving                        ? 6

                                                                                      : 3)
               : net.state.room == 1 ? (!net.state.isolated    ? 4
                                        : !net.state.connector ? 5
                                        : !net.state.linked    ? 6

                                                               : 3)
                                     : (!net.state.manual          ? 0
                                        : net.state.signal[2] < 60 ? 8
                                                                   : 6);
    auto point = networkPoint(hint);
    for (int j = 0; j < 10; ++j) {
        float r = .14f + j * .035f;
        glColor4f(1, .67f, .25f, (.08f + .055f * std::sin(net.clock * 3)));
        quad({point.x - r, point.y - r, .2f}, {point.x + r, point.y - r, .2f},
             {point.x + r, point.y + r, .2f}, {point.x - r, point.y + r, .2f});
    }
    if ((net.state.room == 0 && net.state.repairStage < 3) ||

(net.state.room == 1 && !net.state.isolated)) {
        glLineWidth(2.5f);
        glBegin(GL_LINES);
        for (int i = 0; i < 38; ++i) {
            float age = std::fmod(net.clock + i * .017f, .8f), a = i * 2.399f,
                  x = std::cos(a) * age * .8f,
                  y = (net.state.room == 0 ? 2.8f : 1.9f) + std::sin(a) * age * .65f -
                      age * age * .3f;
            glColor4f(1, .65f, .15f, 1 - age / .8f);
            glVertex3f(x, y, .22f);
            glVertex3f(x - .1f * std::cos(a), y - .1f * std::sin(a), .22f);
        }
        glEnd();
        glLineWidth(1);
    }
    if (net.state.room == 0 && net.state.receiving) {
        glDisable(GL_TEXTURE_2D);
        glColor4f(.2f, 1, .85f, 1);
        float cx = .22f, cy = 3.38f;
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(cx, cy, .24f);
        for (int k = 0; k <= 32; ++k) {
            float angle = k * 6.2831853f / 32;
            glVertex3f(cx + std::cos(angle) * .052f, cy + std::sin(angle) * .052f, .24f);
        }
        glEnd();
    }
    glEnable(GL_TEXTURE_2D);
    sf::Texture::bind(&water.robot);
    glColor4f(1, 1, 1, 1);
    float x = camera.x + 1, z = std::max(.3f, camera.z - 3.f), sx = std::cos(camera.yaw) * .48f,
          sz = std::sin(camera.yaw) * .48f;
    quad({x - sx, .03f, z - sz}, {x + sx, .03f, z + sz}, {x + sx, .8f, z + sz},

         {x - sx, .8f, z - sz});
    glDisable(GL_BLEND);
    glDisable(GL_DEPTH_TEST);
    sf::Texture::bind(nullptr);
    canvas.resetGLStates();
    gradient(0, 0, 1280, 160, sf::Color(0, 0, 0, 130), sf::Color::Transparent);
    gradient(0, 660, 1280, 140, sf::Color::Transparent, sf::Color(0, 0, 0, 100));
}
// Поверх сцены выводим состояние главы и доступные действия. Открытая панель меняет доступность элементов.
void Game::networkHud() {
    if (net.state.city)
        return;
    text("ГЛАВА 05", 32, 27, 11, red);
    text("НА СВЯЗИ", 32, 48, 26, paper);
    text(net.state.room == 0   ? "ПРИЁМНАЯ СТАНЦИЯ"
         : net.state.room == 1 ? "КОММУТАТОРНАЯ"
                               : "ДИСПЕТЧЕРСКАЯ",
         32, 82, 11, dim);
    rounded(1040, 25, 207, 59, 5, sf::Color(0, 0, 0, 135));
    text("СТАБИЛЬНОСТЬ", 1055, 38, 10, paper);
    text(std::to_string(net.state.stability) + "%", 1173, 38, 21, teal);
    if (panel.empty()) {
        if (!net.state.note) drawItemGlow(networkPoint(0));
        if (net.state.room == 0 && !net.state.spare) drawItemGlow(networkPoint(2));
        if (false ) {
        rounded(25, 110, 690, 65, 5, sf::Color(0, 0, 0, 135));
        text("СЕЙЧАС", 40, 120, 9, teal);
        wrapped(networkObjective(), 40, 141, 660, 17, paper);
        }
        int hint = !net.state.note       ? 0
                   : net.state.room == 0 ? (!net.state.spare && net.state.repairStage < 3 ? 2
                                            : net.state.repairStage < 3                   ? 1
                                            : !net.state.receiving                        ? 6

                                                                                          : 3)
                   : net.state.room == 1 ? (!net.state.isolated    ? 4
                                            : !net.state.connector ? 5
                                            : !net.state.linked    ? 6

                                                                   : 3)
                                         : (!net.state.manual          ? 0
                                            : net.state.signal[2] < 60 ? 8
                                                                       : 7);
        auto point = networkPoint(hint);
        float dx = point.x - camera.x, dy = point.y - camera.y, dz = point.z - camera.z;
        float forward = std::sin(camera.yaw) * dx - std::cos(camera.yaw) * dz,
              depth = dy * std::sin(camera.pitch) + forward * std::cos(camera.pitch);
        if (false ) {
            float side = std::cos(camera.yaw) * dx + std::sin(camera.yaw) * dz,
                  vertical = dy * std::cos(camera.pitch) - forward * std::sin(camera.pitch);
            float sx = 640 + side / depth * 785, sy = 400 - vertical / depth * 785;
            if (sx > 30 && sx < 1250 && sy > 185 && sy < 590) {
                float radius = 20 + 4 * std::sin(net.clock * 3);
                sf::CircleShape ring(radius, 48);
                ring.setOrigin(radius, radius);
                ring.setPosition(sx, sy);
                ring.setFillColor(sf::Color(255, 192, 92, 35));
                ring.setOutlineColor(sf::Color(255, 207, 123, 245));
                ring.setOutlineThickness(3);
                canvas.draw(ring);
                float labelX = std::clamp(sx - 150, 30.f, 940.f);
                rounded(labelX, sy + 32, 310, 34, 4, sf::Color(0, 0, 0, 170));
                text(networkName(hint), labelX + 10, sy + 41, 14, gold);
            }
        }
        int target = networkTarget();
        circle(640, 400, 2, target >= 0 ? paper : dim);
        if (target >= 0) {
            rounded(400, 447, 500, 48, 5, sf::Color(0, 0, 0, 140));
            text("E", 420, 461, 16, gold);
            text(networkName(target), 460, 461, 16, paper);
        }
        drawHeroThought();
        if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0) {
            rounded(820, 110, 425, 110, 5, sf::Color(0, 0, 0, 135));
            wrapped(notification, 835, 130, 395, 17, paper);
        }
        if (iconButton(0, 1007, 718, "I", "Инвентарь"))
            panel = "netInventory";
        if (iconButton(1, 1069, 718, "J", "Журнал"))
            panel = "netJournal";
        if (false )
            panel = "netControls";
        if (iconButton(3, 1193, 718, "F5", "Сохранить пятую главу"))
            saveNetwork();
        text("WASD  ДВИЖЕНИЕ    МЫШЬ  ОСМОТР    E  ДЕЙСТВИЕ    TAB  КУРСОР", 32, 759, 10, dim);
    }
    if (net.radio.active && !net.radio.subtitle().empty()) {
        rounded(166, 620, 948, 82, 5, sf::Color(0, 0, 0, 150));
        text("РАДИО / ГОРОДСКАЯ СЛУЖБА", 185, 630, 10, dim);
        wrapped(net.radio.subtitle(), 185, 650, 910, 18, paper);
    }
}
// Собираем изображение документа с текстом на отдельной поверхности для показа крупным планом.
void Game::networkNote() {
    net.note.create(1120, 700);
    net.note.clear();
    sf::Sprite book(notebookTexture);
    book.setScale(1120.f / notebookTexture.getSize().x, 700.f / notebookTexture.getSize().y);
    net.note.draw(book);
    // Размещаем строки в координатах страницы, чтобы надписи совпадали с изображением бумаги.
    auto write = [&](std::string s, float x, float y, unsigned size,
                     sf::Color c = sf::Color(65, 55, 43)) {
        sf::Text t(safeText(s), handFont.getInfo().family.empty() ? font : handFont, size);
        auto bounds = t.getLocalBounds();
        if (bounds.width > 430)
            t.setScale(430.f / bounds.width, 1.f);
        t.setPosition(x, y);
        t.setRotation(-1);
        t.setFillColor(c);
        net.note.draw(t);
    };
    write("Пять районов — один массив", 140, 125, 27);
    std::vector<std::string> lines =
        net.state.room == 0 ? std::vector<std::string>{"Сгорел модуль третьего приёмника.",
                                                       "Снять питание, открыть корпус,",

                                                       "заменить модуль. Запасной — в шкафу.",
                                                       "Нумерация начинается с НУЛЯ!",
                                                       "Первый = [0], третий = [2].",
                                                       "На пульте нажать кнопку с индексом 2."}
        : net.state.room == 1
            ? std::vector<std::string>{"Отключить сервисное питание.",
                                       "R-02 проведёт соединитель в канале.",
                                       "Путь: 4 вперёд, налево, 2 вперёд.",

                                       "Пять линий — индексы от 0 до 4.",
                                       "Сначала diagnose(), затем проверка",
                                       "isReady() и connect() той же линии."}
            : std::vector<std::string>{

"signal[5] = {82, 76, 0, 91, 68};",   "Третий район не слышно — индекс 2.",
                  "Повернуть антенну, слушать эфир.",   "Отчёт пройдёт при сигнале >= 60.",
                  "Перебрать все пять районов циклом.", "Не забыть условие внутри цикла!"};
    for (int i = 0; i < int(lines.size()); ++i)
        write(lines[i], 140, 200 + i * 52.f, 20,
              i == 3 ? sf::Color(143, 61, 49) : sf::Color(65, 55, 43));
    write("Черновик для терминала", 604, 125, 25);
    std::vector<std::string> codeLines =
        net.state.room == 0
            ? std::vector<std::string>{"receivers[2].enable();", "", "Индекс 2 — третий приёмник.",
                                       "Индекс 5 уже за границей массива."}
        : net.state.room == 1
            ? std::vector<std::string>{"for (int i=0; i<5; ++i) {",
                                       "  lines[i].diagnose();",
                                       "  if (lines[i].isReady()) {",
                                       "    lines[i].connect();",
                                       "  }",
                                       "}"}
            : std::vector<std::string>{"for (int i=0; i<5; ++i) {", "  if (signal[i] >= 60) {",
                                       "    districts[i].sendReport();", "  }", "}"};
    for (int i = 0; i < int(codeLines.size()); ++i)
        write(codeLines[i], 604, 210 + i * 42.f, 19);
    write("Проверить. Потом запускать!", 604, 565, 22, sf::Color(143, 61, 49));
    write("Дежурный связист. Смена 05.", 140, 594, 19);
    net.note.display();
}
// Разворачиваем дерево в строки с отступами. Путь каждой строки связывает её с исходным блоком.
void Game::networkRows(std::vector<Ins> &a, std::vector<int> path, int depth, float &y) {
    for (int i = 0; i < int(a.size()); ++i) {
        auto p = path;
        p.push_back(i);
        auto &b = a[i];
        float x = 420 + depth * 20.f;
        net.slots.push_back({path, i, x, y - 3});
        if (y > 170 && y < 575) {
            rounded(x, y, 414 - depth * 20.f, 33, 3,
                    net.selected == p ? sf::Color(62, 86, 94) : sf::Color(33, 54, 63), teal);
            text(code(b), x + 8, y + 8, 13, paper);
            if (sf::FloatRect(x, y, 328 - depth * 20.f, 33).contains(mouse)) {
                tooltip = help(b.op);
                if (clicked && !net.running) {
                    net.selected = p;
                    net.dragging = true;
                    net.dragged = b;
                    net.source = p;
                    net.origin = mouse;
                }
            }
            if (b.op == Cmd::Loop || b.op == Cmd::Enable) {
                bool minus = button(765, y, 31, 30, "−"), plus = button(803, y, 31, 30, "+");
                if (!net.running && (minus || plus))
                    b.value = std::clamp(b.value + (plus ? 1 : -1), b.op == Cmd::Loop ? 1 : 0, 6);
            }
        }
        y += 40;
        if (container(b.op)) {
            float start = y;
            networkRows(b.body, p, depth + 1, y);
            line({x + 7, start}, {x + 7, y}, teal, 2);
            text("}", x + 7, y, 18, dim);
            y += 29;
        }
    }
    net.slots.push_back({path, int(a.size()), 420 + depth * 20.f, y - 3});
}
// Связываем команды палитры с позициями вставки. Вложенность влияет на отступ и место переноса блока.
void Game::networkEditor() {
    frame(
        "МАССИВЫ / " + std::string(net.state.room == 0   ? "ПРИЁМНИКИ"
                                   : net.state.room == 1 ? "ЛИНИИ СВЯЗИ"
                                                         : "ОТЧЁТЫ РАЙОНОВ"),
        "Перетаскивайте блоки. Линия вставки и } показывают уровень вложенности. Проверка безопасна.");
    std::vector<Cmd> palette =
        net.state.room == 0 ? std::vector<Cmd>{Cmd::Enable}
        : net.state.room == 1
            ? std::vector<Cmd>{Cmd::Loop, Cmd::Diagnose, Cmd::IfReady, Cmd::Connect}

: std::vector<Cmd>{Cmd::Loop, Cmd::IfSignal, Cmd::Report};
    for (int i = 0; i < int(palette.size()); ++i) {
        float y = 205 + i * 62.f;
        Ins b{palette[i], palette[i] == Cmd::Loop ? 5 : 2, {}};
        bool hover = sf::FloatRect(70, y, 325, 48).contains(mouse);
        rounded(70, y, 325, 48, 4, sf::Color(33, 54, 63), hover ? paper : dim);
        text(code(b), 82, y + 14, 14, paper);
        if (hover) {
            tooltip = help(b.op);
            if (clicked && !net.running) {
                net.dragging = true;
                net.dragged = b;
                net.source.clear();
                net.origin = mouse;
            }
        }
    }
    rounded(414, 198, 427, 367, 6, ink, dim);
    net.slots.clear();
    sf::View view(sf::FloatRect(415, 199, 424, 363));
    view.setViewport({415 / 1280.f, 199 / 800.f, 424 / 1280.f, 363 / 800.f});
    canvas.setView(view);
    float y = 208.f - float(net.scroll);
    networkRows(net.program, {}, 0, y);
    canvas.setView(canvas.getDefaultView());
    if (net.program.empty())
        wrapped("Перетащите команду сюда. Для массива из пяти элементов индексы идут от 0 до 4.",
                450, 290, 345, 21, dim);
    // Для переноса команды сохраняем исходный путь, чтобы различать соседние уровни вложенности.
    if (net.dragging) {
        const NetworkRuntime::Slot *target = nullptr;
        float best = 1e9f;
        if (sf::FloatRect(415, 199, 424, 363).contains(mouse))
            for (const auto &s : net.slots)
                if (s.y >= 199 && s.y < 560) {
                    float score = std::abs(mouse.y - s.y) + std::abs(mouse.x - s.x - 15) * .22f;
                    if (score < best) {
                        best = score;
                        target = &s;
                    }
                }
        if (target) {
            line({target->x, target->y}, {832, target->y}, teal, 3);
            text(target->parent.empty() ? "УРОВЕНЬ ПРОГРАММЫ" : "ВНУТРИ ТЕЛА FOR / IF", 420, 580,
                 10, teal);
        }
        if (!released) {
            rounded(mouse.x + 12, mouse.y + 12, 310, 34, 4, sf::Color(42, 68, 80), paper);
            text(code(net.dragged), mouse.x + 20, mouse.y + 20, 13, paper);
        } else {
            if (!net.running && target) {
                auto roots = net.program;
                auto parent = target->parent;
                int index = target->index;
                bool valid = true;
                if (!net.source.empty()) {
                    if (parent.size() >= net.source.size() &&
                        std::equal(net.source.begin(), net.source.end(), parent.begin()))
                        valid = false;
                    auto oldParent = net.source;
                    int old = oldParent.back();
                    oldParent.pop_back();
                    auto *from = listAt(roots, oldParent);
                    if (!from || old < 0 || old >= int(from->size()))
                        valid = false;
                    if (valid) {
                        if (parent == oldParent && index > old)
                            --index;
                        if (parent.size() > oldParent.size() &&
                            std::equal(oldParent.begin(), oldParent.end(), parent.begin()) &&
                            parent[oldParent.size()] > old)
                            --parent[oldParent.size()];
                        from->erase(from->begin() + old);
                    }
                }
                auto *dest = listAt(roots, parent);
                if (valid && dest && index >= 0 && index <= int(dest->size()) &&
                    parent.size() < 6 && dest->size() < 24) {
                    dest->insert(dest->begin() + index, net.dragged);
                    net.program = std::move(roots);
                    net.selected = parent;
                    net.selected.push_back(index);
                    net.result = {};
                    net.step = 0;
                    saveNetwork();
                }
            }
            net.dragging = false;
        }
    }
    if (button(420, 620, 195, 38, "Удалить блок") && !net.running && !net.selected.empty()) {
        auto parent = net.selected;
        int i = parent.back();
        parent.pop_back();
        auto *a = listAt(net.program, parent);
        if (a && i >= 0 && i < int(a->size()))
            a->erase(a->begin() + i);
        net.selected.clear();
        saveNetwork();
    }
    if (button(630, 620, 205, 38, "Очистить") && !net.running) {
        net.program.clear();
        net.selected.clear();
        saveNetwork();
    }
    if (button(70, 600, 325, 45, "Рукописные записи") && !net.running) {
        networkNote();
        panel = "netNote";
    }
    const network::Frame *f = net.step > 0 && net.step <= net.result.frames.size()
                                  ? &net.result.frames[net.step - 1]
                                  : nullptr;
    int selectedIndex = -1;
    if (net.selected.size() == 1 && net.selected[0] >= 0 &&
        net.selected[0] < int(net.program.size()) && net.program[net.selected[0]].op == Cmd::Enable)
        selectedIndex = net.program[net.selected[0]].value;
    int active = f ? f->index : selectedIndex;
    text("МАССИВ И ИНДЕКС", 870, 202, 15, teal);
    for (int i = 0; i < 5; ++i) {
        float x = 870 + i * 64.f;
        rounded(x, 250, 58, 62, 4, active == i ? sf::Color(112, 81, 40) : sf::Color(31, 53, 57),
                active == i ? gold : dim);
        text("[" + std::to_string(i) + "]", x + 13, 258, 15, paper);
        text(net.state.room == 2 ? std::to_string(net.state.signal[i]) : std::to_string(i + 1),
             x + 20, 285, 17, teal);
        bool on = f ? (net.state.room == 0   ? f->enabled[i]
                       : net.state.room == 1 ? f->connected[i]
                                             : f->reports[i])
                    : false;
        circle(x + 29, 340, 11, on ? teal : sf::Color(60, 70, 70));
    }
    text(active >= 0 ? "i / индекс = " + std::to_string(active) : "ОЖИДАНИЕ ПРОВЕРКИ", 870, 380, 18,
         gold);
    wrapped(f                     ? f->message
            : net.state.room == 0 ? "Индекс 2 — третий приёмник. Выберите его кнопками + и −."
            : net.state.room == 1
                ? "На каждой итерации проверьте линию i и подключите её по условию."

                : "Третий район не ответит при signal[2] < 60. Сначала настройте антенну.",
            870, 430, 310, 18, paper);
    bool check = button(866, 620, 157, 40, "Проверить"),
         apply = button(1034, 620, 163, 40, "Запустить");
    if (!net.running && check)
        networkRun(false);
    if (!net.running && apply)
        networkRun(true);
}
// Имя открытой панели определяет, какое оборудование показать крупным планом и где обрабатывать щелчки.
void Game::networkModal() {
    if (panel.empty() || net.state.city)
        return;
    auto &s = net.state;
    box(0, 0, 1280, 800, sf::Color(0, 0, 0, 105));
    if (panel == "netTerminal")
        networkEditor();
    else if (panel == "netReceiverPanel") {
        frame("ПУЛЬТ / ПЯТЬ ПРИЁМНИКОВ",
              "Нажмите физическую кнопку нужного элемента массива. Индекс 0 — первый прибор.");
        text("receivers: 5 элементов, индексы 0…4", 100, 200, 23, teal);
        for (int i = 0; i < 5; ++i) {
            float x = 100 + i * 222.f;
            bool active = i != 2 || s.receiving;
            rounded(x, 270, 195, 230, 12, sf::Color(23, 44, 48), active ? teal : gold);
            text("[" + std::to_string(i) + "]", x + 65, 292, 29, paper);
            circle(x + 97, 365, 23, active ? teal : sf::Color(156, 94, 49));
            text("ПРИЁМНИК " + std::to_string(i + 1), x + 26, 412, 16, paper);
            if (button(x + 14, 450, 167, 36, active ? "На связи" : "Включить")) {
                if (i != 2)
                    notify("Этот приёмник уже работает. Проверьте прибор с погасшей лампой.");
                else if (s.enableReceiver(i)) {
                    notify("Третий приёмник на связи. Получен сигнал Северного района.");
                    think(

                        "Поймал! Они всё это время пытались дозваться. Теперь проверю коммутатор.");
                    saveNetwork();
                } else
                    notify("Сначала установите исправный модуль в третий приёмник.");
            }
        }
        wrapped(
            "receivers[2] — третий приёмник. Погасшая лампа показывает устройство, которое ещё не вышло на связь.",
            100, 550, 1060, 23, paper);
    } else if (panel == "netNote")
        imageAsset(net.note.getTexture(), 76, 45, 1120, 700);
    else if (panel == "netCabinet") {
        frame("ШКАФ СВЯЗИСТА", "Шкаф доступен повторно. Взятые предметы исчезают.");
        bool module=!s.spare && s.repairStage<3,kit=!s.kitTaken;
        imageState(net.cabinetStates,(!module?1:0)+(!kit?2:0),2,2,90,185,1100,440);
        const auto size=net.cabinetStates.getSize();float cw=size.x/2.f,ch=size.y/2.f,k=std::min(1100.f/cw,440.f/ch);
        sf::FloatRect image(90+(1100-cw*k)/2,185+(440-ch*k)/2,cw*k,ch*k);
        const sf::FloatRect slots[]={{.21f,.36f,.28f,.32f},{.55f,.30f,.29f,.36f}};
        for (int id=0;id<2;++id) if (id==0?module:kit) {
            auto uv=slots[id];sf::FloatRect hit(image.left+uv.left*image.width,image.top+uv.top*image.height,uv.width*image.width,uv.height*image.height);
            if (hit.contains(mouse)) {
                rounded(hit.left,hit.top,hit.width,hit.height,8,sf::Color(80,210,170,20),teal);
                tooltip=id==0?"Взять исправный запасной модуль приёмника":"Взять ремонтный модуль (+20%)";
                if (clicked) {if(id==0)s.spare=true;else s.kit=s.kitTaken=true;saveNetwork();clicked=false;}
            }
        }
        text("Нажмите на предмет на полке, чтобы взять его.",95,655,17,paper);
    } else if (panel == "netRepair") {
        frame("ПРИЁМНИК № 3 / receivers[2]",
              "Один физический приёмник — один элемент массива. Сначала безопасный ремонт.");
        int frameIndex=s.repairStage==0?0:s.repairStage==1?(net.receiverOpen?2:1):s.repairStage==2?3:net.receiverOpen?4:5;
        imageState(net.receiverStates,frameIndex,2,3,90,185,1100,480);
        auto size=net.receiverStates.getSize();float cw=size.x/2.f,ch=size.y/3.f,k=std::min(1100.f/cw,480.f/ch);
        sf::FloatRect image(90+(1100-cw*k)/2,185+(480-ch*k)/2,cw*k,ch*k);
        int action=s.repairStage==0?0:s.repairStage==1?(net.receiverOpen?2:1):s.repairStage==2?3:net.receiverOpen?4:-1;
        const char *steps[]={"Нажмите красный выключатель слева: снимите питание.","Нажмите ручку дверцы: откройте корпус.","Нажмите старый модуль внутри корпуса: извлеките его.","Нажмите пустой разъём: установите исправный модуль из шкафа.","Нажмите открытую дверцу справа: закройте корпус."};
        sf::FloatRect parts[]={{.23f,.25f,.09f,.28f},{.34f,.32f,.12f,.25f},{.38f,.30f,.27f,.47f},{.38f,.30f,.27f,.47f},{.75f,.13f,.19f,.70f}};
        if (action>=0) {
            auto uv=parts[action];sf::FloatRect hit(image.left+uv.left*image.width,image.top+uv.top*image.height,uv.width*image.width,uv.height*image.height);
            rounded(hit.left,hit.top,hit.width,hit.height,8,sf::Color(80,220,170,12),teal);
            text(steps[action],95,680,17,paper);
            if(hit.contains(mouse)) {tooltip=steps[action];if(clicked) {
                if(action==0)s.repair(0);else if(action==1)net.receiverOpen=true;
                else if(action==2)s.repair(1);else if(action==3){if(!s.repair(2))notify("Возьмите исправный модуль в шкафу связиста.");}
                else net.receiverOpen=false;
                saveNetwork();clicked=false;
            }}
        } else text("Модуль исправен. Включите третий приёмник на терминале справа.",95,680,17,teal);
    } else if (panel == "netRobot") {
        networkRobotEditor();
    } else if (panel == "netAntenna") {
        frame("АНТЕННА / ТРЕТИЙ РАЙОН",
              "Поворачивайте привод и наблюдайте качество сигнала. Нужен уровень не ниже 60.");
        imageAsset(net.rooms[2], 80, 185, 625, 390);
        circle(390, 380, 100, sf::Color(18, 35, 37, 230));
        float a = s.antenna * .22f;
        line({390, 380}, {390 + std::sin(a) * 85, 380 - std::cos(a) * 85}, gold, 8);
        text("signal[2] = " + std::to_string(s.signal[2]), 750, 240, 27,
             s.signal[2] >= 60 ? teal : red);
        box(750, 300, 420, 14, sf::Color(30, 45, 46));
        box(750, 300, 4.2f * s.signal[2], 14, teal);
        if (button(750, 370, 200, 50, "Повернуть влево")) {
            s.tune(-1);
            saveNetwork();
        }
        if (button(970, 370, 200, 50, "Повернуть вправо")) {
            s.tune(1);
            saveNetwork();
        }
        if(s.signal[2]>=60) {
            s.city=true;net.ending=0;panel.clear();net.voice.stop();saveNetwork();
            notify("Антенна настроена. Связь с городом восстановлена.");
        }
        wrapped(s.signal[2] >= 60
                    ? "ЦЕНТРАЛЬНЫЙ: Диспетчерская, слышим вас! Можно отправлять отчёты."
                    : "Ш-ш-ш… Центральный район пока теряется в помехах.",
                750, 460, 430, 23, paper);
    } else if (panel == "netMap") {
        frame(
            "ДИСПЕТЧЕРСКАЯ КАРТА / signal[5]",
            "Сравните показания. Выберите район, затем отправьте сообщение. Слабый сигнал требует настройки антенны.");

const char *names[] = {"Северный", "Медицинский", "Центральный", "Набережная", "Южный"};
        for (int i = 0; i < 5; ++i) {
            float x = 100 + i * 220.f;
            bool selected = net.selected == std::vector<int>{i};
            rounded(x, 220, 195, 230, 10, selected ? sf::Color(50, 79, 83) : sf::Color(22, 43, 46),
                    s.reports[i]        ? teal
                    : s.signal[i] >= 60 ? dim
                                        : gold);
            drawIcon(2, x + 72, 245, 45, s.reports[i] ? teal : dim);
            text("districts[" + std::to_string(i) + "]", x + 16, 315, 19, paper);
            text(names[i], x + 16, 355, 16, paper);
            text("signal = " + std::to_string(s.signal[i]), x + 20, 390, 18,

s.signal[i] >= 60 ? teal : gold);
            if (button(x + 15, 460, 165, 37, s.reports[i] ? "Ответ получен" : "Выбрать район"))
                net.selected = {i};
        }
        int index = net.selected.size() == 1 ? net.selected[0] : -1;
        if (index >= 0 && index < 5) {
            text("signal[" + std::to_string(index) + "] = " + std::to_string(s.signal[index]), 100,
                 540, 23, teal);
            if (button(550, 530, 620, 48, "Отправить сообщение выбранному району")) {
                if (s.sendReport(index)) {
                    notify(std::string(names[index]) +
                           ": приём подтверждён. Спасибо, диспетчерская.");
                    if (s.city) {
                        net.ending = 0;
                        panel.clear();
                        net.voice.stop();
                        net.radio.stop();
                        think("Ну вот. Теперь хотя бы слышим друг друга.");
                    }
                    saveNetwork();

                } else {
                    notify("Сигнал слишком слабый. Нужна настройка правой антенны.");
                    think("Третий район почти не слышно. Попробую повернуть антенну справа.");
                }
            }
        } else
            wrapped(
                "Выберите район и прочитайте значение его элемента массива. Порог уверенного приёма — 60.",
                100, 540, 1060, 23, paper);
    } else if (panel == "netInventory") {
        frame("ИНВЕНТАРЬ", "Запасные детали и состояние предметов");
        imageRegion(net.cabinetStates,{.11f,.20f,.13f,.13f},880,205,200,120);
        imageRegion(net.cabinetStates,{.27f,.15f,.16f,.18f},880,335,200,120);
        text(s.spare              ? "Модуль приёмника: в рюкзаке"
             : s.repairStage == 3 ? "Модуль приёмника: установлен"

                                  : "Модуль приёмника: не найден",
             100, 240, 23, paper);
        text(s.kit ? "Ремонтный модуль: +20% стабильности" : "Ремонтного модуля нет", 100, 320, 23,
             paper);
        if (s.kit && button(100, 420, 480, 50, "Использовать ремонтный модуль")) {
            notify(s.useKit() ? "Стабильность восстановлена на 20%." : "Стабильность уже полная.");
            saveNetwork();
        }
    } else if (panel == "netJournal") {
        frame("ЖУРНАЛ СВЯЗИСТА", "Найденные сведения можно перечитать");
        wrapped(networkObjective(), 100, 230, 1050, 26, paper);
        if (s.note && button(100, 350, 470, 50, "Открыть записи для этой комнаты")) {
            networkNote();
            panel = "netNote";
        }
        if (button(680, 350, 470, 50, "Повторить сообщение по радио")) {
            net.radio.restart();
            if (!testMode)
                net.voice.play();
        }
    } else if (panel == "netLost") {
        frame("СВЯЗЬ ПОТЕРЯНА", "Стабильность достигла 0%. Повторите главу.");
        if (button(200, 370, 390, 60, "Начать главу заново"))
            startNetwork();
        if (button(690, 370, 390, 60, "Загрузить сохранение"))
            startNetwork(true);
    } else {
        frame("УПРАВЛЕНИЕ / ГЛАВА 05", "Массив — несколько элементов под одним именем");
        wrapped(
            "WASD — движение. Мышь — осмотр. E — действие. Tab — свободный курсор. I — инвентарь. J — журнал. F5 — сохранить. F9 — загрузить пятую главу. F11 — полный экран. M — звук радио.\n\nПеретаскивайте блоки на линию вставки. Отступ и закрывающая скобка } показывают вложенность. + и − меняют индекс или число повторений. Проверка безопасна; ошибка запуска снимает 20%. Индексы массива из пяти элементов: 0, 1, 2, 3, 4.",
            110, 230, 1050, 24, paper);
    }
    if (panel != "netLost" && !net.running && button(1090, 74, 130, 37, "Закрыть")) {
        panel.clear();
        net.dragging = false;
        cursorFree = false;
        saveNetwork();
    }
    if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0) {
        rounded(45, 722, 1190, 54, 4, sf::Color(0, 0, 0, 175));
        wrapped(notification, 60, 734, 1150, 15, paper);
    }
}
} 
