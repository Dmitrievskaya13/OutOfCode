// Главное меню игры: фон города, кнопки, окно «О проекте», листы справочника и подтверждение выхода.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <algorithm>
#include <cmath>
namespace ooc {
namespace {
const sf::Color ivory(239, 235, 222), muted(156, 169, 166), teal(89, 205, 192), red(204, 62, 55),
    amber(224, 162, 70);
}
// Разбираем события окна, затем передаём ввод активной панели или управлению персонажем.
void Game::menuEvent() {
    clicked = false;
    released = false;
    sf::Event event;
    while (window.pollEvent(event)) {
        if (event.type == sf::Event::Closed) {
            window.close();
            return;
        }
        if (event.type == sf::Event::Resized)
            window.setView(fittedView({event.size.width, event.size.height}));
        if (event.type == sf::Event::LostFocus)
            focused = false;
        if (event.type == sf::Event::GainedFocus)
            focused = true;
        if (event.type == sf::Event::MouseButtonPressed &&
            event.mouseButton.button == sf::Mouse::Left)
            clicked = true;
        if (event.type == sf::Event::MouseButtonReleased &&
            event.mouseButton.button == sf::Mouse::Left)
            released = true;
        if (event.type == sf::Event::KeyReleased && event.key.code == sf::Keyboard::Space)
            openingHeld = false;
        if (menuPage == 2)
            handbookEvent(event);
        if (event.type != sf::Event::KeyPressed)
            continue;
        if (event.key.code == sf::Keyboard::F11 ||
            (event.key.code == sf::Keyboard::Enter && event.key.alt)) {
            toggleFullscreen();
            continue;
        }
        if (menuPage == 6) {
            if (event.key.code == sf::Keyboard::Space && !openingHeld) {
                openingHeld = true;
                advanceOpening();
            }
            continue;
        }
        if (menuPage == 2 && event.key.code == sf::Keyboard::Escape) {
            if (manualZoom)
                manualZoom = false;
            else
                menuPage = 0;
            continue;
        }
        if (event.key.code == sf::Keyboard::Escape) {
            menuPage = menuPage == 0 ? 5 : 0;
        }
    }
    mouseCaptured = false;
    window.setMouseCursorGrabbed(false);
    window.setMouseCursorVisible(true);
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
}
// Отслеживаем время перехода, чтобы загрузка новой сцены и её появление происходили по порядку.
void Game::updateLoading(float dt) {
    loadingClock += dt;
    if (loadingClock >= 1.1f && loadingAction >= 0) {
        int action = loadingAction;
        loadingAction = -1;
        if (action == 10) { mainMenu = false; resumeSaved(); }
        else if (action == 11) startOpening();
        else startMenuChapter(action - 20);
    }
    if (loadingClock >= 1.8f) loadingClock = -1;
}
void Game::drawLoading() {
    if (loadingClock < 0) return;
    float opacity = loadingClock < 1.1f ? 1.f : std::clamp((1.8f-loadingClock)/.7f,0.f,1.f);
    box(0,0,1280,800,sf::Color(5,12,18,sf::Uint8(255*opacity)));
    if (loadingClock >= 1.1f) return;
    int frame = int(loadingClock * 10) % 8;
    const int pixels[8][2]={{0,0},{1,0},{2,0},{2,1},{2,2},{1,2},{0,2},{0,1}};
    for (int i=0;i<8;++i) {
        int age = (frame-i+8)%8;
        box(612.f+float(pixels[i][0])*20,334.f+float(pixels[i][1])*20,14,14,
            sf::Color(89,205,192,sf::Uint8(255-age*27)));
    }
    centered("ЗАГРУЗКА", 420, 15, ivory);
}
// Продвигаем таймеры по времени кадра и проверяем, пора ли перейти к следующему этапу.
void Game::menuUpdate(float dt) {
    elapsed += dt;
    if (menuPage == 6 && focused && openingNext >= 0) {
        openingFade += dt;
        if (openingFade >= .85f) {
            if (openingNext == 6) {
                openingNext = -1;
                newGame();
                return;
            }
            openingStep = openingNext;
            openingNext = -1;
            openingFade = 0;
        }
    }
    news.stop();
    radio.stop();
    broadcast.stop();
}
// Возвращаем управление меню и приводим в исходное состояние временные элементы главы.
void Game::openMenu() {
    autosave(true);
    mainMenu = true;
    menuPage = 0;
    panel.clear();
    cursorFree = true;
    mouseCaptured = false;
    window.setMouseCursorGrabbed(false);
    window.setMouseCursorVisible(true);
}
// Передаём выбранный номер главы в соответствующую процедуру запуска.
void Game::startMenuChapter(int target) {
    mainMenu = false;
    menuPage = 0;
    panel.clear();
    cursorFree = false;
    if (target == 1) {
        newGame();
        return;
    }
    if (target == 2) {
        startWater(false);
        return;
    }
    if (target == 3) {
        startBio(false);
        return;
    }
    if (target == 4) {
        startNetwork(false);
        return;
    }
    if (target == 5) {
        startFinalChapter();
        return;
    }
}
void Game::drawMenuButton(float y, const std::string &label, const std::string &description,
                          int action) {
    const sf::FloatRect bounds(104, y, 456, 50);
    const bool enabled = action != 10 || (hasSave || water.resumeAvailable);
    const bool hover = enabled && bounds.contains(mouse);

    (void)description;
    rounded(104, y, 456, 50, 10, hover ? sf::Color(6, 8, 10, 218) : sf::Color(0, 0, 0, 158),
            hover ? sf::Color(203, 69, 60) : sf::Color(255, 255, 255, 54));
    if (hover)
        glow(544, y + 25, 28, sf::Color(204, 62, 55, 42));
    sf::Text menuLabel(safeText(label), codeFont, 17);
    menuLabel.setPosition(126, y + 12);
    menuLabel.setFillColor(enabled ? ivory : sf::Color(110, 119, 124));
    menuLabel.setLetterSpacing(1.04f);
    canvas.draw(menuLabel);
    if (enabled && clicked && hover) {
        if (action == 10 || action == 11 || (action >= 21 && action <= 25)) {
            loadingAction = action;
            loadingClock = 0;
            clicked = false;
        }
        else if (action == 30)
            menuPage = 1;
        else if (action == 31) {
            menuHelpSheet = 0;
            menuPage = 2;
        } else if (action == 32)
            menuPage = 3;
        else if (action == 33)
            menuPage = 4;
        else if (action == 34)
            menuPage = 5;
        else if (action == 35)
            toggleFullscreen();
        else if (action == 40)
            menuPage = 0;
        else if (action == 50)
            window.close();
    }
}
// Собираем изображение комнаты по текущему состоянию оборудования и положению камеры.
void Game::menuScene() {
    if (menuPage == 6) {
        drawOpening();
        return;
    }
    canvas.clear(sf::Color(5, 10, 13));
    imageAsset(menuBackdrop, 0, 0, 1280, 800);
    hgradient(0, 0, 770, 800, sf::Color(3, 7, 11, 242), sf::Color(3, 7, 11, 28));
    gradient(0, 0, 1280, 190, sf::Color(0, 0, 0, 80), sf::Color::Transparent);
    imageAsset(menuLogo, 101, 82, 470, 174);
    line({104, 260}, {560, 260}, sf::Color(255, 255, 255, 56), 1);
    if (menuPage == 0) {
        drawMenuButton(288, "Продолжить", "Загрузить последнее сохранение", 10);
        drawMenuButton(346, "Новая игра", "Начать восстановление комплекса с первой главы", 11);
        drawMenuButton(404, "Выбор главы", "Запустить нужную главу для игры или проверки", 30);
        drawMenuButton(462, "Как играть", "Справочник по управлению, коду и механизмам", 31);
        drawMenuButton(
            520, fullscreen ? "Оконный режим" : "На весь экран",

            "Переключить режим окна", 35);
        drawMenuButton(578, "О проекте", "Информация о курсовом проекте", 33);
        drawMenuButton(636, "Выход", "Закрыть игру после подтверждения", 34);
    } else if (menuPage == 1) {
        text("ВЫБОР ГЛАВЫ", 105, 270, 22, ivory);
        text("Для проверки любую готовую главу можно открыть напрямую.", 105, 298, 12, muted);
        drawMenuButton(322, "01 · Первый импульс", "Энергоснабжение · циклы и условия", 21);
        drawMenuButton(380, "02 · Чистый поток", "Водоснабжение · робот R-02", 22);
        drawMenuButton(438, "03 · Живой контур", "Биосфера · диагностика систем", 23);
        drawMenuButton(496, "04 · На связи", "Связь · массивы и сортировка", 24);
        drawMenuButton(554, "05 · Центральный контур", "Финал · синхронизация систем города", 25);
        drawMenuButton(636, "Назад", "Вернуться в главное меню", 40);
    } else if (menuPage == 2) {
        handbook();
    } else if (menuPage == 4) {
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, 160));
        rounded(235, 110, 810, 590, 16, sf::Color(7, 16, 23, 250), sf::Color(90, 145, 150));
        imageAsset(menuLogo, 285, 145, 410, 152);
        text("О ПРОЕКТЕ", 285, 310, 24, ivory);
        wrapped(
            "Вы — техник, прибывший в комплекс 404, который обеспечивает жизнь города Нова. После аварии двери блокируются, и вы оказываетесь заперты внутри. Чтобы восстановить электричество, воду, чистый воздух и связь, предстоит ремонтировать оборудование и составлять программы.",
            285, 353, 700, 19, ivory);
        wrapped(
            "Курсовой проект студентов второго курса Севастопольского государственного университета. Игра разработана на C++ с использованием библиотеки SFML.",
            285, 515, 700, 18, muted);
        text("C++17 · SFML · Visual Studio", 285, 620, 15, ivory);
        if (button(820, 635, 170, 40, "Закрыть"))
            menuPage = 0;
    } else if (menuPage == 5) {
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, 135));
        rounded(365, 264, 550, 250, 16, sf::Color(8, 14, 17, 248), sf::Color(190, 57, 51));
        text("ВЫЙТИ ИЗ ИГРЫ?", 475, 302, 25, ivory);
        wrapped("Несохранённый прогресс может быть потерян.", 442, 354, 400, 17, muted);
        bool stay = sf::FloatRect(405, 430, 226, 50).contains(mouse),
             leave = sf::FloatRect(650, 430, 226, 50).contains(mouse);
        rounded(405, 430, 226, 50, 9, stay ? sf::Color(24, 27, 30) : sf::Color(0, 0, 0, 170),
                stay ? sf::Color(255, 255, 255) : sf::Color(255, 255, 255, 65));
        rounded(650, 430, 226, 50, 9, leave ? sf::Color(48, 13, 14) : sf::Color(0, 0, 0, 170),
                leave ? sf::Color(238, 81, 70) : sf::Color(255, 255, 255, 65));
        text("Остаться", 476, 445, 16, ivory);
        text("Выйти", 731, 445, 16, ivory);
        if (stay && clicked)
            menuPage = 0;
        if (leave && clicked)
            window.close();
    }
}
// Поверх сцены выводим состояние главы и доступные действия. Открытая панель меняет доступность элементов.
void Game::menuHud() {}
void Game::menuModal() {}
void Game::startOpening() {
    for (int i = 0; i < 5; ++i) {
        if (!openingImages[i].loadFromFile("assets/opening/" + std::to_string(i) + ".png"))
            throw std::runtime_error("Missing opening slide");
        openingImages[i].setSmooth(true);
    }
    mainMenu = true;
    menuPage = 6;
    openingStep = 0;
    openingNext = -1;
    openingFade = 0;
    openingHeld = false;
    clicked = false;
    panel.clear();
    mouseCaptured = false;
    window.setMouseCursorGrabbed(false);
    window.setMouseCursorVisible(true);
}
// Запрашиваем следующий кадр вступления отдельно от его показа, чтобы переход успел завершиться.
void Game::advanceOpening() {
    if (menuPage == 6 && openingNext < 0) {
        openingNext = openingStep + 1;
        openingFade = 0;
    }
}
// Во время перехода смешиваем соседние кадры вступления, сохраняя порядок сцен.
void Game::drawOpening() {
    canvas.clear(sf::Color::Black);
    const int images[] = {0, 1, 1, 2, 3, 4};
    const char *captions[] = {
        "Город Нова. После значительного ухудшения экологии на Земле, был построен новый уникальный городской комплекс под единым куполом",
        "Жизнь города обеспечивает комплекс 404. Обеспечение города электричеством, водой, связью и чистым воздухом происходит благодаря ему.",
        "Прошлой ночью центральный процессор главного компьютера комплекса выдал сообщение о неизвестной ошибке и было принято решение вызвать техника. Все работники в этот день были отправлены домой.",
        "Техник: Да, я уже на месте. Пропуск есть. Зайду, посмотрю в чём причина ошибки.",

        "", "Аварийный режим активирован. Системы комплекса отключены. Двери заблокированы"};
    auto image = [&](int step, float alpha) {
        sf::Sprite photo(openingImages[images[step]]);
        auto size = photo.getTexture()->getSize();
        float scale = std::min(1280.f / size.x, 800.f / size.y);
        photo.setScale(scale, scale);
        photo.setPosition((1280 - size.x * scale) * .5f, (800 - size.y * scale) * .5f);
        photo.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * alpha)));
        canvas.draw(photo);
    };
    float mix = openingNext >= 0 ? std::clamp(openingFade / .85f, 0.f, 1.f) : 0;
    mix = mix * mix * (3 - 2 * mix);
    int shown = openingNext >= 0 && mix >= .5f && openingNext < 6 ? openingNext : openingStep;
    image(shown, 1);
    if (captions[shown][0]) {
        box(48, 600, 1184, 142, sf::Color(0, 0, 0, 165));
        wrapped(captions[shown], 70, 619, 1140, 22, sf::Color(245, 245, 240));
    }
    if (openingNext >= 0) {
        float darkness = openingNext == 6 ? mix : 1.f - std::abs(2.f * mix - 1.f);
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, static_cast<sf::Uint8>(255 * darkness)));
    }
    centered("ПРОБЕЛ — ДАЛЕЕ", 763, 12, sf::Color(235, 235, 235, 190));
}
int Game::testOpening(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    auto check = [](bool ok) {
        if (!ok)
            throw std::runtime_error("Opening slideshow check");
    };
    loadingAction = 11;
    loadingClock = 0;
    updateLoading(.5f);
    check(loadingAction == 11);
    drawLoading();
    canvas.display();
    check(canvas.getTexture().copyToImage().saveToFile((dir / "pixel-loading.png").string()));
    updateLoading(.61f);
    check(loadingAction == -1 && menuPage == 6);
    updateLoading(.7f);
    check(loadingClock < 0);
    startOpening();
    for (int i = 0; i < 6; ++i) {
        menuUpdate(60);
        check(menuPage == 6 && openingStep == i);
        drawOpening();
        canvas.display();
        check(canvas.getTexture().copyToImage().saveToFile(
            (dir / (std::to_string(i) + ".png")).string()));
        advanceOpening();
        advanceOpening();
        check(openingNext == i + 1);
        menuUpdate(.4f);
        check(openingStep == i);
        menuUpdate(.46f);
    }
    check(!mainMenu && chapter == 1 && intro == 0);
    intro = 4;
    sf::Event newsEscape{};
    newsEscape.type = sf::Event::KeyPressed;
    newsEscape.key.code = sf::Keyboard::Escape;
    watchNews();
    check(broadcast.active && !chapterPause);
    check(chapterEscape(newsEscape));
    check(!broadcast.active && !chapterPause && !mainMenu);
    check(chapterEscape(newsEscape) && chapterPause);
    chapterPause = false;
    cursorFree = false;
    think("Проверю щиток. Нужно закрепить крышку четырьмя винтами.");
    updateTextFlow(7.1f);
    check(thoughtTime == 0 && helpIdle < 18);
    updateTextFlow(18);
    check(helpIdle >= 18);
    think("Сначала электричество.");
    watchNews();
    updateTextFlow(2);
    check(thoughtTime == 7 && helpIdle == 0);
    broadcast.stop();
    scene();
    hud();
    canvas.display();
    check(canvas.getTexture().copyToImage().saveToFile((dir / "thought-bottom.png").string()));
    thoughtTime = 0;
    panel = "fuse";
    cursorFree = true;
    // Сохраняем контрольный кадр для визуальной проверки интерфейса после действий теста.
    auto snap = [&](const char *name) {
        scene();
        modal();
        canvas.display();
        check(canvas.getTexture().copyToImage().saveToFile((dir / name).string()));
    };
    snap("repair-closed.png");
    auto tap = [&](float x, float y) {
        mouse = {x, y};
        clicked = true;
        fusePanel();
        clicked = false;
    };
    for (auto pt : std::array<sf::Vector2f, 4>{{{145, 223}, {530, 223}, {145, 598}, {530, 598}}})
        tap(pt.x, pt.y);
    if (!state.panelCoverRemoved)
        tap(340, 410);
    check(state.panelCoverRemoved);
    update(.5f);
    snap("repair-removed.png");
    tap(330, 400);
    check(state.faultyModule);
    state.carrying = true;
    tap(330, 400);
    check(state.world.module);
    snap("repair-module.png");
    tap(710, 560);
    check(!state.panelCoverRemoved);
    update(.5f);
    for (auto pt : std::array<sf::Vector2f, 4>{{{145, 223}, {530, 223}, {145, 598}, {530, 598}}})
        tap(pt.x, pt.y);
    check(state.panelClosed());
    snap("repair-restored.png");
    renderBroadcast();
    check(televisionScreen.getTexture().copyToImage().saveToFile((dir / "color-tv.png").string()));
    panel.clear();
    sf::Event esc;
    esc.type = sf::Event::KeyPressed;
    esc.key.code = sf::Keyboard::Escape;
    for (int ch = 1; ch <= 5; ++ch) {
        chapter = ch;
        mainMenu = false;
        cursorFree = false;
        check(chapterEscape(esc));
        check(chapterPause);
        float clock = elapsed;
        update(10);
        check(elapsed == clock);
        canvas.clear();
        pauseModal();
        canvas.display();
        check(canvas.getTexture().copyToImage().saveToFile(
            (dir / ("pause-" + std::to_string(ch) + ".png")).string()));
        mouse = {480, 480};
        clicked = true;
        pauseModal();
        clicked = false;
        check(!chapterPause && !mainMenu && !cursorFree);
    }
    chapterEscape(esc);
    mouse = {780, 480};
    clicked = true;
    pauseModal();
    clicked = false;
    check(mainMenu && !chapterPause);
    return 0;
}

} 
