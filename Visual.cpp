// Общие функции рисунка: панели, рамки, текст, кнопки и другие повторяющиеся элементы интерфейса.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
#include <sstream>
#include <iomanip>
namespace ooc {
namespace {
const sf::Color ivory(237, 225, 200), muted(160, 157, 140), amber(215, 159, 83),
    signal(170, 52, 35), aqua(110, 195, 176), black(12, 15, 16);
bool isContainer(Op o) {
    return o <= Op::IfCool;
}
std::string code(Op o, int n = 1) {
    switch (o) {
    case Op::Loop:
        return "for (int i=0; i<" + std::to_string(n) + "; ++i) {";
    case Op::IfModule:
        return "if (moduleInstalled) {";
    case Op::IfDiagnosed:
        return "if (diagnosed[i]) {";
    case Op::IfHot:
        return "if (lightingEnabled) {";
    case Op::IfCool:
        return "if (coolingEnabled) {";
    case Op::Seal:
        return "sealOuterGate();";
    case Op::Vent:
        return "ventPulse();";
    case Op::Open:
        return "openDoor();";
    case Op::Diagnose:
        return "diagnose(i);";
    case Op::Activate:
        return "activate(i);";
    case Op::LightsOff:
        return "disableLighting();";
    case Op::CoolingOn:
        return "enableCooling();";
    case Op::Lubricate:
        return "lubricate(i);";
    case Op::Spin:
        return "startTurbine(i);";
    case Op::Connect:
        return "connectCityGrid();";
    }
    return "";
}
std::string description(Op o) {
    switch (o) {
    case Op::Loop:
        return "Повторить вложенные команды N раз. Индекс i меняется от 0 до N−1. Число повторений: − / +.";
    case Op::IfModule:
        return "Выполнить вложенные команды, если запасной модуль установлен в щиток.";
    case Op::IfDiagnosed:
        return "Выполнить тело условия, если распределитель i успешно прошёл диагностику.";
    case Op::IfHot:
        return "Проверить, включено ли основное освещение. Если да — выполнить вложенные команды.";
    case Op::IfCool:
        return "Выполнить вложенные команды только при работающем охлаждении.";
    case Op::Seal:
        return "Заблокировать внешнюю створку. Обязательное условие безопасной продувки шлюза.";
    case Op::Vent:
        return "Один импульс снижает давление на 1. Исходное давление — 3. Лишний импульс опасен.";
    case Op::Open:
        return "Разблокировать дверь при нулевом давлении, установленном модуле и закрытой внешней створке.";
    case Op::Diagnose:
        return "Диагностировать распределитель i. Повреждённые контакты сначала нужно восстановить вручную.";
    case Op::Activate:
        return "Подать питание через диагностированный распределитель i.";
    case Op::LightsOff:
        return "Перевести освещение на аварийную линию, освободив мощность для охлаждения.";
    case Op::CoolingOn:
        return "Включить охлаждение. Нужны четыре активных узла и отключённое основное освещение.";
    case Op::Lubricate:
        return "Подать масло в подшипники турбины i при включённом охлаждении.";
    case Op::Spin:
        return "Безопасно запустить турбину i после подачи масла.";
    case Op::Connect:
        return "Подключить городскую сеть после синхронизации всех трёх турбин.";
    }
    return "";
}
std::string russian(Op op) {
    switch (op) {
    case Op::Loop:
        return "Повторить команды N раз";
    case Op::IfModule:
        return "Если модуль установлен";
    case Op::IfDiagnosed:
        return "Если узел исправен";
    case Op::IfHot:
        return "Если освещение включено";
    case Op::IfCool:
        return "Если охлаждение работает";
    case Op::Seal:
        return "Заблокировать внешнюю створку";
    case Op::Vent:
        return "Дать импульс продувки: давление −1";
    case Op::Open:
        return "Открыть внутреннюю дверь";
    case Op::Diagnose:
        return "Проверить распределитель i";
    case Op::Activate:
        return "Включить распределитель i";
    case Op::LightsOff:
        return "Отключить основное освещение";
    case Op::CoolingOn:
        return "Включить охлаждение";
    case Op::Lubricate:
        return "Подать масло в турбину i";
    case Op::Spin:
        return "Запустить турбину i";
    case Op::Connect:
        return "Подключить городскую сеть";
    }
    return "";
}
sf::Color blockColor(Op op) {
    return op == Op::Loop    ? sf::Color(77, 86, 142)
           : isContainer(op) ? sf::Color(49, 100, 129)
                             : sf::Color(42, 110, 94);
}
} 
void Game::text(const std::string &s, float x, float y, unsigned size, sf::Color color) {
    std::string visible = s;
    if (chapter == 4) {
        if (visible == "ГЛАВА 05")
            visible = "ГЛАВА 04";
        else if (visible == "ГЛАВА 05 ПРОЙДЕНА")
            visible = "ГЛАВА 04 ПРОЙДЕНА";
        const std::string oldChapter = "ГЛАВА 05", oldOrdinal = "пятую главу";
        for (std::size_t at = visible.find(oldChapter); at != std::string::npos;
             at = visible.find(oldChapter, at + oldChapter.size()))
            visible.replace(at, oldChapter.size(), "ГЛАВА 04");
        for (std::size_t at = visible.find(oldOrdinal); at != std::string::npos;
             at = visible.find(oldOrdinal, at + oldOrdinal.size()))
            visible.replace(at, oldOrdinal.size(), "четвёртую главу");
    }
    const bool codeLine = visible.find("();") != std::string::npos ||
                          visible.find("(i);") != std::string::npos ||
                          visible.find("for (") != std::string::npos ||
                          visible.find("if (") != std::string::npos || visible == "}";
    sf::Text t(safeText(visible), codeLine ? codeFont : size >= 25 ? headingFont : font, size);
    t.setPosition(x, y);
    t.setFillColor(color);
    canvas.draw(t);
}
// Переносим текст по ширине отрисованных слов, поскольку буквы разной ширины занимают разное место.
void Game::wrapped(const std::string &s, float x, float y, float width, unsigned size,
                   sf::Color color) {
    std::istringstream stream(s);
    std::string word, lineText;
    sf::Text measure("", font, size);
    while (stream >> word) {
        std::string candidate = lineText.empty() ? word : lineText + " " + word;
        measure.setString(safeText(candidate));
        if (measure.getLocalBounds().width > width && !lineText.empty()) {
            text(lineText, x, y, size, color);
            y += size * 1.48f;
            lineText = word;
        } else
            lineText = candidate;
    }
    if (!lineText.empty())
        text(lineText, x, y, size, color);
}
void Game::box(float x, float y, float w, float h, sf::Color c, float outline, sf::Color edge) {
    sf::RectangleShape r({w, h});
    r.setPosition(x, y);
    r.setFillColor(c);
    r.setOutlineThickness(outline);
    r.setOutlineColor(edge);
    canvas.draw(r);
}
void Game::circle(float x, float y, float radius, sf::Color c) {
    sf::CircleShape s(radius, 64);
    s.setOrigin(radius, radius);
    s.setPosition(x, y);
    s.setFillColor(c);
    canvas.draw(s);
}
// Устанавливаем длину и угол тонкого прямоугольника по двум конечным точкам.
void Game::line(sf::Vector2f a, sf::Vector2f b, sf::Color c, float width) {
    auto d = b - a;
    sf::RectangleShape r({std::sqrt(d.x * d.x + d.y * d.y), width});
    r.setPosition(a);
    r.setRotation(std::atan2(d.y, d.x) * 180 / 3.14159265f);
    r.setFillColor(c);
    canvas.draw(r);
}
void Game::gradient(float x, float y, float w, float h, sf::Color top, sf::Color bottom) {
    sf::VertexArray v(sf::Quads, 4);
    v[0] = {{x, y}, top};
    v[1] = {{x + w, y}, top};
    v[2] = {{x + w, y + h}, bottom};
    v[3] = {{x, y + h}, bottom};
    canvas.draw(v);
}
// Строим контур по четырём дугам, чтобы заливка и обводка повторяли форму скруглённых углов.
void Game::rounded(float x, float y, float w, float h, float radius, sf::Color fill,
                   sf::Color edge) {
    sf::ConvexShape s(36);
    for (int corner = 0; corner < 4; ++corner) {
        float cx = x + (corner == 0 || corner == 3 ? radius : w - radius),
              cy = y + (corner < 2 ? radius : h - radius);
        for (int j = 0; j < 9; ++j) {
            float a = (-180.f + corner * 90.f + j * 90.f / 8.f) * 3.14159265f / 180.f;
            s.setPoint(corner * 9 + j, {cx + radius * std::cos(a), cy + radius * std::sin(a)});
        }
    }
    s.setFillColor(fill);
    s.setOutlineThickness(edge.a ? 1.f : 0.f);
    s.setOutlineColor(edge);
    canvas.draw(s);
}
void Game::imageAsset(const sf::Texture &t, float x, float y, float w, float h, sf::Color tint) {
    if (!t.getSize().x)
        return;
    sf::Sprite s(t);
    s.setPosition(x, y);
    s.setScale(w / t.getSize().x, h / t.getSize().y);
    s.setColor(tint);
    canvas.draw(s);
}
// Прозрачность уменьшается от центра к краям, чтобы свечение плавно переходило в фон.
void Game::glow(float x, float y, float radius, sf::Color color) {
    sf::VertexArray fan(sf::TriangleFan, 50);
    fan[0] = {{x, y}, color};
    color.a = 0;
    for (int i = 1; i < 50; ++i) {
        float a = (i - 1) * 6.2831853f / 48.f;
        fan[i] = {{x + std::cos(a) * radius, y + std::sin(a) * radius}, color};
    }
    canvas.draw(fan, sf::BlendAdd);
}
void Game::screw(float x, float y) {
    circle(x + 1, y + 2, 5, sf::Color(0, 0, 0, 170));
    circle(x, y, 4, sf::Color(91, 91, 77));
    line({x - 2, y + 2}, {x + 2, y - 2}, sf::Color(25, 28, 26), 1);
}
void Game::emblem(float x, float y, float r, sf::Color color) {
    sf::CircleShape ring(r, 96);
    ring.setOrigin(r, r);
    ring.setPosition(x, y);
    ring.setFillColor(sf::Color::Transparent);
    ring.setOutlineThickness(1.5f);
    ring.setOutlineColor(color);
    canvas.draw(ring);
    auto leaf = [&](sf::Vector2f base, sf::Vector2f tip, float width) {

        sf::Vector2f d = tip - base;
        float length = std::sqrt(d.x * d.x + d.y * d.y);
        sf::Vector2f normal{-d.y / length * width, d.x / length * width},
            middle = (tip + base) * .5f;
        sf::ConvexShape shape(34);
        for (int i = 0; i < 17; ++i) {
            float t = i / 16.f;
            auto p =

base * ((1 - t) * (1 - t)) + (middle + normal) * (2 * t * (1 - t)) + tip * (t * t);
            shape.setPoint(i, p + sf::Vector2f(x, y));
        }
        for (int i = 0; i < 17; ++i) {
            float t = i / 16.f;
            auto p =
                tip * ((1 - t) * (1 - t)) + (middle - normal) * (2 * t * (1 - t)) + base * (t * t);
            shape.setPoint(i + 17, p + sf::Vector2f(x, y));
        }
        shape.setFillColor(color);
        canvas.draw(shape);
    };
    leaf({0, r * .65f}, {0, -r * .76f}, r * .43f);
    leaf({-r * .08f, r * .65f}, {-r * .71f, -r * .19f}, r * .3f);
    leaf({r * .08f, r * .65f}, {r * .71f, -r * .19f}, r * .3f);
}
void Game::hgradient(float x, float y, float w, float h, sf::Color left, sf::Color right) {
    sf::VertexArray v(sf::Quads, 4);
    v[0] = {{x, y}, left};
    v[1] = {{x + w, y}, right};
    v[2] = {{x + w, y + h}, right};
    v[3] = {{x, y + h}, left};
    canvas.draw(v);
}
// Сопоставляем координаты мыши с активной областью. Для крупных планов эта область совпадает с деталью на рисунке.
bool Game::button(float x, float y, float w, float h, const std::string &s,
                  const std::string &hint) {
    bool hover = sf::FloatRect(x, y, w, h).contains(mouse);
    std::string visible = s;
    if (visible == "Повторить пятую главу")
        visible = "Повторить четвёртую главу";
    if (visible == "Сохранить пятую главу")
        visible = "Сохранить четвёртую главу";
    if (panel == "bioCabinet" && s == "Взять элемент датчика") {
        hover = sf::FloatRect(340, 300, 130, 145).contains(mouse);
        if (hover) {
            rounded(340, 300, 130, 145, 9, sf::Color(92, 204, 190, 28), sf::Color(143, 233, 218));
            tooltip = "Взять сменный элемент датчика с полки.";
        }
        return clicked && hover;
    }
    if (panel == "bioCabinet" && s == "Взять ремонтный модуль") {
        hover = sf::FloatRect(390, 470, 150, 95).contains(mouse);
        if (hover) {
            rounded(390, 470, 150, 95, 9, sf::Color(92, 204, 190, 28), sf::Color(143, 233, 218));
            tooltip = "Взять ремонтный модуль с нижней полки.";
        }
        return clicked && hover;
    }
    // Состояние кассеты определяет вид фильтра и доступные места для установки детали.
    if (panel == "bioFilter") {
        sf::FloatRect part;
        bool current = false;
        if (s == "Остановить участок № 2") {
            part = {155, 510, 110, 65};
            current = !bio.state.filterStopped;
        } else if (s == "Достать грязную кассету № 2") {
            part = {338, 270, 120, 225};
            current = bio.state.filterStopped && bio.state.filterStage == 0;
        } else if (s == "Вставить чистую кассету № 2") {
            part = {338, 270, 120, 225};
            current = bio.state.filterStage == 1 && bio.state.cleanFilter;
        } else if (s == "Закрыть корпус и открыть участок") {
            part = {300, 235, 200, 270};
            current = bio.state.filterStage == 2;
        } else
            part = {0, 0, 0, 0};
        if (part.width > 0) {
            rounded(x,y,w,h,5,current?sf::Color(35,75,69):sf::Color(16,31,34),current?sf::Color(120,220,185):sf::Color(60,80,80));
            text(s,x+12,y+12,15,current?sf::Color(240,240,220):sf::Color(135,155,150));
            if (current) {
                float pulse=.5f+.5f*std::sin(elapsed*3);
                rounded(part.left,part.top,part.width,part.height,9,sf::Color(92,204,190,sf::Uint8(15+20*pulse)),sf::Color(143,233,218));
            }
            hover = current && (part.contains(mouse) || sf::FloatRect(x,y,w,h).contains(mouse));
            if (hover) {
                rounded(part.left, part.top, part.width, part.height, 9,
                        sf::Color(92, 204, 190, 28), sf::Color(143, 233, 218));
                tooltip = "Выполнить следующий шаг обслуживания кассеты № 2.";
            }
            return clicked && hover;
        }
    }
    if (panel == "waterDiagnosis" && s == "Повторить диагностику") {
        hover = sf::FloatRect(135, 210, 480, 220).contains(mouse);
        if (hover) {
            rounded(135, 210, 480, 220, 10, sf::Color(92, 204, 190, 28), sf::Color(143, 233, 218));
            tooltip = "Нажать на экран диагностики и обновить показания.";
        }
        return clicked && hover;
    }
    // Закрытие люка после попытки достать картридж служит сигналом для следующего события.
    if (panel == "waterHatch" && s == "Попробовать дотянуться") {
        hover = sf::FloatRect(85, 190, 675, 450).contains(mouse);
        if (hover) {
            rounded(85, 190, 675, 450, 10, sf::Color(224, 169, 93, 25), sf::Color(255, 210, 135));
            tooltip = "Попробовать дотянуться до картриджа через решётку.";
        }
        return clicked && hover;
    }
    if (panel == "waterDock" &&
        (s == "Выровнять кассету и открыть фиксатор" || s == "Управлять манипулятором" ||
         s == "Забрать управляющий картридж")) {
        hover = sf::FloatRect(100, 230, 515, 340).contains(mouse);
        if (hover) {
            rounded(100, 230, 515, 340, 10, sf::Color(92, 204, 190, 28), sf::Color(143, 233, 218));
            tooltip = s == "Забрать управляющий картридж" ? "Забрать картридж из кассеты выдачи."
                      : s == "Управлять манипулятором"    ? "Открыть манипулятор дока."

: "Подготовить кассету выдачи.";
        }
        return clicked && hover;
    }
    // Вместо текстовой кнопки рисуем крестик. Активную область ограничиваем его рамкой.
    if (s == "Закрыть") {
        const float side = 30, px = x + w - side - 2, py = y + 2;
        hover = sf::FloatRect(px, py, side, side).contains(mouse);
        rounded(px, py, side, side, 9,
                hover ? sf::Color(98, 57, 56, 230) : sf::Color(17, 34, 39, 215),
                hover ? sf::Color(249, 174, 166) : sf::Color(78, 144, 140));
        line({px + 10, py + 10}, {px + 20, py + 20}, hover ? sf::Color(255, 225, 220) : ivory,
             1.8f);
        line({px + 20, py + 10}, {px + 10, py + 20}, hover ? sf::Color(255, 225, 220) : ivory,
             1.8f);
        if (hover)
            tooltip = "Закрыть окно и вернуться к осмотру.";
        return clicked && hover;
    }
    const bool primary = s == "Запустить" || s == "Подтвердить код" || s == "Закрепить контакты";
    const sf::Color fill =
        primary ? (hover ? sf::Color(207, 145, 73, 246) : sf::Color(157, 101, 52, 235))
                : (hover ? sf::Color(50, 75, 78, 238) : sf::Color(20, 32, 35, 222));
    const sf::Color edge = primary ? (hover ? sf::Color(255, 211, 139) : sf::Color(205, 150, 84))
                                   : (hover ? sf::Color(130, 221, 205) : sf::Color(80, 118, 119));
    rounded(x, y + 3, w, h, 11, sf::Color(0, 0, 0, 105));
    rounded(x, y, w, h, 11, fill, edge);
    line({x + 12, y + 2}, {x + w - 12, y + 2}, sf::Color(255, 255, 255, 45));
    sf::Text label(safeText(visible), font, h < 34 ? 15 : 17);
    const auto bounds = label.getLocalBounds();
    const float padding = std::min(14.f, w * .15f);
    const float scale = std::min(1.f, std::min(
        std::max(1.f, w - 2 * padding) / std::max(1.f, bounds.width),
        std::max(1.f, h - 8) / std::max(1.f, bounds.height)));
    label.setScale(scale, scale);
    label.setPosition(x + padding - bounds.left * scale,
                      y + (h - bounds.height * scale) * .5f - bounds.top * scale);
    label.setFillColor(primary ? black : ivory);
    canvas.draw(label);
    if (hover && !hint.empty())
        tooltip = hint;
    return clicked && hover;
}
// Общая рамка задаёт расположение заголовка и пояснения для всех окон взаимодействия.
void Game::frame(const std::string &title, const std::string &subtitle) {
    box(0, 0, 1280, 800, sf::Color(1, 5, 7, 178));
    glow(640, 95, 460, sf::Color(26, 126, 124, 30));
    rounded(45, 54, 1190, 680, 18, sf::Color(4, 12, 16, 242), sf::Color(70, 183, 174, 185));
    rounded(53, 62, 1174, 664, 15, sf::Color(9, 22, 28, 235), sf::Color(255, 255, 255, 30));
    gradient(62, 70, 1156, 112, sf::Color(21, 47, 53, 235), sf::Color(9, 21, 27, 225));
    box(62, 180, 1156, 1, sf::Color(95, 213, 199, 130));
    box(62, 181, 1156, 3, sf::Color(0, 0, 0, 90));
    for (float x : {60.f, 1220.f})
        for (float y : {70.f, 718.f})
            screw(x, y);
    text(title, 82, 91, 25, ivory);
    text(subtitle, 83, 132, 13, sf::Color(160, 197, 191));
    text("СИСТЕМНЫЙ КОНТУР", 1051, 97, 10, aqua);
    circle(1193, 107, 4, aqua);
}
// Разворачиваем дерево в строки с отступами. Путь каждой строки связывает её с исходным блоком.
void Game::rows(std::vector<Block> &list, std::vector<int> path, int depth, float &y) {
    for (int i = 0; i < static_cast<int>(list.size()); ++i) {
        dropSlots.push_back({path, i, 424 + depth * 20.f, y - 3});
        auto p = path;
        p.push_back(i);

auto &b = list[i];
        float x = 424 + depth * 20.f;
        if (y >= 198 && y < 525) {
            bool selected = p == editor.selected;

const Step *active =
                step > 0 && step <= simulation.steps.size() ? &simulation.steps[step - 1] : nullptr;
            bool executing = active && active->path == p;
            auto color = blockColor(b.op);
            if (executing) {
                color = active->error ? sf::Color(151, 55, 43) : sf::Color(129, 99, 43);
                text(active->error ? "!" : "▶", 405, y + 6, 12,
                     active->error ? sf::Color(244, 110, 91) : amber);
            }
            rounded(x + 1, y + 3, 760 - x, 31, 4, sf::Color(0, 0, 0, 120));
            rounded(x, y, 760 - x, 31, 4, color,
                    selected ? ivory : sf::Color(color.r + 25, color.g + 25, color.b + 25));
            box(x + 1, y + 5, 3, 21, selected ? ivory : sf::Color(234, 225, 199, 70));
            text(code(b.op, b.count), x + 10, y + 2, 12, ivory);
            std::string caption = b.op == Op::Loop
                                      ? ("Повторить " + std::to_string(b.count) + " раз")
                                      : russian(b.op);
            if (active && b.op == Op::Loop)
                for (const auto &loop : active->loops)
                    if (loop.path == p)
                        caption = "ПОВТОРЕНИЕ " + std::to_string(loop.iteration) + " ИЗ " +
                                  std::to_string(loop.total);
            text(caption, x + 10, y + 19, 9, sf::Color(228, 236, 222));
            if (sf::FloatRect(x, y, 760 - x, 32).contains(mouse)) {
                tooltip = description(b.op);
                if (clicked && !simulating) {
                    editor.selected = p;
                    if (!testMode && !solved()) {
                        dragging = true;
                        dragBlock = b;
                        dragSource = p;
                        dragOrigin = mouse;
                    }
                }
            }
            if (b.op == Op::Loop) {
                if (button(765, y, 32, 30, "−") && !simulating) {
                    b.count = std::max(1, b.count - 1);
                    simulation = {};
                    step = 0;
                }
                if (button(802, y, 32, 30, "+") && !simulating) {
                    b.count = std::min(8, b.count + 1);
                    simulation = {};
                    step = 0;
                }
            }
        }
        y += 37;
        if (isContainer(b.op)) {
            float start = y;
            rows(b.children, p, depth + 1, y);
            float lo = std::max(start, 198.f), hi = std::min(y, 555.f);
            if (hi > lo)
                line({x + 8, lo}, {x + 8, hi}, blockColor(b.op), 3);
            if (y >= 198 && y < 525)
                text("}", x + 10, y, 16, muted);
            y += 28;
        }
    }
    dropSlots.push_back({path, int(list.size()), 424 + depth * 20.f, y - 3});
}
// Различаем блок из палитры и перенос существующей команды. При отпускании мыши выбираем место вставки.
void Game::editorDrag() {
    if (!dragging)
        return;
    const DropSlot *target = nullptr;
    float best = 1e9f;
    if (sf::FloatRect(419, 197, 423, 367).contains(mouse))
        for (const auto &slot : dropSlots) {
            if (slot.y < 198 || slot.y > 553)
                continue;
            float score = std::abs(mouse.y - slot.y) + std::abs(mouse.x - slot.x - 15) * .22f;
            if (score < best) {
                best = score;
                target = &slot;
            }
        }
    if (target) {
        line({target->x, target->y}, {835, target->y}, aqua, 3);
        circle(target->x, target->y, 4, aqua);
        text(target->parent.empty() ? "ВНЕ ЦИКЛОВ / УРОВЕНЬ ПРОГРАММЫ" : "ВНУТРИ ВЫДЕЛЕННОГО ТЕЛА",

428, 549, 10, aqua);
    }
    if (!released) {
        rounded(mouse.x + 12, mouse.y + 15, 302, 32, 4, blockColor(dragBlock.op), ivory);
        text(code(dragBlock.op, dragBlock.count), mouse.x + 21, mouse.y + 22, 12, ivory);
    }
    if (released) {
        if (!dragSource.empty() &&
            std::abs(mouse.x - dragOrigin.x) + std::abs(mouse.y - dragOrigin.y) < 8) {
            dragging = false;
            return;
        }
        if (target && editor.drop(dragBlock, dragSource, target->parent, target->index)) {
            simulation = {};
            step = 0;
        } else if (dragSource.empty() &&
                   std::abs(mouse.x - dragOrigin.x) + std::abs(mouse.y - dragOrigin.y) < 8) {
            editor.selected.clear();
            editor.add(dragBlock.op);
            simulation = {};
            step = 0;
            notify(
                "Команда добавлена в конец программы. Для вложенности перетащите её внутрь for / if.");
        }
        dragging = false;
    }
}
// Палитра, редактор и результат симуляции работают с одной программой. Применение запускается отдельно.
void Game::terminal() {
    frame("ТЕРМИНАЛ ПРОГРАММИРОВАНИЯ",
          state.room == 0 ? "ШЛЮЗ / блокировка створки → 3 импульса продувки → открытие двери"
          : state.room == 1
              ? "РАСПРЕДЕЛЕНИЕ / ручной ремонт → диагностика четырёх узлов → охлаждение"

              : "ГЕНЕРАЦИЯ / охлаждение → смазка и пуск трёх турбин → городская сеть");
    text("БИБЛИОТЕКА КОМАНД", 70, 171, 11, muted);
    text("ПРОГРАММА", 425, 171, 11, muted);
    text("ПРОВЕРКА ОБОРУДОВАНИЯ", 866, 171, 11, muted);
    std::vector<Op> palette =
        state.room == 0 ? std::vector<Op>{Op::Loop, Op::IfModule, Op::Seal, Op::Vent, Op::Open}
        : state.room == 1
            ? std::vector<Op>{Op::Loop,     Op::IfDiagnosed, Op::IfHot,    Op::Diagnose,
                              Op::Activate, Op::LightsOff,   Op::CoolingOn}
            : std::vector<Op>{Op::Loop, Op::IfCool, Op::Lubricate, Op::Spin, Op::Connect};
    float py = 203;
    for (Op op : palette) {
        bool hover = sf::FloatRect(65, py, 335, 37).contains(mouse);
        const auto color = blockColor(op);
        rounded(65, py, 335, 37, 8, hover ? color : sf::Color(20, 35, 42),
                hover ? sf::Color(225, 245, 240) : sf::Color(color.r, color.g, color.b, 160));
        box(66, py + 5, 4, 27, color);
        text(code(op), 80, py + 3, 13, ivory);
        text(russian(op), 80, py + 23, 10, sf::Color(174, 209, 202));
        if (hover) {
            tooltip = description(op);
            if (clicked && !simulating && !solved()) {
                if (testMode) {
                    editor.add(op);
                    simulation = {};
                    step = 0;
                } else {
                    dragging = true;
                    dragBlock = {op};
                    dragSource.clear();
                    dragOrigin = mouse;
                }
            }
        }
        py += 44;
    }
    rounded(419, 197, 423, 367, 10, sf::Color(4, 15, 20, 245), sf::Color(71, 179, 170, 165));
    for (int i = 0; i < 13; ++i)
        line({420, 211 + i * 27.f}, {840, 211 + i * 27.f}, sf::Color(74, 151, 150, 38), 1);
    dropSlots.clear();
    float y = 202.f - static_cast<float>(editor.scroll);
    rows(editor.roots, {}, 0, y);
    if (editor.roots.empty()) {
        text("СОБЕРИТЕ ПРОГРАММУ", 454, 328, 16, muted);
        text("Начните с блока слева", 470, 360, 13, sf::Color(100, 124, 126));
    }
    editorDrag();
    text("Перетащите блок на зелёную линию вставки", 424, 577, 12, ivory);
    text("Внутри: правее. После цикла: ниже закрывающей }.", 424, 596, 10, muted);
    if (button(423, 620, 115, 34, "Удалить") && !simulating) {
        editor.erase();
        simulation = {};
    }
    if (button(547, 620, 58, 34, "↑") && !simulating) {
        editor.move(-1);
        simulation = {};
    }
    if (button(611, 620, 58, 34, "↓") && !simulating) {
        editor.move(1);
        simulation = {};
    }
    if (button(678, 620, 161, 34, "Очистить") && !simulating) {
        editor = {};
        simulation = {};
    }
    if (button(65, 620, 151, 36, "Проверить",
               "Безопасная пошаговая модель. Жёлтый блок выполняется, красный указывает ошибку.") &&
        !simulating)
        startProgram(false);
    if (button(225, 620, 175, 36, "Запустить",
               "Пошаговое включение оборудования. Ошибка программы: −20% стабильности.") &&
        !simulating && !solved())
        startProgram(true);
    rounded(855, 197, 350, 367, 10, sf::Color(4, 15, 20, 245), sf::Color(71, 179, 170, 165));
    circle(877, 217, 4, simulating ? amber : aqua);
    glow(877, 217, 14, simulating ? amber : aqua);
    text(applying     ? "ВЫПОЛНЕНИЕ НА ОБОРУДОВАНИИ"
         : simulating ? "БЕЗОПАСНАЯ МОДЕЛЬ"
                      : "ЛОКАЛЬНЫЙ КОНТУР",
         890, 208, 10, aqua);
    line({869, 237}, {1191, 237}, sf::Color(79, 167, 159, 100));
    if (!simulation.steps.empty()) {
        const World &preview =
            step > 0 ? simulation.steps[std::min(step, simulation.steps.size()) - 1].world
                     : state.world;
        text("ДАВЛЕНИЕ: " + std::to_string(preview.pressure) + " / 3", 874, 252, 13, amber);
        text(preview.module ? "МОДУЛЬ: ПИТАНИЕ ЕСТЬ" : "МОДУЛЬ: НЕТ ПИТАНИЯ", 874, 278, 12,
             preview.module ? aqua : muted);
        text(preview.cooling ? "ОХЛАЖДЕНИЕ: РАБОТАЕТ" : "ОХЛАЖДЕНИЕ: ВЫКЛЮЧЕНО", 874, 301, 12,
             preview.cooling ? aqua : muted);
        if (state.room < 2) {
            text("УЗЛЫ", 874, 332, 10, muted);
            for (int i = 0; i < 4; ++i) {
                float x = 942 + i * 64.f;
                circle(x, 340, 11,
                       preview.active[i]      ? aqua
                       : preview.diagnosed[i] ? amber
                                              : sf::Color(45, 58, 60));
                text(std::to_string(i), x - 3, 334, 10, ivory);
            }
        } else {
            for (int i = 0; i < 3; ++i) {
                float x = 874 + i * 104.f;
                text("ТУРБИНА " + std::to_string(i + 1), x, 330, 10, muted);
                text(preview.spin[i]  ? "ПУСК"

                     : preview.oil[i] ? "МАСЛО"
                                      : "ОЖИДАНИЕ",
                     x, 350, 11, preview.spin[i] ? aqua : amber);
            }
        }
        line({869, 378}, {1191, 378}, sf::Color(47, 73, 72));
        std::size_t start = step > 3 ? step - 3 : 0;
        float yy = 393;
        for (std::size_t i = start; i < step && i < simulation.steps.size(); ++i) {
            text(std::to_string(i + 1), 869, yy, 10, muted);
            wrapped(simulation.steps[i].text, 895, yy - 2, 289, 12,
                    simulation.steps[i].error ? sf::Color(244, 110, 91) : aqua);
            yy += 54;
        }
        if (!simulating)
            text(simulation.ok                          ? "ЦЕЛЬ ДОСТИГНУТА"
                 : simulation.steps.back().path.empty() ? "ДОБАВЬТЕ НУЖНЫЕ КОМАНДЫ"
                                                        : "ИСПРАВЬТЕ КРАСНЫЙ БЛОК",
                 866, 578, 13, simulation.ok ? aqua : sf::Color(233, 133, 85));
    } else {
        text("ПЛАН ТЕХНИКА", 874, 252, 13, amber);
        const std::vector<std::string> plan =
            state.room == 0
                ? std::vector<std::string>{"Закрыть внешнюю створку.",
                                           "Если модуль установлен: повторить продувку 3 раза.",
                                           "После цикла открыть дверь."}
            : state.room == 1
                ? std::vector<std::string>{"Восстановить контакты вручную.",
                                           "Циклом проверить и включить 4 узла.",
                                           "По условию: свет выключить, охлаждение включить."}

: std::vector<std::string>{"Проверить охлаждение.",
                                           "Циклом 3 раза: масло, затем пуск турбины.",
                                           "После цикла подключить город."};
        for (std::size_t i = 0; i < plan.size(); ++i) {
            float planY = 285 + i * 63.f;
            text(std::to_string(i + 1) + ".", 874, planY, 15, amber);
            wrapped(plan[i], 898, planY, 283, 15, ivory);
        }
        wrapped("«Схема программы» — порядок блоков и вложенность.", 874, 479, 304, 14, muted);
        text("ОШИБКА ЗАПУСКА: −20%", 874, 541, 12, amber);
    }
    if (simulating && !applying && button(866, 620, 176, 34, "Следующий шаг")) {
        advanceProgram();
        stepTime = 0;
    }
    if (applying && button(866, 620, 305, 34, "Наблюдать оборудование [Tab]"))
        panel.clear();
    if (!simulating && button(866, 620, 305, 34, "Схема программы / помощь"))
        panel = "programHelp";
    text("C++ / УПРАВЛЕНИЕ ТЕЛОМ ВЛОЖЕННОГО БЛОКА", 72, 674, 10, sf::Color(116, 133, 132));
}
// До открытия шкафа игрок составляет цифры из выражений. После проверки кода доступны предметы на полках.
void Game::cabinet() {
    frame("ШКАФ РЕЗЕРВА", "КОДОВЫЙ ЗАМОК / соберите четыре цифры из арифметических выражений");
    rounded(223, 236, 827, 117, 9, sf::Color(75, 41, 28), sf::Color(146, 107, 68));
    gradient(230, 242, 813, 104, sf::Color(107, 58, 35), sf::Color(49, 33, 27));
    for (float x : {236.f, 1038.f})
        for (float y : {249.f, 339.f})
            screw(x, y);
    for (int i = 0; i < 4; ++i) {
        float x = 260 + i * 180.f;
        bool hover = sf::FloatRect(x, 260, 150, 70).contains(mouse);
        rounded(x - 4, 256, 158, 78, 5, sf::Color(16, 14, 12),
                digitSlot == i ? amber : sf::Color(110, 86, 56));
        gradient(x, 260, 150, 70, sf::Color(232, 219, 180), sf::Color(181, 163, 123));
        text(digits[i] < 0 ? "—" : std::to_string(digits[i]), x + 57, 264, 45, black);
        line({x, 296}, {x + 150, 296}, sf::Color(55, 43, 27, 45), 1);
        if (hover && clicked)
            digitSlot = i;
    }
    const char *expr[] = {"8 / 2", "10 − 6", "3 * 2", "15 % 8", "9 / 3", "2 + 3", "8 − 6", "3 * 3"};
    int values[] = {4, 4, 6, 7, 3, 5, 2, 9};
    const char *hints[] = {"/ — целочисленное деление. Разделить 8 на 2.",
                           "− — вычитание. Из 10 вычесть 6.",
                           "* — умножение. 3 умножить на 2.",
                           "% — остаток от деления. 15 = 8 × 1 + 7; остаток равен 7.",

                           "/ — целочисленное деление 9 на 3.",
                           "+ — сложение 2 и 3.",
                           "− — вычитание 6 из 8.",
                           "* — умножение 3 на 3."};
    for (int i = 0; i < 8; ++i)
        if (button(230 + (i % 4) * 210.f, 380 + (i / 4) * 65.f, 185, 45, expr[i], hints[i])) {
            digits[digitSlot] = values[i];
            digitSlot = (digitSlot + 1) % 4;
        }
    if (button(460, 540, 350, 46, "Подтвердить код")) {
        if (state.unlock(digits)) {
            notify("Шкаф открыт. Заберите запасной модуль.");
            panel = "reserve";
            arrival = 8;
            checkpoint();
        } else
            notify(state.notebook ? "Код не совпадает. Вернитесь к записям техника."
                                  : "Найдите код в блокноте техника на столе.");
    }
    text("ВЫБЕРИТЕ ЯЧЕЙКУ, ЗАТЕМ ВЫРАЖЕНИЕ. НАВЕДЕНИЕ — ПОЯСНЕНИЕ ОПЕРАТОРА.", 230, 613, 11, muted);
}
// Страницы блокнота содержат код шкафа и порядок запуска шлюза. Их можно открыть повторно.
void Game::notebook() {
    box(0, 0, 1280, 800, sf::Color(0, 0, 0, 160));
    imageAsset(notebookTexture, 76, 45, 1120, 700);
    sf::Color pencil(64, 45, 27);
    const sf::Font &f = handFont.getInfo().family.empty() ? font : handFont;
    // Размещаем строки в координатах страницы, чтобы надписи совпадали с изображением бумаги.
    auto write = [&](const std::string &str, float x, float y, unsigned size, float angle) {
        sf::Text t(safeText(str), f, size);
        t.setFillColor(pencil);
        t.setPosition(x, y);
        t.setRotation(angle);
        canvas.draw(t);
    };
    auto codeLine = [&](const std::string &str, float x, float y) {
        sf::Text t(str, codeFont, 13);
        t.setFillColor(pencil);
        t.setPosition(x, y);
        t.setRotation(1);
        canvas.draw(t);
    };
    write("Записи техника", 224, 177, 26, -3);
    write("Код доступа к шкафу:", 215, 242, 21, -3);
    write("4  4  6  7", 250, 291, 43, -3);
    write("В шкафу — запасной модуль", 208, 381, 17, -3);
    write("и ремонтный (+20% стабильности).", 205, 418, 16, -3);
    write("Из щитка сначала вынуть старый.", 202, 465, 16, -3);
    write("Только потом поставить новый!", 200, 504, 17, -3);
    write("Программа шлюза:", 688, 171, 23, 1);
    write("1. Закрыть внешнюю створку.", 689, 219, 16, 1);
    codeLine("sealOuterGate();", 702, 249);
    write("2. Если модуль установлен:", 689, 281, 16, 1);
    codeLine("if (moduleInstalled) {", 702, 311);
    write("   повторить 3 раза продувку:", 701, 343, 16, 1);
    codeLine("for (int i=0; i<3; ++i) { ventPulse(); }", 716, 374);
    write("   после цикла — открыть дверь:", 701, 407, 15, 1);
    codeLine("openDoor();", 716, 438);
    codeLine("}", 702, 462);
    write("Сначала «Проверить», затем «Запустить».", 198, 553, 15, -3);
    text("ТЕХНИК ОРЛОВ / ЗАПИСИ МОЖНО ПЕРЕЧИТЫВАТЬ", 439, 729, 11, ivory);
    text("В терминале команды подписаны по-русски", 418, 752, 14, ivory);
}
void Game::programHelp() {
    frame("СХЕМА ПРОГРАММЫ / ПАМЯТКА ТЕХНИКА",
          "Черновик сохранён. Закройте памятку, чтобы вернуться к своей программе.");
    text("КАК ДОБАВЛЯТЬ БЛОКИ", 84, 185, 15, amber);
    const std::vector<std::string> steps =
        state.room == 0
            ? std::vector<std::string>{"Добавьте «Заблокировать внешнюю створку».",
                                       "Добавьте «Если модуль установлен» в корень.",

                                       "Перетащите for внутрь if, выше его закрывающей }.",
                                       "Кнопкой + поставьте 3. Перетащите продувку внутрь for.",
                                       "Перетащите открытие между } цикла и } внешнего if.",
                                       "Проверьте программу. Если цель достигнута — запустите."}

: state.room == 1
            ? std::vector<std::string>{"Сначала вручную восстановите контакты узла 2.",
                                       "Добавьте for с 4 повторениями.",
                                       "Внутри: diagnose(i), затем if (diagnosed[i]).",
                                       "Внутри if: activate(i).",
                                       "Перетащите if (lightingEnabled) НИЖЕ } внешнего for.",
                                       "Внутри: disableLighting(), затем enableCooling()."}
            : std::vector<std::string>{"Добавьте if (coolingEnabled).",

                                       "Внутрь if добавьте for с 3 повторениями.",
                                       "Внутри for: lubricate(i), затем startTurbine(i).",
                                       "Для выхода из цикла ищите линию НИЖЕ его }.",
                                       "Добавьте connectCityGrid() после for, внутри if.",

"Нажмите «Проверить», затем «Запустить»."};
    float y = 224;
    for (std::size_t i = 0; i < steps.size(); ++i) {
        circle(103, y + 13, 14, sf::Color(137, 80, 44));
        text(std::to_string(i + 1), 99, y + 4, 13, ivory);
        wrapped(steps[i], 130, y, 477, 16, ivory);
        y += 67;
    }
    rounded(647, 188, 550, 437, 6, sf::Color(6, 15, 18), sf::Color(61, 83, 81));
    text("КАК ВЫГЛЯДИТ ВЛОЖЕННОСТЬ", 667, 208, 13, aqua);
    std::vector<std::string> example =
        state.room == 0   ? std::vector<std::string>{"sealOuterGate();",
                                                     "if (moduleInstalled) {",
                                                     "    for (int i=0; i<3; ++i) {",
                                                     "        ventPulse();",
                                                     "    }",
                                                     "    openDoor();",
                                                     "}"}
        : state.room == 1 ? std::vector<std::string>{"for (int i=0; i<4; ++i) {",
                                                     "    diagnose(i);",
                                                     "    if (diagnosed[i]) {",
                                                     "        activate(i);",
                                                     "    }",
                                                     "}",
                                                     "if (lightingEnabled) {",
                                                     "    disableLighting();",
                                                     "    enableCooling();",
                                                     "}"}
                          : std::vector<std::string>{"if (coolingEnabled) {",
                                                     "    for (int i=0; i<3; ++i) {",
                                                     "        lubricate(i);",
                                                     "        startTurbine(i);",

                                                     "    }",
                                                     "    connectCityGrid();",
                                                     "}"};
    y = 256;
    for (const auto &lineText : example) {
        sf::Text t(lineText, codeFont, 17);
        t.setPosition(669, y);
        t.setFillColor(aqua);
        canvas.draw(t);
        y += 30;
    }
    text("Сдвиг вправо означает: команда внутри for / if.", 665, 594, 12, muted);
    if (button(826, 641, 359, 39, "Вернуться к своей программе"))
        panel = "terminal";
}
// Положение контактов определяет, образуют ли дорожки непрерывное соединение.
void Game::repairPanel() {
    frame("РУЧНОЙ РЕМОНТ / РАСПРЕДЕЛИТЕЛЬ 02",
          "Соберите непрерывный маршрут питания: поверните три мостика в рабочее положение");
    rounded(180, 224, 920, 255, 12, sf::Color(8, 21, 24), sf::Color(92, 180, 167));
    gradient(189, 233, 902, 237, sf::Color(24, 54, 55), sf::Color(8, 21, 24));
    for (float x : {194.f, 1085.f})
        for (float y : {239.f, 464.f})
            screw(x, y);
    line({230, 370}, {270, 370}, sf::Color(139, 86, 43), 8);
    line({410, 370}, {530, 320}, sf::Color(139, 86, 43), 8);
    line({530, 320}, {610, 420}, sf::Color(139, 86, 43), 8);
    line({730, 420}, {810, 370}, sf::Color(139, 86, 43), 8);
    line({930, 370}, {1050, 370}, sf::Color(139, 86, 43), 8);
    for (int i = 0; i < 3; ++i) {
        float x = 340 + i * 260.f;
        rounded(x - 95, 265, 190, 182, 5, sf::Color(15, 19, 17), sf::Color(87, 77, 54));
        text("КОНТАКТ 0" + std::to_string(i + 1), x - 58, 278, 11, muted);
        bool hover = sf::FloatRect(x - 70, 300, 140, 140).contains(mouse);
        if (hover) {
            tooltip =
                "Повернуть контактный мостик на 90°. Линия должна соединить левый и правый выводы.";
            if (clicked)
                contacts[i] = (contacts[i] + 1) % 2;
        }
        for (int j = 0; j < 4; ++j) {
            float yy = 335 + j * 15.f;
            line({x - 80, yy}, {x - 58, yy}, amber, 4);
            line({x + 58, yy}, {x + 80, yy}, amber, 4);
        }
        circle(x, 370, 49, sf::Color(6, 9, 8));
        circle(x, 370, 44, sf::Color(121, 86, 46));
        circle(x, 370, 35, sf::Color(65, 57, 38));
        float a = (contacts[i] + 1) * 3.14159265f / 2;
        sf::Vector2f aa{x - 48 * std::cos(a), 370 - 48 * std::sin(a)},
            bb{x + 48 * std::cos(a), 370 + 48 * std::sin(a)};
        line(aa + sf::Vector2f(0, 4), bb + sf::Vector2f(0, 4), sf::Color(0, 0, 0, 170), 12);
        line(aa, bb, hover ? ivory : amber, 10);
        circle(x - 59, 370, 8, contacts[i] ? aqua : signal);
        circle(x + 59, 370, 8, contacts[i] ? aqua : signal);
        screw(x, 370);
    }
    if (clicked && contacts == std::array<int, 3>{1, 1, 1}) {
        state.world.repaired = true;
        notify("Маршрут питания замкнут. Контакты распределителя восстановлены.");
        panel.clear();
        checkpoint();
        return;
    }
    text("РУЧНОЙ РЕЖИМ · ПОВОРАЧИВАЙТЕ ДИСКИ ДО ГОРИЗОНТАЛЬНОГО СОЕДИНЕНИЯ", 310, 594, 12, amber);
}
// Сначала обрабатываем общие окна. Затем передаём управление панели активной главы.
void Game::modal() {
    if (!chapterPause && !mainMenu && panel == "atlas") {
        atlasOverlay();
        return;
    }
    if (!chapterPause && !mainMenu && panel == "atlasHandbook") {
        handbook();
        return;
    }
    if (!chapterPause && !mainMenu && panel == "atlasRecords") {
        atlasRecords();
        if (button(1030,76,176,35,"К карте")) toggleAtlas();
        return;
    }
    if (!chapterPause && !mainMenu && panel == "atlasInventory") {
        // Родные панели сохраняют механику применения предметов каждой главы.
        if (chapter == 1 || chapter == 5) {
            if (chapter == 1) inventoryPanel();
            else {
                frame("ИНВЕНТАРЬ","АТЛАС / ЦЕНТРАЛЬНЫЙ УЗЕЛ");
                text("Атлас  ·  Служебный планшет",105,220,22,sf::Color::White);
            }
            if (button(1030,76,176,35,"К карте")) toggleAtlas();
        } else {
            const std::string page = chapter == 2 ? "waterInventory" : chapter == 3 ? "bioInventory" : "netInventory";
            panel = page;
            if (chapter == 2) waterModal();
            else if (chapter == 3) bioModal();
            else networkModal();
            if (panel == page) panel = "atlasInventory";
            else if (panel.empty()) panel = "atlas";
        }
        return;
    }
    if (chapterPause) {
        pauseModal();
        return;
    }
    if (mainMenu) {
        menuModal();
        return;
    }
    if (chapter == 5) {
        finalModal();
        return;
    }
    if (chapter == 4) {
        networkModal();
        return;
    }
    if (chapter == 3) {
        bioModal();
        return;
    }
    if (chapter == 2) {
        waterModal();
        return;
    }
    if (panel.empty())
        return;
    if (panel == "terminal")
        terminal();
    else if (panel == "lock")
        cabinet();
    else if (panel == "note")
        notebook();
    else if (panel == "repair")
        repairPanel();
    else if (panel == "reserve")
        cabinetContents();
    else if (panel == "programHelp")
        programHelp();
    else if (panel == "fuse")
        fusePanel();
    else if (panel == "inventory")
        inventoryPanel();
    else if (panel == "journal")
        journalPanel();
    else if (panel == "controls")
        controlsPanel();
    else if (panel == "manual") {
        frame("РЕГЛАМЕНТ БЕЗОПАСНОГО ПУСКА", "ГЕНЕРАТОРНЫЙ ЗАЛ / обслуживающий персонал");
        for (int i = 0; i < 3; ++i) {
            float y = 229 + i * 108.f;
            circle(180, y + 14, 22, amber);
            text(std::to_string(i + 1), 173, y, 21, black);
            wrapped(i == 0 ? "Проверить охлаждение: if (coolingEnabled)."
                    : i == 1
                        ? "Для каждой из трёх турбин сначала подать масло, затем выполнить пуск."
                        : "После синхронизации всех турбин подключить городскую сеть.",
                    230, y - 1, 850, 21, ivory);
        }
        text("СНАЧАЛА — БЕЗОПАСНАЯ ПРОВЕРКА. ПОТОМ — ЗАПУСК.", 230, 592, 13, amber);
    } else if (panel == "lose") {
        box(0, 0, 1280, 800, sf::Color(6, 4, 3, 215));
        gradient(0, 400, 1280, 400, sf::Color::Transparent, sf::Color(65, 6, 2, 160));
        text("АВАРИЙНОЕ ОТКЛЮЧЕНИЕ", 420, 167, 12, amber);
        text("ИМПУЛЬС ПОТЕРЯН", 371, 222, 43, ivory);
        text("Стабильность контура упала до нуля.", 420, 319, 20, muted);
        text("Начните главу заново и проверяйте программу перед запуском.", 300, 367, 17, muted);
        if (button(420, 440, 440, 50, "Повторить первую главу"))
            newGame();
    } else if (panel == "win")
        finale();
    if (panel != "note" && panel != "win" && panel != "lose") {
        rounded(42, 726, 1196, 34, 4, sf::Color(12, 15, 15, 225));
        text(message, 57, 735, 13, muted);
    }
    if (!applying && panel != "win" && panel != "lose" && button(1133, 76, 88, 34, "Закрыть")) {
        if (panel == "programHelp")
            panel = "terminal";
        else
            panel.clear();
        simulating = false;
    }
}
// Время после подключения генераторов определяет очередность зажигания районов города.
void Game::finale() {
    const float t = finaleTime;
    auto ease = [](float v) {
        v = std::clamp(v, 0.f, 1.f);
        return v * v * (3 - 2 * v);
    };
    float power = ease((t - 1.4f) / 6.f), title = ease((t - 8.f) / 1.5f);
    gradient(0, 0, 1280, 800, sf::Color(5, 10, 19),
             sf::Color(static_cast<sf::Uint8>(30 + power * 13),
                       static_cast<sf::Uint8>(34 + power * 10), 41));
    glow(880, 400, 410, sf::Color(211, 134, 70, static_cast<sf::Uint8>(power * 24)));
    circle(1062, 160, 36, sf::Color(134, 150, 155, 45));
    circle(1048, 151, 34, sf::Color(8, 14, 22));
    for (int i = 0; i < 70; ++i) {
        float x = float((i * 173 + 37) % 1280), y = float((i * 79 + 31) % 300);
        circle(x, y, i % 4 == 0 ? 1.2f : .65f,
               sf::Color(166, 181, 189, static_cast<sf::Uint8>(35 + (i * 17) % 65)));
    }
    for (int layer = 0; layer < 3; ++layer) {
        int spacing = layer == 0 ? 73 : layer == 1 ? 109 : 157;
        for (int i = 0; i < 1280 / spacing + 2; ++i) {
            float x = float(i * spacing - 28), base = 425.f + layer * 67,
                  h = 70.f + float((i * 47 + layer * 31) % 123), w = float(spacing - 9);
            sf::Color wall(static_cast<sf::Uint8>(17 + layer * 3),
                           static_cast<sf::Uint8>(25 + layer * 2),
                           static_cast<sf::Uint8>(32 + layer * 2));
            box(x, base - h, w, h, wall);
            box(x + 5, base - h - 8, w - 10, 8, sf::Color(24, 32, 38));
            line({x + w * .55f, base - h - 8}, {x + w * .55f, base - h - 29}, sf::Color(44, 52, 57),
                 1);
            for (int row = 0; row < int(h / 18) - 1; ++row)
                for (int col = 0; col < int(w / 14) - 1; ++col) {
                    float wx = x + 10 + col * 14.f, wy = base - h + 14 + row * 18.f;
                    float start =
                        1.7f + float((i * 13 + layer * 19) % 45) * .09f + col * .06f + row * .045f;
                    float light = ease((t - start) / .65f);
                    bool occupied = (i * 7 + row * 3 + col * 11) % 9 != 0;
                    box(wx, wy, 5, 8, sf::Color(32, 40, 45));
                    if (occupied && light > 0) {
                        box(wx, wy, 5, 8,
                            sf::Color(255, 202, 121, static_cast<sf::Uint8>(light * 220)));
                        if (layer == 2)
                            glow(wx + 2, wy + 4, 13,
                                 sf::Color(255, 179, 79, static_cast<sf::Uint8>(light * 24)));
                    }
                }
        }
    }
    gradient(0, 380, 1280, 270, sf::Color::Transparent, sf::Color(27, 35, 40, 150));
    box(360, 471, 560, 161, sf::Color(19, 25, 28));
    rounded(326, 427, 628, 64, 25, sf::Color(40, 46, 46), sf::Color(66, 70, 65));
    for (int i = 0; i < 3; ++i) {
        float x = 417 + i * 176.f;
        rounded(x, 399, 79, 216, 26, sf::Color(29, 36, 39), sf::Color(72, 73, 63));
        rounded(x + 9, 416, 61, 184, 22, sf::Color(13, 22, 27));
        float light = ease((t - 1 - i * .55f) / 1.3f);
        rounded(x + 17, 434, 45, 132, 18,
                sf::Color(255, 196, 111, static_cast<sf::Uint8>(light * 205)));
        glow(x + 39, 494, 86, sf::Color(255, 161, 59, static_cast<sf::Uint8>(light * 36)));
        for (int r = 0; r < 5; ++r)
            box(x + 9, 451 + r * 26.f, 61, 4, sf::Color(32, 39, 39));
    }
    box(311, 613, 659, 19, sf::Color(63, 61, 50));
    line({340, 636}, {936, 636}, sf::Color(220, 172, 99, static_cast<sf::Uint8>(power * 170)), 2);
    for (int i = 0; i < 5; ++i) {
        float x = 154 + i * 241.f;
        float light = ease((t - 3 - i * .5f) / .8f);
        line({x, 577}, {x, 697}, sf::Color(48, 54, 53), 4);
        line({x, 577}, {x + 28, 577}, sf::Color(66, 68, 61), 3);
        circle(x + 28, 580, 4, sf::Color(255, 217, 153, static_cast<sf::Uint8>(50 + light * 205)));
        glow(x + 28, 584, 67, sf::Color(255, 190, 92, static_cast<sf::Uint8>(light * 46)));
    }
    gradient(0, 635, 1280, 165, sf::Color(8, 15, 21, 100), sf::Color(3, 7, 12, 240));
    box(0, 0, 1280, 68, sf::Color(0, 0, 0, 230));
    box(0, 738, 1280, 62, sf::Color(0, 0, 0, 230));
    text("OUT OF CODE / ГОРОДСКАЯ ЭНЕРГОСИСТЕМА", 37, 27, 11, muted);
    text(t < 3   ? "ПОДКЛЮЧЕНИЕ ГОРОДСКОЙ СЕТИ…"
         : t < 7 ? "ВОССТАНОВЛЕНИЕ ПИТАНИЯ РАЙОНОВ…"

                 : "ЭНЕРГОСНАБЖЕНИЕ ВОССТАНОВЛЕНО",
         37, 753, 12, amber);
    box(37, 780, 1206, 2, sf::Color(52, 46, 38));
    box(37, 780, 1206 * power, 2, amber);
    if (title > 0) {
        auto a = static_cast<sf::Uint8>(255 * title);
        gradient(0, 110, 1280, 265, sf::Color(3, 7, 12, static_cast<sf::Uint8>(title * 175)),
                 sf::Color::Transparent);
        centered("ГЛАВА 1 ПРОЙДЕНА", 141, 19, sf::Color(212, 79, 63, a));
        centered("ПЕРВЫЙ ИМПУЛЬС", 188, 55, sf::Color(242, 232, 210, a));
        centered("Город снова дышит светом.", 264, 21, sf::Color(233, 216, 186, a));
        centered("СТАБИЛЬНОСТЬ КОНТУРА: " + std::to_string(state.stability) + "%", 302, 12,
                 sf::Color(183, 179, 160, a));
    }
    if (t >= 10) {
        if (button(650, 668, 470, 44, "Дальше · Глава 2 — Чистый поток"))
            startWater();
        if (button(170, 668, 370, 44, "Повторить первую главу"))
            newGame();
    } else
        text("ПРОБЕЛ — ПРОПУСТИТЬ АНИМАЦИЮ", 958, 29, 10, muted);
    if (t < .65f)
        box(0, 0, 1280, 800,
            sf::Color(0, 0, 0, static_cast<sf::Uint8>((1 - ease(t / .65f)) * 255)));
}
void Game::centered(const std::string &s, float y, unsigned size, sf::Color c) {
    sf::Text t(safeText(s), size >= 25 ? headingFont : font, size);
    auto r = t.getLocalBounds();
    t.setPosition(640.f - r.width * .5f - r.left, y);
    t.setFillColor(c);
    canvas.draw(t);
}
void Game::chapterCard() {
    if (chapter == 4) {
        networkCard();
        return;
    }
    if (chapter == 3) {
        bioCard();
        return;
    }
    if (chapter == 2) {
        waterCard();
        return;
    }
    box(0, 0, 1280, 800, sf::Color(3, 3, 5));
    float opacity = std::clamp(intro / .55f, 0.f, 1.f);
    auto white = sf::Color(244, 241, 236, static_cast<sf::Uint8>(opacity * 255));
    auto red = sf::Color(197, 40, 45, static_cast<sf::Uint8>(opacity * 255));
    centered("ГЛАВА 01", 206, 16, red);
    line({573, 257}, {707, 257}, red, 2);
    centered("ПЕРВЫЙ", 292, 73, white);
    centered("ИМПУЛЬС", 374, 73, red);
    centered("Э Н Е Р Г О С Н А Б Ж Е Н И Е", 498, 13,
             sf::Color(159, 156, 155, static_cast<sf::Uint8>(opacity * 255)));
    float progress = std::clamp(intro / 3.4f, 0.f, 1.f);
    box(521, 574, 238, 2, sf::Color(52, 34, 35));
    box(521, 574, 238 * progress, 2, red);
    centered("ПРОБЕЛ — ПРОПУСТИТЬ", 736, 10, sf::Color(98, 95, 96));
}
bool Game::speechActive() const {
    return chapter == 1 ? broadcast.active : chapter == 2 ?
        (water.announcements.active || water.restoredAnnouncements.active || water.archivePlaying || water.chatting) :
        chapter == 3 ? bio.radio.active : chapter == 4 ? net.radio.active : false;
}
// Обновляем время показа реплик и учитываем занятость экрана диалогом или открытой панелью.
void Game::updateTextFlow(float dt) {
    if (speechActive() || !panel.empty()) {
        helpIdle = 0;
        return;
    }
    thoughtTime = std::max(0.f, thoughtTime - dt);
    bool moving = !testMode && (sf::Keyboard::isKeyPressed(sf::Keyboard::W) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::A) || sf::Keyboard::isKeyPressed(sf::Keyboard::S) ||
        sf::Keyboard::isKeyPressed(sf::Keyboard::D));
    helpIdle = thoughtTime > 0 || moving ? 0 : helpIdle + dt;
}
// Переводим доли исходного изображения в пиксели и растягиваем выбранный фрагмент до размера области.
void Game::imageRegion(const sf::Texture &texture, sf::FloatRect uv, float x, float y, float w, float h, sf::Color tint) {
    auto size = texture.getSize();
    if (!size.x || !size.y) return;
    sf::IntRect area(int(uv.left*size.x),int(uv.top*size.y),int(uv.width*size.x),int(uv.height*size.y));
    sf::Sprite sprite(texture,area);
    sprite.setColor(tint);
    float scale = std::min(w/area.width,h/area.height);
    sprite.setScale(scale,scale);
    sprite.setPosition(x+(w-area.width*scale)/2,y+(h-area.height*scale)/2);
    canvas.draw(sprite);
}
// По номеру кадра находим строку и столбец на листе изображений механизма.
void Game::imageState(const sf::Texture &texture, int frameIndex, int cols, int rows,
                      float x, float y, float w, float h, sf::Color tint) {
    imageRegion(texture,{float(frameIndex%cols)/cols,float(frameIndex/cols)/rows,1.f/cols,1.f/rows},x,y,w,h,tint);
}
void Game::beginRoomFade(std::function<void()> action) {
    if(roomFadeClock>=0) return;
    roomFadeAction=std::move(action);roomFadeClock=0;clicked=false;
}
// Меняем помещение в момент затемнения, чтобы скрыть перестановку камеры и объектов.
void Game::updateRoomFade(float dt) {
    if(roomFadeClock<0) return;
    roomFadeClock+=dt;
    if(roomFadeClock>=.30f && roomFadeAction) {auto action=std::move(roomFadeAction);roomFadeAction={};action();}
    if(roomFadeClock>=.65f) roomFadeClock=-1;
}
void Game::drawRoomFade() {
    if(roomFadeClock<0)return;
    float a=roomFadeClock<.30f?roomFadeClock/.30f:(.65f-roomFadeClock)/.35f;
    box(0,0,1280,800,sf::Color(0,0,0,sf::Uint8(255*std::clamp(a,0.f,1.f))));
}
// По прогрессу выбираем следующую цель и находим её координаты для подсветки в комнате.
void Game::drawGuidance() {
    if (mainMenu || chapterPause || !panel.empty()) return;
    bool busy=chapter==1?(applying||simulating):chapter==2?(water.running||water.pumpRunning):
        chapter==3?(bio.running||bio.robotRunning):chapter==4?(net.running||net.robotRunning):false;
    if (busy) {
        rounded(25,104,745,65,8,sf::Color(3,12,17,205),sf::Color(160,133,70,150));
        text("ПРОГРАММА ВЫПОЛНЯЕТСЯ",40,113,10,sf::Color(244,205,112));
        text("Дождитесь результата выполнения команд.",40,136,17,sf::Color(238,239,225));
        return;
    }
    Point3 point{};
    std::string goal;
    bool found=false;
    if (chapter==1 && !state.won) {
        int kind=2;
        if (state.room==0) {
            kind=!state.notebook?-1:!state.cabinet?0:!state.panelClosed()?1:!state.world.opened?2:3;
            goal=!state.notebook?"Осмотрите блокнот на столе слева":!state.cabinet?"Откройте шкаф резерва по коду из блокнота":
                !state.panelClosed()?"Замените модуль и закрепите крышку электрощитка":!state.world.opened?"Терминал справа: программа открытия шлюза":"Пройдите в следующую комнату через правую дверь";
        } else if (state.room==1) {
            kind=!state.world.repaired?4:!state.world.cooling?2:3;
            goal=!state.world.repaired?"Восстановите контакты распределителя":!state.world.cooling?"Терминал справа: включите охлаждение":"Охлаждение работает. Пройдите через правую дверь";
        } else {
            kind=!regulationViewed?6:2;
            goal=!regulationViewed?"Прочитайте регламент на пюпитре слева":"Терминал справа: подготовьте и запустите турбины";
        }
        if (state.room==0 && state.cabinet && !state.tabletTaken) {
            kind=0;
            goal="Забрать планшет техника из шкафа резерва";
        }
        for (const auto &o:objects) {
            auto d=dynamic_cast<const Device *>(o.get());
            auto c=dynamic_cast<const Collectible *>(o.get());
            if ((d && d->kind==kind) || (kind==-1 && c && !c->secret)) { point=targetPoint(*o); found=true; break; }
        }
    } else if (chapter==2 && !water.state.lift) {
        int id=waterHintTarget();
        if (id>=0) {point=waterPoint(id);goal=waterObjective();found=true;}
    } else if (chapter==3 && !bio.state.city) {
        point=bioPoint(bioHintTarget());goal=bioObjective();found=true;
    } else if (chapter==4 && !net.state.city) {
        const auto &s=net.state;
        int id=!s.note?0:s.room==0?(!s.spare && s.repairStage<3?2:s.repairStage<3?1:!s.receiving?6:3):
            s.room==1?(!s.isolated?4:!s.connector?5:!s.linked?6:3):8;
        point=networkPoint(id);goal=networkObjective();found=true;
    } else if (chapter==5 && !finalState.city && !finalState.running && finalState.arrival>=2.5f) {
        const Point3 stations[]={{-4.5f,1.5f,.12f},{-2.6f,1.5f,.12f},{2.8f,1.5f,.12f},{4.6f,1.5f,.12f}};
        point={0,2.25f,.16f};found=true;
        for (int id=0;id<4;++id) if (!finalState.connected[id]) {point=stations[id];break;}
    }
    if (!found) return;
    const sf::Color gold(244,205,112), white(238,239,225);
    if (!goal.empty()) {
        rounded(25,104,745,72,8,sf::Color(3,12,17,205),sf::Color(160,133,70,150));
        text("СЛЕДУЮЩИЙ ШАГ",40,113,10,gold);
        wrapped(goal,40,133,710,17,white);
    }
    float dx=point.x-camera.x,dy=point.y-camera.y,dz=point.z-camera.z;
    float forward=std::sin(camera.yaw)*dx-std::cos(camera.yaw)*dz;
    float depth=dy*std::sin(camera.pitch)+forward*std::cos(camera.pitch);
    float side=std::cos(camera.yaw)*dx+std::sin(camera.yaw)*dz;
    float vertical=dy*std::cos(camera.pitch)-forward*std::sin(camera.pitch);
    float sx=640,sy=400;
    if (depth>.2f) {sx=640+side/depth*785;sy=400-vertical/depth*785;}
    else {sx=side>=0?1240.f:40.f;sy=400;}
    bool outside=depth<=.2f || sx<55 || sx>1225 || sy<200 || sy>675;
    float x=std::clamp(sx,55.f,1225.f),y=std::clamp(sy,200.f,675.f);
    float pulseClock=chapter==2?water.clock:chapter==3?bio.clock:chapter==4?net.clock:elapsed;
    float pulse=.5f+.5f*std::sin(pulseClock*3.5f);
    glow(x,y,35+8*pulse,sf::Color(244,205,112,35));
    sf::CircleShape ring(16+3*pulse,40);
    ring.setOrigin(ring.getRadius(),ring.getRadius());ring.setPosition(x,y);
    ring.setFillColor(sf::Color(0,0,0,100));ring.setOutlineThickness(2);ring.setOutlineColor(gold);canvas.draw(ring);
    if (outside) {
        float ax=sx-640,ay=sy-400,len=std::sqrt(ax*ax+ay*ay);
        if (len<1) {ax=1;ay=0;len=1;}
        ax/=len;ay/=len;
        sf::ConvexShape arrow(3);
        arrow.setPoint(0,{x+ax*12,y+ay*12});arrow.setPoint(1,{x-ax*7-ay*7,y-ay*7+ax*7});
        arrow.setPoint(2,{x-ax*7+ay*7,y-ay*7-ax*7});arrow.setFillColor(gold);canvas.draw(arrow);
        text("ОБЪЕКТ ЗА КРАЕМ ЭКРАНА",std::clamp(x-78,32.f,1045.f),y+27,10,gold);
    } else text(camera.targets(point,chapter==5?(finalState.nextStation==4?2.5f:2.25f):3.5f)?"E":"·",x-5,y-9,14,white);
}
// Переводим точку предмета из комнаты в координаты экрана. Предметы за камерой подсвечивать не нужно.
void Game::drawItemGlow(Point3 p) {
    if (camera.distance(p) > 4.f) return;
    float dx=p.x-camera.x, dy=p.y-camera.y, dz=p.z-camera.z;
    float forward=std::sin(camera.yaw)*dx-std::cos(camera.yaw)*dz;
    float depth=dy*std::sin(camera.pitch)+forward*std::cos(camera.pitch);
    if (depth <= .2f) return;
    float side=std::cos(camera.yaw)*dx+std::sin(camera.yaw)*dz;
    float vertical=dy*std::cos(camera.pitch)-forward*std::sin(camera.pitch);
    float x=640+side/depth*785, y=400-vertical/depth*785;
    if (x>30 && x<1250 && y>100 && y<715)
        glow(x,y,24,sf::Color(100,220,190,24));
}
// Пока звучит речь или открыто окно, мысль скрыта. Высота плашки зависит от длины текста.
void Game::drawHeroThought() {
    if (thoughtTime <= 0 || speechActive() || !panel.empty()) return;
    const int lines = std::clamp(int((thought.size() + 50) / 51), 1, 5);
    const float height = 34.f + lines * 25.f, top = 704.f - height;
    rounded(288, top, 704, height, 10, sf::Color(0, 0, 0, 190));
    text("МЫСЛИ", 309, top + 10, 9, sf::Color(160, 180, 180));
    wrapped("«" + thought + "»", 309, top + 27, 662, 17, sf::Color(240, 242, 237));
}
bool Game::chapterEscape(const sf::Event &e) {
    if (panel.rfind("atlas", 0) == 0) {
        if (panel == "atlasHandbook") handbookEvent(e);
        if (e.type == sf::Event::KeyPressed) {
            if (e.key.code == sf::Keyboard::Escape || e.key.code == sf::Keyboard::T) {
                if (panel == "atlasHandbook" && manualZoom) manualZoom = false;
                else toggleAtlas();
                return true;
            }
            if (e.key.code != sf::Keyboard::F11 && !(e.key.alt && e.key.code == sf::Keyboard::Enter))
                return true;
        }
    }
    if (e.type == sf::Event::KeyPressed || e.type == sf::Event::MouseButtonPressed)
        helpIdle = 0;
    // Дальше читаем код клавиши только у событий нажатия клавиатуры.
    if (e.type != sf::Event::KeyPressed || e.key.code != sf::Keyboard::Escape || mainMenu ||
        !panel.empty())
        return false;
    if (chapter == 1 && broadcast.active) {
        broadcast.stop();
        cursorFree = false;
        return true;
    }
    chapterPause = true;
    pauseCursor = cursorFree;
    cursorFree = true;
    dragging = false;
    mouseCaptured = false;
    clicked = false;
    window.setMouseCursorGrabbed(false);
    window.setMouseCursorVisible(true);
    return true;
}
void Game::pauseEvent() {
    clicked = released = false;
    sf::Event e;
    while (window.pollEvent(e)) {
        // Закрытие окна обрабатываем независимо от того, какая панель сейчас открыта.
        if (e.type == sf::Event::Closed) {
            window.close();
            return;
        }
        if (e.type == sf::Event::Resized)
            window.setView(fittedView({e.size.width, e.size.height}));
        if (e.type == sf::Event::LostFocus)
            focused = false;
        if (e.type == sf::Event::GainedFocus)
            focused = true;
        if (e.type == sf::Event::KeyPressed && e.key.code == sf::Keyboard::Escape) {
            chapterPause = false;
            cursorFree = pauseCursor;
            clicked = false;
            return;
        }
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left)
            clicked = true;
    }
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
}
void Game::pauseModal() {
    box(0, 0, 1280, 800, sf::Color(0, 0, 0, 175));
    rounded(320, 230, 640, 330, 14, sf::Color(9, 18, 23, 250), sf::Color(90, 150, 145));
    centered("ВЫЙТИ ИЗ ГЛАВЫ?", 285, 30, sf::Color(240, 237, 226));
    centered("Вернуться в главное меню?", 345, 19, sf::Color(185, 195, 193));
    if (chapter == 5)
        centered("При новом входе пятая глава начнётся заново.", 385, 14, sf::Color(185, 195, 193));
    if (button(355, 460, 270, 52, "Остаться [Esc]")) {
        chapterPause = false;
        cursorFree = pauseCursor;
        clicked = false;
    }
    if (button(655, 460, 270, 52, "Да, в главное меню")) {
        if (chapter == 1)
            autosave(true);
        else if (chapter == 2)
            saveWater();
        else if (chapter == 3)
            saveBio();
        else if (chapter == 4)
            saveNetwork();
        chapterPause = false;
        mainMenu = true;
        menuPage = 0;
        panel.clear();
        cursorFree = true;
        clicked = false;
        news.stop();
        radio.stop();
        water.voice.stop();
        bio.voice.stop();
        net.voice.stop();
    }
}

} 
