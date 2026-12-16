// Логика финальной главы: четыре цветных контура, центральный процессор и завершающая сцена.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <algorithm>
#include <cmath>
namespace ooc {
namespace {
const sf::Color ivory(239, 235, 222), muted(153, 165, 164), red(207, 61, 54), amber(224, 165, 77),
    aqua(100, 210, 195);
}
// Подготавливаем ресурсы главы и сбрасываем временные эффекты, чтобы не перенести их из предыдущей сцены.
void Game::startFinalChapter() {
    mainMenu = false;
    for (int i = 0; i < 4; ++i) {
        if (!finalRooms[i].loadFromFile("assets/chapter5final/room-state-" + std::to_string(i) +

".png"))
            throw std::runtime_error("Missing final room lighting state");
        finalRooms[i].setSmooth(true);
    }
    for (int i = 0; i < 6; ++i) {
        if (!finalSlides[i].loadFromFile("assets/chapter5final/epilogue/" + std::to_string(i) +
                                         ".png"))
            throw std::runtime_error("Missing epilogue slide " + std::to_string(i));
        finalSlides[i].setSmooth(true);
    }
    chapter = 5;
    window.setTitle("OUT OF CODE | Глава 05 — Центральный процессор");
    net.voice.stop();
    net.radio.stop();
    water.voice.stop();
    bio.voice.stop();
    finalState = {};
    finalState.arrival=2.5f;
    editor = {};
    panel.clear();
    cursorFree = false;
    mouseCaptured = false;
    intro = 4;
    thoughtTime = notificationTime = 0;
    elapsed = 0;
    camera = {};
    camera.x = 0;
    camera.y = 1.7f;
    camera.z = 7.05f;
    camera.yaw = camera.pitch = 0;
    think(
        "Вот он... Центральный процессор. Столько аварийных комнат — и все линии сходятся здесь.");
    finalState.thoughts = {

"Пока только аварийный свет. Само ядро молчит. Но мы уже вернули городу энергию, воду, воздух и связь.",
        "Осталось подключить четыре системы к процессору. Подойду к пультам и подам сигналы в центральную шину."};
    if (!testMode && loadingClock<0) {
        finalCard();
        canvas.display();
        window.clear();
        window.draw(sf::Sprite(canvas.getTexture()));
        window.display();
    }
}
void Game::finalCard() {
    canvas.clear(sf::Color(3, 5, 8));
    float p = .78f;
    centered("ГЛАВА 05", 182, 15, sf::Color(206, 61, 55, static_cast<sf::Uint8>(255 * p)));
    centered("ЦЕНТРАЛЬНЫЙ", 268, 56, sf::Color(244, 241, 235, static_cast<sf::Uint8>(255 * p)));
    centered("КОНТУР", 336, 56, sf::Color(206, 61, 55, static_cast<sf::Uint8>(255 * p)));
    centered("С И Н Х Р О Н И З А Ц И Я   Г О Р О Д А", 426, 12, muted);
    box(470, 520, 340, 2, sf::Color(64, 70, 72));
    box(470, 520, 265, 2, red);
    centered("ИНИЦИАЛИЗАЦИЯ ЦЕНТРАЛЬНОГО ЯДРА", 560, 11, muted);
}
// По направлению взгляда и расстоянию определяем доступный для взаимодействия объект.
int Game::finalTarget() const {
    if (finalState.city || finalState.running || finalState.arrival < 2.5f)
        return -1;
    const Point3 points[] = {
        {-4.5f, 1.5f, .12f}, {-2.6f, 1.5f, .12f}, {2.8f, 1.5f, .12f}, {4.6f, 1.5f, .12f}};
    int hit = -1;
    float best = 2.25f;
    for (int i = 0; i < 4; ++i)
        if (!finalState.connected[i] && camera.targets(points[i], 2.25f) &&
            camera.distance(points[i]) < best) {
            best = camera.distance(points[i]);
            hit = i;
        }
    if (finalState.nextStation == 4 && camera.targets({0, 2.25f, .16f}, 2.5f))
        return 5;
    return hit;
}
// Номер выбранного объекта определяет действие. Доступность проверяем по прогрессу главы.
void Game::finalUse(int target) {
    if (target < 0 || finalState.city || finalState.running || finalState.arrival < 2.5f)
        return;
    if (target < 4 && !finalState.connected[target]) {
        finalState.connected[target] = true;
        ++finalState.nextStation;
        const char *names[] = {"Энергия подключена", "Вода подключена", "Воздух подключён",
                               "Сеть подключена"};
        notify(names[target]);
        const char *lines[] = {
            "Есть питание. По жёлтой линии пошёл ток... Теперь лампы уже не погаснут.",
            "Вода подключена. Слышно, как оживают насосы. Ещё одна система снова стала частью города.",
            "Воздух пошёл. Этот ровный гул вентиляции... Раньше я бы его даже не заметил.",
            "Связь установлена. Теперь процессор увидит все районы Nova, а не отдельные аварийные сигналы."};
        finalState.thoughts.clear();
        think(lines[target]);
        if (finalState.nextStation == 4)
            finalState.thoughts.push_back(
                "Все четыре подключения на месте. Комната ожила. Остался последний шаг — запустить центральный процессор.");
    } else if (target == 5 && finalState.nextStation == 4) {
        for (float q : finalState.charge)
            if (q < 1.f)
                return;
        finalState.running = true;
        finalState.sequence = 0;
        notificationTime = 0;
        finalState.thoughts.clear();
        think("Все системы готовы. Запускаю... Только бы они удержались вместе.");
    }
}
void Game::finalButton(float x, float y, float w, float h, const std::string &label, bool enabled,
                       std::function<void()> action) {
    const bool hover = enabled && sf::FloatRect(x, y, w, h).contains(mouse);
    rounded(x, y, w, h, 9, hover ? sf::Color(29, 33, 36) : sf::Color(0, 0, 0, 165),
            hover ? red : sf::Color(255, 255, 255, 65));
    text(label, x + 18, y + 12, 14, enabled ? ivory : muted);
    if (hover && clicked)
        action();
}
// Имя открытой панели определяет, какое оборудование показать крупным планом и где обрабатывать щелчки.
void Game::finalModal() {
    if (panel == "finalControls" || panel == "finalInventory" || panel == "finalJournal") {
        frame(panel == "finalControls"    ? "УПРАВЛЕНИЕ"
              : panel == "finalInventory" ? "ИНВЕНТАРЬ"

                                          : "ЖУРНАЛ",
              "Центральный процессор");
        wrapped(
            panel == "finalControls"

                ? "WASD — движение. Мышь или стрелки — обзор. E или левая кнопка мыши — взаимодействие. Esc / Tab — освободить курсор. I — инвентарь. J — журнал. T — планшет «Атлас». F11 — полный экран."
            : panel == "finalInventory"
                ? "Для подключения не нужны дополнительные предметы. Системы восстановлены в предыдущих главах."
                : "Подключите энергию, воду, воздух и сеть. После четырёх подключений запустите процессор.",
            100, 240, 1050, 24, ivory);
        finalButton(480, 600, 320, 48, "В ГЛАВНОЕ МЕНЮ", true, [&] {
            mainMenu = true;
            menuPage = 0;
            panel.clear();
        });
    } else if (panel == "finalWin") {
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, 180));
        centered("Игра пройдена", 270, 48, ivory);
        centered("Nova ожила. Все системы города восстановлены.", 350, 22, aqua);
        finalButton(370, 470, 260, 48, "В ГЛАВНОЕ МЕНЮ", true, [&] {
            mainMenu = true;
            menuPage = 0;
            panel.clear();
        });
        finalButton(650, 470, 260, 48, "ВЫХОД", true, [&] { window.close(); });
    }
}
// Сохраняем номер следующего слайда до окончания перехода, чтобы повторный ввод не пропустил кадр.
void Game::finalAdvanceSlide() {
    if (!finalState.city || !panel.empty() || finalState.nextSlide >= 0)
        return;
    finalState.nextSlide = finalState.slide + 1;
    finalState.slideFade = 0;
}
// Собираем изображение комнаты по текущему состоянию оборудования и положению камеры.
void Game::finalOverlayScene() {
    canvas.clear(sf::Color::Black);
    auto draw = [&](int index, float alpha) {
        if (index >= 6)
            return;
        const auto size = finalSlides[index].getSize();
        sf::Sprite photo(finalSlides[index]);
        float scale = std::min(1280.f / size.x, 800.f / size.y);
        photo.setScale(scale, scale);
        photo.setPosition((1280 - size.x * scale) * .5f, (800 - size.y * scale) * .5f);
        photo.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)));
        canvas.draw(photo);
        if (index == 3) {
            box(48, 648, 1184, 94, sf::Color(0, 0, 0, 165));
            text("Уважаемые жители и гости города Нова.", 70, 659, 22, ivory);
            text("Электро-, водо- и воздухоснабжение в городе восстановлено.", 70, 697, 22, ivory);
        } else if (index == 5) {
            box(48, 684, 1184, 58, sf::Color(0, 0, 0, 165));
            text("Город Нова вновь ожил", 70, 697, 26, ivory);
        }
    };
    float t = finalState.nextSlide >= 0 ? std::clamp(finalState.slideFade / .85f, 0.f, 1.f) : 0;
    float eased = t * t * (3 - 2 * t);
    int shown = finalState.nextSlide >= 0 && finalState.nextSlide < 6 && eased >= .5f
                    ? finalState.nextSlide

: finalState.slide;
    draw(shown, 1.f);
    if (finalState.nextSlide >= 0) {
        float darkness = finalState.nextSlide == 6 ? eased : 1.f - std::abs(2.f * eased - 1.f);
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, static_cast<sf::Uint8>(255 * darkness)));
    }
    if (panel.empty()) {
        box(492, 755, 296, 27, sf::Color(0, 0, 0, 110));
        centered("ПРОБЕЛ — ДАЛЕЕ", 762, 12, sf::Color(235, 235, 235, 190));
    }
}
// Поверх сцены выводим состояние главы и доступные действия. Открытая панель меняет доступность элементов.
void Game::finalHud() {
    if (finalState.city)
        return;
    circle(640, 400, 2, ivory);
    text("ГЛАВА 05", 34, 28, 10, red);
    text("ЦЕНТРАЛЬНЫЙ КОНТУР", 34, 49, 22, ivory);
    text("ЯДРО КОМПЛЕКСА", 34, 76, 10, muted);
    rounded(1040, 25, 207, 58, 8, sf::Color(0, 0, 0, 175), sf::Color(255, 255, 255, 45));
    text("СТАБИЛЬНОСТЬ", 1056, 37, 10, ivory);
    text(std::to_string(finalState.stability) + "%", 1175, 34, 18,
         finalState.stability > 40 ? aqua : red);
    if (panel.empty() && !finalState.city) {
        std::string task = finalState.running ? "Запуск процессора — дождитесь самодиагностики"

                           : finalState.nextStation < 4
                               ? "Подключить энергию, воду, воздух и сеть: " +
                                     std::to_string(finalState.nextStation) + " / 4"
                               : "Включить центральный процессор";
        rounded(24, 106, 680, 55, 10, sf::Color(4, 8, 10, 198), red);
        text("ЗАДАЧА", 37, 115, 9, red);
        text(task, 37, 135, 14, ivory);
        const int target = finalTarget();
        if (target >= 0) {
            const char *names[] = {"Подключить энергию", "Подключить воду", "Подключить воздух",
                                   "Подключить сеть"};
            const char *name = target < 4 ? names[target] : "Запустить процессор";
            rounded(480, 710, 320, 38, 8, sf::Color(0, 0, 0, 185), sf::Color(238, 81, 70, 180));
            text("E", 498, 720, 14, red);
            text(name, 532, 720, 13, ivory);
        }
    }
    drawHeroThought();
    if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0 && panel.empty()) {
        rounded(810, 104, 437, 86, 10, sf::Color(0, 0, 0, 210), sf::Color(255, 255, 255, 48));
        text("СИСТЕМА", 828, 115, 9, muted);
        wrapped(notification, 828, 137, 396, 15, ivory);
    }
}
// Продвигаем таймеры по времени кадра и проверяем, пора ли перейти к следующему этапу.
void Game::finalUpdate(float dt) {
    elapsed += dt;
    updateTextFlow(dt);
    if (thoughtTime <= 0 && !speechActive())
        notificationTime = std::max(0.f, notificationTime - dt);
    if (!focused)
        return;
    // После запуска центрального процессора переходим к завершающим кадрам истории.
    if (finalState.city) {
        walking = false;
        if (finalState.nextSlide >= 0) {
            finalState.slideFade += dt;
            if (finalState.slideFade >= .85f) {
                if (finalState.nextSlide == 6) {
                    finalState.nextSlide = -1;
                    panel = "finalWin";
                } else {
                    finalState.slide = finalState.nextSlide;
                    finalState.nextSlide = -1;
                }
                finalState.slideFade = 0;
            }
        }
        return;
    }
    finalState.arrival += dt;
    float light = 0;
    for (int i = 0; i < 4; ++i) {
        if (finalState.connected[i])
            finalState.charge[i] = std::min(1.f, finalState.charge[i] + dt / 1.7f);
        light += finalState.charge[i];
    }
    finalState.lighting = light / 4.f;
    const float targetBlend = finalState.running
                                  ? 2.f + std::clamp((finalState.sequence - 1.5f) / 2.f, 0.f, 1.f)
                                  : 2.f * finalState.lighting;
    finalState.roomBlend += std::clamp(targetBlend - finalState.roomBlend, -dt * .65f, dt * .65f);
    if (thoughtTime <= 0 && panel.empty() && !finalState.thoughts.empty()) {
        think(finalState.thoughts.front());
        finalState.thoughts.erase(finalState.thoughts.begin());
    }
    if (!finalState.coreSeen && finalState.arrival > 2.5f &&
        camera.targets({0, 2.25f, .16f}, 4.f) && !finalState.running) {
        finalState.coreSeen = true;
        finalState.thoughts.push_back(
            "На экране пока ничего. Он ждёт нас. Подключу все четыре пульта — жёлтый, голубой, зелёный и фиолетовый.");
    }
    if (!finalState.firstHint && elapsed > 28 && finalState.nextStation == 0) {
        finalState.firstHint = true;
        finalState.thoughts.push_back(
            "Нужно подойти ближе к экрану пульта. Одного сигнала с каждого контура будет достаточно.");
    }
    if (finalState.arrival < 2.5f) {
        camera.z = 7.6f - finalState.arrival * .48f;
        return;
    }
    walking = false;
    if (focused && panel.empty() && !cursorFree && !finalState.city && !finalState.running &&
        !testMode) {
        float forward = (sf::Keyboard::isKeyPressed(sf::Keyboard::W) ? 1.f : 0.f) -
                        (sf::Keyboard::isKeyPressed(sf::Keyboard::S) ? 1.f : 0.f);
        float side = (sf::Keyboard::isKeyPressed(sf::Keyboard::D) ? 1.f : 0.f) -
                     (sf::Keyboard::isKeyPressed(sf::Keyboard::A) ? 1.f : 0.f);
        camera.move(forward, side, dt);
        walking = forward != 0 || side != 0;
        if (walking)
            walkPhase += dt * 7.f;
    }
    if (panel.empty() && !cursorFree && !finalState.running && !testMode) {
    }
    if (finalState.running) {
        finalState.sequence += dt;
        if (finalState.sequence > 4.f && finalState.sequence - dt <= 4.f) {
            finalState.thoughts.clear();
            think(
                "Система работает корректно... Получилось. Впервые за всё это время — ни одного аварийного сообщения.");
        }
        if (finalState.sequence >= 10.f) {
            finalState.running = false;
            finalState.city = true;
            finalState.sequence = 0;
            finalState.thoughts.clear();
            thoughtTime = notificationTime = 0;
            panel.clear();
            finalState.slide = 0;
            finalState.nextSlide = -1;
            finalState.slideFade = 0;
        }
    }
}
// Разбираем события окна, затем передаём ввод активной панели или управлению персонажем.
void Game::finalEvent() {
    bool wasCaptured = mouseCaptured;
    clicked = released = false;
    sf::Event event;
    while (window.pollEvent(event)) {
        if (chapterEscape(event))
            continue;
        if (event.type == sf::Event::Closed) {
            window.close();
            return;
        }
        if (event.type == sf::Event::Resized)
            window.setView(fittedView({event.size.width, event.size.height}));
        if (event.type == sf::Event::LostFocus) {
            dragging = false;
            focused = false;
            mouseCaptured = false;
            window.setMouseCursorGrabbed(false);
            window.setMouseCursorVisible(true);
        }
        if (event.type == sf::Event::GainedFocus)
            focused = true;
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left) {
            if (mouseCaptured)
                finalUse(finalTarget());
            else
                clicked = true;
        }
        if (event.type == sf::Event::MouseButtonReleased &&
            event.mouseButton.button == sf::Mouse::Left)
            released = true;
        if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::Space)
            finalState.spaceHeld = false;
        if (event.type != sf::Event::KeyPressed)
            continue;
        if (event.key.code == sf::Keyboard::F11 ||

(event.key.code == sf::Keyboard::Enter && event.key.alt)) {
            toggleFullscreen();
            wasCaptured = false;
            continue;
        }
        if (finalState.city && panel.empty()) {
            if (event.key.code == sf::Keyboard::Space && !finalState.spaceHeld) {
                finalState.spaceHeld = true;
                finalAdvanceSlide();
            }
            continue;
        }
        if (event.key.code == sf::Keyboard::Escape) {
            if (panel == "finalWin") {
                mainMenu = true;
                menuPage = 0;
                panel.clear();
            } else if (!panel.empty()) {
                panel.clear();
                cursorFree = false;
            } else
                cursorFree = !cursorFree;
            continue;
        }
        if (event.key.code == sf::Keyboard::T)
            toggleAtlas();
        if (event.key.code == sf::Keyboard::I)
            panel = panel == "finalInventory" ? "" : "finalInventory";
        if (event.key.code == sf::Keyboard::J)
            panel = panel == "finalJournal" ? "" : "finalJournal";
        if (event.key.code == sf::Keyboard::Space && finalState.arrival < 2.5f)
            finalState.arrival = 2.5f;
        if (event.key.code == sf::Keyboard::Tab && panel.empty())
            cursorFree = !cursorFree;
        if (event.key.code == sf::Keyboard::E && panel.empty())
            finalUse(finalTarget());
    }
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    syncCursor();
    if (mouseCaptured) {
        const auto anchor = window.mapCoordsToPixel({640, 400});
        const auto cursor = sf::Mouse::getPosition(window);
        if (wasCaptured)
            camera.look(float(cursor.x - anchor.x), float(cursor.y - anchor.y));
        sf::Mouse::setPosition(anchor, window);
    }
}
int Game::testFinal(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    auto check = [](bool ok, const char *what) {
        if (!ok)
            throw std::runtime_error(what);
    };
    startFinalChapter();
    check(chapter == 5, "final routing");
    finalUpdate(2.6f);
    // Сохраняем контрольный кадр для визуальной проверки интерфейса после действий теста.
    auto snap = [&](const char *name) {
        scene();
        hud();
        modal();
        canvas.display();
        check(canvas.getTexture().copyToImage().saveToFile((dir / name).string()), "snapshot");
    };
    snap("01-arrival.png");
    camera.x = 0;
    camera.z = 4;
    camera.yaw = 1.5707963f;
    snap("07-right-wall.png");
    camera.yaw = -1.5707963f;
    snap("08-left-wall.png");
    camera.yaw = 3.14159265f;
    snap("09-elevator.png");
    camera.pitch = .78f;
    snap("10-ceiling.png");
    camera.pitch = -.78f;
    snap("11-floor.png");
    camera.pitch = camera.yaw = 0;
    const Point3 points[] = {
        {-4.5f, 1.5f, .12f}, {-2.6f, 1.5f, .12f}, {2.8f, 1.5f, .12f}, {4.6f, 1.5f, .12f}};
    for (int i : {2, 0, 3, 1}) {
        auto p = points[i];
        camera.x = p.x;
        camera.z = p.z + 1.6f;
        camera.aimAt(p);
        check(finalTarget() == i, "station gaze");
        finalUse(finalTarget());
        int n = finalState.nextStation;
        finalUse(i);
        check(finalState.nextStation == n, "duplicate connection");
        finalUpdate(1.8f);
        {
            auto savedCamera = camera;
            camera.x = 0;
            camera.z = 7.05f;
            camera.yaw = camera.pitch = 0;
            snap((std::string("connection-") + std::to_string(n) + ".png").c_str());
            camera = savedCamera;
        }
    }
    check(finalState.nextStation == 4 && finalState.lighting == 1.f, "four connections");
    snap("02-connected.png");
    camera.x = 0;
    camera.z = 2.1f;
    camera.aimAt({0, 2.25f, .16f});
    check(finalTarget() == 5, "core gaze");
    finalUse(5);
    finalUpdate(3);
    finalUpdate(1);
    finalUpdate(1);
    snap("03-processor.png");
    finalUpdate(7.1f);
    check(finalState.city && panel.empty(), "cinematic precedes victory");
    finalUpdate(120);
    check(finalState.slide == 0 && panel.empty(), "slideshow waits for Space");
    snap("slide-0.png");
    for (int i = 1; i <= 6; ++i) {
        finalAdvanceSlide();
        finalAdvanceSlide();
        check(finalState.nextSlide == i, "one pending transition");
        finalUpdate(.425f);
        check(finalState.slide == i - 1, "smooth transition in progress");
        if (i == 3)
            snap("slide-crossfade.png");
        finalUpdate(.43f);
        if (i < 6) {
            check(finalState.slide == i && panel.empty(), "slide order");
            snap((std::string("slide-") + std::to_string(i) + ".png").c_str());
            finalUpdate(30);
            check(panel.empty(), "no automatic advance");
        }
    }
    check(panel == "finalWin", "victory after final Space");
    snap("06-victory.png");
    startFinalChapter();
    check(!finalState.city && finalState.nextStation == 0, "replay reset");
    return 0;
}

} 
