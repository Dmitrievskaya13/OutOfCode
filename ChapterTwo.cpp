// Связующая логика второй главы: вода, фильтрация, робот R-02, переходы и сохранение.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
#include <iostream>
namespace ooc {
namespace {
const sf::Color paper(237, 232, 218), dim(151, 164, 163), teal(102, 193, 177), red(204, 64, 55),
    gold(220, 169, 100);
}
void Game::waterAssets() {
    // Повторно используем уже загруженные изображения и звуки при перезапуске главы.
    if (water.loaded)
        return;
    const char *names[] = {"filtration.png", "workshop.png", "pumps.png"};
    for (int i = 0; i < 3; ++i) {
        if (!water.rooms[i].loadFromFile(std::string("assets/chapter2/") + names[i]))
            throw std::runtime_error("Missing chapter 2 room artwork");
        water.rooms[i].setSmooth(true);
    }
    if (!water.robot.loadFromFile("assets/chapter2/robot-cutout.png") ||
        !water.terrain.loadFromFile("assets/chapter2/terrain.png") ||
        !water.cartridge.loadFromFile("assets/chapter2/battery.png") ||
        !water.greenhouse.loadFromFile("assets/chapter2/biosphere.png"))
        throw std::runtime_error("Missing chapter 2 equipment artwork");
    for (auto entry : std::vector<std::pair<sf::Texture *, std::string>>{
             {&water.supplyOpen, "supply-open.png"},
             {&water.supplyEmpty, "supply-empty.png"},

             {&water.filterClose, "filter-close.png"},
             {&water.filterEmpty, "filter-empty.png"},
             {&water.filterClosed, "filter-closed.png"},
             {&water.dockStates, "dock-states.png"},
             {&water.leverStates, "lever-states.png"},
             {&water.hatch, "service-hatch.png"},
             {&water.hand, "reach-hand.png"},
             {&water.crate, "fallen-crate.png"},
             {&water.engineers, "engineers-recording.png"}}) {
        if (!entry.first->loadFromFile("assets/chapter2/" + entry.second))
            throw std::runtime_error("Missing detail artwork: " + entry.second);
        entry.first->setSmooth(true);
    }
    if (!water.dialogueBuffer.loadFromFile("assets/chapter2/engineers-dialogue.wav") ||
        !water.dialogue.load("assets/chapter2/engineers-cues.txt"))
        throw std::runtime_error("Missing engineer recording");
    water.archiveVoice.setBuffer(water.dialogueBuffer);
    water.archiveVoice.setVolume(testMode ? 0.f : 65.f);
    water.archiveVoice.setRelativeToListener(true);
    water.archiveVoice.setAttenuation(0);
    for (auto e : std::vector<std::pair<sf::Texture *, std::string>>{
             {&water.liftOpen, "lift-open-inside.png"},
             {&water.liftClosed, "lift-closed-inside.png"},

{&water.pipeDry, "city-main-dry.png"},
             {&water.pipeFull, "city-main-full.png"}}) {
        if (!e.first->loadFromFile("assets/chapter2/" + e.second))
            throw std::runtime_error("Missing finale artwork: " + e.second);
        e.first->setSmooth(true);
    }
    if (!water.companionBuffer.loadFromFile("assets/chapter2/companion-intro.wav") ||
        !water.companionChat.load("assets/chapter2/companion-cues.txt"))
        throw std::runtime_error("Missing R-02 encounter dialogue");
    water.companionVoice.setBuffer(water.companionBuffer);
    water.companionVoice.setRelativeToListener(true);
    water.companionVoice.setAttenuation(0);
    water.companionVoice.setVolume(testMode ? 0.f : 66.f);
    renderWaterNote();
    water.robot.setSmooth(true);
    water.terrain.setSmooth(true);
    water.cartridge.setSmooth(true);
    water.greenhouse.setSmooth(true);
    if (!water.voiceBuffer.loadFromFile("assets/chapter2/water-radio.wav") ||
        !water.successVoiceBuffer.loadFromFile("assets/chapter2/water-restored.wav"))
        throw std::runtime_error("Missing water announcements");
    water.announcements.load("assets/chapter2/radio-cues.txt");
    water.restoredAnnouncements.load("assets/chapter2/restored-cues.txt");
    water.voice.setBuffer(water.voiceBuffer);
    water.voice.setRelativeToListener(true);
    water.voice.setAttenuation(0);
    water.voice.setVolume(testMode ? 0.f : 53.f);
    water.loaded = true;
}
// Подготавливаем ресурсы главы и сбрасываем временные эффекты, чтобы не перенести их из предыдущей сцены.
void Game::startWater(bool resume) {
    mainMenu = false;
    waterAssets();
    water::WaterState candidate;
    if (resume) {
        std::ifstream f(water.savePath);
        if (!candidate.read(f)) {
            notify("Сохранение второй главы не найдено или повреждено.");
            return;
        }
    }
    water.state = std::move(candidate);
    if (water.state.discovered && water.state.toolRemoved && !water.state.robot.activated())
        water.state.activate();
    chapter = 2;
    panel.clear();
    cursorFree = false;
    intro = resume ? 4.f : 0;
    camera = {};
    camera.x = -2.5f;
    camera.z = 6.2f;
    camera.aimAt({-1.7f, 1.7f, 0});
    water.archiveVoice.stop();
    water.dialogue.stop();
    water.hints = 0;
    water.companionVoice.stop();
    water.companionChat.stop();
    water.chatting = false;
    water.companionTime = 0;
    water.departure = water.boxLift = 0;
    regulationViewed = false;
    water.running = water.pumpRunning = water.paused = water.previewMode = false;
    water.armMode = false;
    water.scroll = 0;
    water.selectedTop = water.selectedChild = -1;
    water.dragging = water.armDragging = false;
    water.restoredAnnouncements.stop();
    water.pendingArchive = water.archivePlaying = water.pendingDiscovery = false;
    water.ending = water.stepClock = water.radioTime = 0;
    water.clock = 0;
    water.visual = {float(water.state.robot.robot().x), float(water.state.robot.robot().y)};
    water.follower = {2.5f, .1f, 3};
    water.pumpResult = {};
    water.pumpStep = 0;
    water.moveFade = resume ? 0.f : 1.2f;
    editor = {};
    editor.roots = water.state.pumpProgram;
    dragging = false;
    simulating = applying = false;
    transitionTarget = -1;
    state.won = true;
    news.stop();
    radio.stop();
    broadcast.stop();
    water.voice.stop();
    notificationTime = 0;
    thoughtTime = 0;
    think(
        resume
            ? "Продолжу с того места, где остановился."
            : "Свет есть, а трубы молчат. На столе слева что-то лежит… Может, там найдётся зацепка.");
    // При загрузке в лифте восстанавливаем начальное положение камеры для перехода к финалу.
    if (resume && water.state.lift) {
        water.liftFrom = {camera.x, camera.y, camera.z};
        water.liftYaw = camera.yaw;
        water.liftPitch = camera.pitch;
        water.ending = 0;
        panel = "waterLift";
    }
    saveWater();
    syncCursor();
}
void Game::saveWater() {
    if (testMode)
        return;
    water.state.pumpProgram = editor.roots;
    if (!water.state.save(water.savePath)) {
        notify("Не удалось сохранить вторую главу.");
        return;
    }
    water.resumeAvailable = true;
    std::ofstream campaign(savePath.parent_path() / "campaign.txt");
    campaign << 2;
    saveToast = 2;
}
// Номер устройства связывает его положение в комнате с проверкой наведения.
Point3 Game::waterPoint(int id) const {
    switch (id) {
    case 10:
        return {-4.8f, 1.25f, .1f};
    case 11:
        return {-4.8f, 2.95f, .1f};
    case 12:
        return {-.72f, 2.1f, .1f};
    case 13:
        return {1.7f, 1.7f, .1f};
    case 14:
        return {-.3f, 2.65f, .1f};
    case 15:
    case 26:
    case 34:
        return {4.95f, 1.6f, .1f};
    case 16:
    case 27:
    case 35:
        return {0, 1.65f, 7.85f};
    case 20:
        return {-4.3f, 1.85f, .15f};
    case 21:
        return {1.2f, .85f, .65f};
    case 22:
        return {3.9f, 1.88f, .1f};
    case 23:
        return {-1.57f, 2.22f, .1f};
    case 24:
        return {1.5f, 1.2f, .2f};
    case 25:
        return {-.25f, 1.9f, .1f};
    case 30:
        return {-3.3f, 1.35f, .8f};
    case 31:
        return {1.22f, 1.9f, .1f};
    case 32:
        return {2.8f, 2.1f, .1f};
    case 33:
        return {-.9f, 2.8f, .1f};
    }
    return {};
}
std::string Game::waterName(int id) const {
    switch (id) {
    case 10:
        return "Записка инженера";
    case 11:
        return "Архив наблюдения";
    case 12:
        return "Фильтр и ручной вентиль";
    case 13:
        return "Хозяйственный шкаф";
    case 14:
        return "Диагностика фильтров";
    case 15:
        return "В ремонтный отсек";
    case 16:
        return "Назад · генераторный сектор";
    case 20:
        return "Осмотреть сервисный канал";
    case 21:
        return !water.state.toolRemoved ? "Убрать упавшую коробку"
               : water.state.robot.mission() == water::Mission::AtDock ||
                       water.state.robot.mission() == water::Mission::Delivered
                   ? "R-02 · док выдачи"
                   : "Платформа R-02";
    case 22:
        return "Пульт управления R-02";
    case 23:
        return "Ручной обход D4";
    case 24:
        return "Док выдачи картриджа";
    case 25:
        return "Пульт главного клапана";
    case 26:
        return "В насосный зал";
    case 27:
        return "В зал фильтрации";
    case 30:
        return "Рукописная записка у насосов";
    case 31:
        return "Распределение потока";
    case 32:
        return "Терминал насосной";
    case 33:
        return "Резервуар чистой воды";
    case 34:
        return "Лифт · сектор Биосфера";
    case 35:
        return "В ремонтный отсек";
    }
    return "";
}
// По направлению взгляда и расстоянию определяем доступный для взаимодействия объект.
int Game::waterTarget() const {
    int best = -1;
    float distance = 100;
    for (int id = 10; id <= 35; ++id) {
        bool available = water.state.room == 0   ? (id >= 10 && id <= 16)
                         : water.state.room == 1 ? (id >= 20 && id <= 27)

: (id >= 30 && id <= 35);
        if (!available || ((id == 21 || id == 22 || id == 24) && !water.state.discovered))
            continue;
        auto p = waterPoint(id);
        float range = id == 11 || id == 14 || id == 33 ? 5.f : 3.6f;
        if (camera.targets(p, range) && camera.distance(p) < distance) {
            distance = camera.distance(p);
            best = id;
        }
    }
    return best;
}
void Game::waterRoom(int room) {beginRoomFade([this,room]{waterRoomNow(room);});}
// При фактической смене комнаты одновременно обновляем номер помещения и положение камеры.
void Game::waterRoomNow(int room) {
    water.archiveVoice.stop();
    water.dialogue.stop();
    water.archivePlaying = water.pendingArchive = false;
    water.companionVoice.stop();
    water.companionChat.stop();
    water.chatting = false;
    water.running = false;
    water.previewMode = false;
    water.paused = false;
    water.scroll = 0;
    water.state.room = room;
    camera = {};
    camera.x = -1.6f;
    camera.z = 6.4f;
    camera.aimAt({0, 1.7f, 0});
    panel.clear();
    water.moveFade = 0;
    water.voice.setVolume(testMode ? 0.f : 53.f);
    saveWater();
    think(room == 0   ? "По трубам слышно, где ещё осталось давление."
          : room == 1 ? "Главный клапан здесь. Посмотрю, что у него внутри."
                      : "Насосы целы. Осталось направить воду и запустить их по порядку.");
}
// Номер выбранного объекта определяет действие. Доступность проверяем по прогрессу главы.
void Game::waterUse(int id) {
    auto &w = water.state;
    if (w.stability <= 0 || w.lift)
        return;
    switch (id) {
    case 10:
        w.note = true;
        water.pendingArchive = !w.archive;
        panel = "waterNote";
        saveWater();
        break;
    case 11:
        if (!w.note) {
            notify("Монитор в режиме ожидания. На столе лежит записка.");
            break;
        }
        waterStartArchive();
        break;
    case 12:
        panel = "waterFilter";
        break;
    case 13:
        panel = "waterCupboard";
        break;
    case 14:
        panel = "waterDiagnosis";
        if (w.diagnose()) {
            think(
                "Фильтры исправны. Нужно в ремонтный отсек — дверь справа, к приводу главного клапана.");
            notify("Диагностика: фильтры готовы. Пройдите в ремонтный отсек через дверь справа.");
            saveWater();
        }
        break;
    case 15:
        if (!w.diagnosed) {
            notify("Диспетчерская ещё не подтвердила готовность фильтров.");
            break;
        }
        waterRoom(1);
        break;
    case 16:
        notify("Энергоснабжение уже восстановлено. Водяной сектор — впереди.");
        break;
    case 20:
        panel = "waterHatch";
        break;
    case 21:
        if (!w.discovered)
            break;
        if (!w.toolRemoved) {
            w.toolRemoved = true;
            w.activate();
            water.departure = 0;
            water.boxLift = 1.2f;
            panel.clear();
            water.archiveVoice.stop();
            water.archivePlaying = false;
            water.dialogue.stop();
            water.voice.pause();
            water.chatting = true;
            water.companionTime = 0;
            water.companionChat.restart();
            water.companionVoice.stop();
            water.companionVoice.setVolume(tvMuted || testMode ? 0.f : 66.f);
            if (!testMode)
                water.companionVoice.play();
            think(
                "Так вот кто прятался под коробкой...");
            notify("Коробка убрана. R-02 отвечает короткими сигналами и проверяет колёса.");
            atmosphere.effect(7, 24.f);
            saveWater();
        } else if (w.robot.mission() == water::Mission::AtDock ||
                   w.robot.mission() == water::Mission::Delivered)
            panel = "waterDock";
        else {
            notify("R-02 уже в сервисном коридоре. Управление — на пульте справа.");
            think("Камера и команды доступны с правого пульта.");
        }
        break;
    case 22:
        if (!w.robot.activated()) {
            notify("Из-под упавшей коробки слышны сигналы. Сначала освобожу устройство.");
            break;
        }
        panel = "waterRobot";
        water.scroll = 0;
        water.dragging = false;
        break;
    case 23:
        panel = "waterBypass";
        break;
    case 24:
        panel = "waterDock";
        break;
    case 25:
        panel = "waterCartridge";
        break;
    case 26:
        if (!w.installed) {
            notify("Главный клапан пока не отвечает. Нужно восстановить его управление.");
            break;
        }
        waterRoom(2);
        break;
    case 27:
        waterRoom(0);
        break;
    case 30:
        regulationViewed = true;
        panel = "waterManual";
        think("Сначала подготовить магистраль. Потом три насоса и плавное открытие клапана.");
        break;
    case 31:
        panel = "waterValves";
        break;
    case 32:
        if (!w.installed) {
            notify("Нет связи с главным клапаном.");
            break;
        }
        panel = "waterPump";
        editor.scroll = 0;
        break;
    case 33:
        panel = "waterTank";
        notify(w.waterOn ? "Уровень снижается плавно: чистая вода поступает в город."
                         : "Резервуар чистой воды заполнен. Подача в город перекрыта.");
        break;
    case 34:
        if (!w.waterOn) {
            notify("Лифт ожидает завершения запуска водяного контура.");
            break;
        }
        w.lift = true;
        w.following = true;
        water.liftFrom = {camera.x, camera.y, camera.z};
        water.liftYaw = camera.yaw;
        water.liftPitch = camera.pitch;
        water.companionVoice.stop();
        water.chatting = false;
        water.ending = 0;
        panel = "waterLift";
        water.restoredAnnouncements.stop();
        water.voice.stop();
        water.archiveVoice.stop();
        water.archivePlaying = false;
        saveWater();
        break;
    case 35:
        waterRoom(1);
        break;
    }
}
// Закрытие некоторых окон продолжает сюжет. Сначала проверяем, какое окно было открыто, затем сбрасываем его.
void Game::waterClose() {
    if (panel == "waterArchive") {
        water.archiveVoice.stop();
        water.dialogue.stop();
        water.archivePlaying = false;
    }
    // Отложенную запись включаем после закрытия записки, чтобы игрок не читал два текста одновременно.
    if (panel == "waterNote" && water.pendingArchive) {
        water.pendingArchive = false;
        atmosphere.effect(4, 25.f);
        waterStartArchive();
        return;
    }
    // Закрытие люка после попытки достать картридж служит сигналом для следующего события.
    if (panel == "waterHatch" && water.state.attempted && !water.state.discovered) {
        water.pendingDiscovery = true;
        water.discoveryTime = 0;
    }
    panel.clear();
    cursorFree = false;
    water.dragging = water.armDragging = dragging = false;
}
// Разбираем события окна, затем передаём ввод активной панели или управлению персонажем.
void Game::waterEvent() {
    bool wasCaptured = mouseCaptured;
    sf::Event e;
    clicked = false;
    released = false;
    while (window.pollEvent(e)) {
        if (chapterEscape(e))
            continue;
        // Закрытие окна обрабатываем независимо от того, какая панель сейчас открыта.
        if (e.type == sf::Event::Closed) {
            saveWater();
            water.archiveVoice.stop();
            water.companionVoice.stop();
            window.close();
            return;
        }
        if (e.type == sf::Event::Resized)
            window.setView(fittedView({e.size.width, e.size.height}));
        if (e.type == sf::Event::LostFocus) {
            focused = false;
            water.dragging = water.armDragging = dragging = false;
            window.setMouseCursorGrabbed(false);
            window.setMouseCursorVisible(true);
            mouseCaptured = false;
        }
        if (e.type == sf::Event::GainedFocus)
            focused = true;
        if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left)
            released = true;
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            if (mouseCaptured)
                waterUse(waterTarget());
            else
                clicked = true;
        }
        if (e.type == sf::Event::MouseWheelScrolled) {
            if (panel == "waterRobot")
                water.scroll =
                    std::clamp(water.scroll - int(e.mouseWheelScroll.delta) * 35, 0, 1600);
            if (panel == "waterPump")
                editor.scroll =
                    std::clamp(editor.scroll - int(e.mouseWheelScroll.delta) * 35, 0, 1600);
        }
        // Дальше читаем код клавиши только у событий нажатия клавиатуры.
        if (e.type != sf::Event::KeyPressed)
            continue;
        if (e.key.code == sf::Keyboard::F11 || (e.key.code == sf::Keyboard::Enter && e.key.alt)) {
            toggleFullscreen();
            wasCaptured = false;
            continue;
        }
        if (e.key.code == sf::Keyboard::Space && intro < 3.4f) {
            intro = 3.4f;
            continue;
        }
        if (panel == "waterArchive" &&
            (e.key.code == sf::Keyboard::Space || e.key.code == sf::Keyboard::E ||
             e.key.code == sf::Keyboard::Right)) {
            float next = water.dialogue.duration();
            for (const auto &cue : water.dialogue.cues)
                if (cue.start > water.archiveTime + .05f) {
                    next = cue.start;
                    break;
                }
            water.archiveTime = next;
            water.dialogue.seek(next);
            water.archiveVoice.stop();
            continue;
        }
        // После входа в лифт управление сценой переходит к анимации завершения главы.
        if (water.state.lift) {
            if (e.key.code == sf::Keyboard::Space)
                water.ending = std::max(water.ending, 14.f);
            continue;
        }
        if (panel == "waterReach")
            continue;
        if (e.key.code == sf::Keyboard::Escape) {
            if (!panel.empty() && panel != "waterReach")
                waterClose();
            else if (panel.empty())
                cursorFree = !cursorFree;
        }
        if (e.key.code == sf::Keyboard::Tab && panel.empty())
            cursorFree = !cursorFree;
        if (e.key.code == sf::Keyboard::E && panel.empty() && intro > 3.4f)
            waterUse(waterTarget());
        if (e.key.code == sf::Keyboard::I) {
            bool same = panel == "waterInventory";
            if (!panel.empty())
                waterClose();
            panel = same ? "" : "waterInventory";
            cursorFree = false;
        }
        if (e.key.code == sf::Keyboard::J) {
            bool same = panel == "waterJournal";
            if (!panel.empty())
                waterClose();
            panel = same ? "" : "waterJournal";
            cursorFree = false;
        }
        // Планшет открывается общей функцией, которая учитывает доступность устройства в этой главе.
        if (e.key.code == sf::Keyboard::T)
            toggleAtlas();
        if (e.key.code == sf::Keyboard::F5) {
            saveWater();
            notify("Прогресс второй главы сохранён.");
        }
        if (e.key.code == sf::Keyboard::F9)
            startWater(true);
        if (e.key.code == sf::Keyboard::M) {
            tvMuted = !tvMuted;
            water.voice.setVolume(tvMuted || testMode ? 0.f : 53.f);
            water.archiveVoice.setVolume(tvMuted || testMode ? 0.f : 65.f);
            water.companionVoice.setVolume(tvMuted || testMode ? 0.f : 66.f);
        }
    }
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    syncCursor();
    if (mouseCaptured) {
        const auto anchor = window.mapCoordsToPixel({640, 400});
        const auto cursor = sf::Mouse::getPosition(window);
        if (wasCaptured) {
            const auto delta = cursor - anchor;
            camera.look(float(delta.x), float(delta.y));
        }
        sf::Mouse::setPosition(anchor, window);
    }
}
// Готовим маршрут к пошаговому выполнению и различаем проверку и запуск на оборудовании.
void Game::waterRobotRun(bool apply) {
    if (water.running)
        return;
    if (apply && water.chatting) {
        water.chatting = false;
        water.departure = 0;
        water.companionVoice.stop();
        water.companionChat.stop();
    }
    water.previewMode = !apply;
    water.armMode = false;
    water.preview = water.state.robot;
    auto &r = water.previewMode ? water.preview : water.state.robot;
    water.stepClock = 0;
    water.paused = false;
    if (!r.begin()) {
        notify(r.log());
        if (apply) {
            water.state.error();
            saveWater();
        }
        return;
    }
    water.running = true;
}
// Результат проверки насосов разбит на шаги. Режим запуска определяет, попадёт ли итог в сохранение.
void Game::waterPumpRun(bool apply) {
    if (water.pumpRunning || water.state.waterOn)
        return;
    water.state.pumpProgram = editor.roots;
    water.pumpResult = water.state.checkPumps(editor.roots);
    water.pumpStep = 0;
    water.stepClock = 0;
    water.pumpApply = apply;
    if (apply && !water.pumpResult.ok) {
        water.pumpStep = water.pumpResult.steps.size();
        water.state.error();
        notify(water.pumpResult.message + " Стабильность −20%.");
        saveWater();
        return;
    }
    water.pumpRunning = !water.pumpResult.steps.empty();
    if (!water.pumpRunning)
        notify(water.pumpResult.message);
}
// Продвигаем таймеры по времени кадра и проверяем, пора ли перейти к следующему этапу.
void Game::waterUpdate(float dt) {
    if (!focused) {
        syncCursor();
        return;
    }
    water.clock += dt;
    elapsed += dt;
    intro += dt;
    saveToast = std::max(0.f, saveToast - dt);
    water.moveFade = std::max(0.f, water.moveFade - dt);
    walking = false;
    if (intro < 3.4f) {
        syncCursor();
        return;
    }
    if (thoughtTime <= 0 && !speechActive())
        notificationTime = std::max(0.f, notificationTime - dt);
    updateTextFlow(dt);
    if (!water.state.lift && water.state.stability <= 0) {
        water.companionVoice.stop();
        water.chatting = false;
        panel = "waterLose";
        water.running = water.pumpRunning = false;
        water.voice.stop();
        water.archiveVoice.stop();
        water.archivePlaying = false;
    }
    if (water.state.lift) {
        water.ending += dt;
        panel = "waterLift";
        syncCursor();
        return;
    }
    if (!testMode && panel.empty() && !cursorFree) {
        float f = float(sf::Keyboard::isKeyPressed(sf::Keyboard::W)) -
                  float(sf::Keyboard::isKeyPressed(sf::Keyboard::S));
        float s = float(sf::Keyboard::isKeyPressed(sf::Keyboard::D)) -
                  float(sf::Keyboard::isKeyPressed(sf::Keyboard::A));
        float oldX = camera.x, oldZ = camera.z;
        camera.move(f, s, dt);
        walking = std::abs(camera.x - oldX) + std::abs(camera.z - oldZ) > .001f;
        if (walking)
            walkPhase += dt * 7;
    }
    if (water.state.following) {
        Point3 goal{camera.x + std::cos(camera.yaw) * .9f, .1f,
                    camera.z + std::cos(camera.yaw) * .5f};
        float dx = goal.x - water.follower.x, dz = goal.z - water.follower.z;
        float d = std::sqrt(dx * dx + dz * dz);
        if (d > 1.4f) {
            float k = std::min(1.f, dt * 1.7f);
            water.follower.x += dx * k;
            water.follower.z += dz * k;
        }
    }
    if (water.radioTime >= 0 && !water.archivePlaying && !water.chatting) {
        water.radioTime += dt;
        if (water.radioTime >= 1.f && water.radioTime - dt < 1.f) {
            water.voice.stop();
            water.voice.setBuffer(water.voiceBuffer);
            water.voice.setVolume(tvMuted || testMode ? 0.f : 53.f);
            water.announcements.restart();
            if (!testMode)
                water.voice.play();
        }
        if (water.announcements.active)
            water.announcements.seek(testMode ? water.radioTime - 1
                                              : water.voice.getPlayingOffset().asSeconds());
        if (water.radioTime > water.voiceBuffer.getDuration().asSeconds() + 3)
            water.radioTime = -1;
    }
    if (water.restoredAnnouncements.active) {
        water.restoredAnnouncements.seek(testMode ? water.restoredAnnouncements.elapsed + dt :
                                         water.voice.getPlayingOffset().asSeconds());
        if (!testMode && water.voice.getStatus() == sf::Sound::Stopped)
            water.restoredAnnouncements.stop();
    }
    if (water.archivePlaying) {
        water.archiveTime += dt;
        water.dialogue.seek(water.archiveTime);
        if (water.archiveTime >= water.dialogue.duration() + .3f) {
            water.archivePlaying = false;
            water.dialogue.stop();
            water.archiveVoice.stop();
            if (water.voice.getStatus() == sf::Sound::Paused)
                water.voice.play();
            if (!water.state.diagnosed)
                think(
                    "Начну с фильтра и вентиля рядом с ним. После проверки — в ремонтный отсек через правую дверь.");
        }
    }
    if (water.chatting) {
        water.companionTime += dt;
        water.companionChat.seek(testMode ? water.companionTime
                                          : water.companionVoice.getPlayingOffset().asSeconds());
        if (water.companionTime >= water.companionChat.duration() + .2f ||
            (!testMode && water.companionTime > 1 &&
             water.companionVoice.getStatus() == sf::Sound::Stopped)) {
            water.chatting = false;
            water.companionChat.stop();
            water.companionVoice.stop();
            water.departure = 4.f;
            notify("R-02 выезжает к сервисному входу. Его камера и управление — на пульте справа.");
            think("Посмотрю, что показывает камера робота на пульте.");
            if (water.voice.getStatus() == sf::Sound::Paused)
                water.voice.play();
        }
    }
    water.boxLift = std::max(0.f, water.boxLift - dt);
    water.departure = std::max(0.f, water.departure - dt);
    if (panel.empty()) {
        auto hint = [&](unsigned bit, bool condition, const std::string &words) {
            if (condition && !(water.hints & bit)) {
                water.hints |= bit;
                think(words);
            }
        };
        hint(1, water.state.room == 0 && !water.state.note && water.clock > 12,
             "На столе слева что-то лежит. Кажется, инженер оставил записи. Стоит посмотреть.");
        hint(
            2,
            water.state.room == 0 && water.state.note && !water.state.filterReady() &&
                !water.archivePlaying,
            "В записи говорили про фильтр. Начну с большого корпуса и красного вентиля слева от шкафа.");
        hint(4, water.state.room == 0 && water.state.filterReady() && !water.state.diagnosed,

             "Фильтр чистый. На маленьком мониторе над вентилем должна быть диагностика.");
        hint(8, water.state.room == 0 && water.state.diagnosed,
             "Теперь в ремонтный отсек. Его дверь справа — привод клапана находится там.");
        hint(
            16, water.state.room == 1 && water.state.discovered && !water.state.toolRemoved,
            "Звук идёт из-под коробки на платформе. Похоже, она придавила маленькую машину. Уберу её.");
        hint(32,
             water.state.room == 1 && water.state.toolRemoved && !water.chatting &&
                 water.departure == 0 && water.state.robot.mission() == water::Mission::Fetch,
             "Робот у сервисного входа. Теперь его камера и управление — на пульте справа.");
    }
    if (water.state.room == 1 && water.state.discovered && !water.state.toolRemoved &&
        std::fmod(water.clock, 3.1f) < dt)
        atmosphere.effect(4, 19.f, 1.4f);
    if (panel == "waterReach") {
        water.discoveryTime += dt;
        if (water.discoveryTime > 2.8f) {
            panel = "waterHatch";
            notify("Слишком далеко. Проход слишком узкий, чтобы забраться внутрь.");
            think("Похоже, здесь понадобится специальное оборудование.");
        }
    }
    if (water.pendingDiscovery && panel.empty()) {
        water.discoveryTime += dt;
        if (water.discoveryTime > 2.0f) {
            water.pendingDiscovery = false;
            water.state.discover();
            atmosphere.effect(4, 32.f);
            atmosphere.effect(7, 26.f);
            think(

                "Под коробкой кто-то пищит… Она свалилась прямо на маленького робота. Надо его освободить.");
            notify("Бип… бип… Из-под упавшей коробки на платформе мигает огонёк.");
            saveWater();
        }
    }
    if (water.running && !water.paused) {
        water.stepClock += dt;
        if (water.stepClock > .55f) {
            water.stepClock = 0;

auto &r = water.previewMode ? water.preview : water.state.robot;
            auto before = r.mission();
            if (water.armMode)
                r.stepArm();
            else
                r.step();
            if (r.status() != water::Status::Running) {
                water.running = false;
                notify((water.previewMode ? "ПРОВЕРКА: " : "") + r.log());
                if (!water.previewMode) {
                    if (r.status() == water::Status::Error)
                        water.state.error();
                    if (before == water::Mission::Fetch && r.mission() == water::Mission::Return) {
                        atmosphere.effect(6, 24.f);
                        think("Заслонка закрылась… На схеме был обход. Проверю ручной привод.");
                    }
                    if (r.mission() == water::Mission::AtDock) {
                        think("R-02 вернулся. Нажму на робота и настрою манипулятор для выдачи картриджа.");
                        panel.clear();
                    } else if (r.mission() == water::Mission::Delivered) {
                        panel = "waterDock";
                        notify("Картридж в кассете R-02. Нажмите на него, чтобы забрать.");
                    }
                    saveWater();
                }
            }
        }
    }
    auto &r = water.previewMode ? water.preview : water.state.robot;
    water.visual += (sf::Vector2f(float(r.robot().x), float(r.robot().y)) - water.visual) *
                    std::min(1.f, dt * 10);
    if (water.pumpRunning) {
        water.stepClock += dt;
        if (water.stepClock > .8f) {
            water.stepClock = 0;
            if (water.pumpStep < water.pumpResult.steps.size()) {

++water.pumpStep;
                if (water.pumpApply)
                    atmosphere.effect(6, 12.f);
            }
            if (water.pumpStep == water.pumpResult.steps.size()) {
                water.pumpRunning = false;
                notify(water.pumpResult.message);
                if (water.pumpApply && water.pumpResult.ok) {
                    water.state.waterOn = true;
                    water.state.following = true;
                    water.follower = {camera.x + 1.7f, .1f, camera.z - 1};
                    water.voice.stop();
                    water.voice.setBuffer(water.successVoiceBuffer);
                    water.announcements.stop();
                    water.restoredAnnouncements.restart();
                    if (!testMode)
                        water.voice.play();
                    water.radioTime = -1;
                    think("Подача воды восстановлена. Теперь к лифту справа — поднимемся в сектор Биосфера.");
                    saveWater();
                }
            }
        }
    }
    atmosphere.update(dt, water.state.room, true, water.state.waterOn,
                      water.state.room == 1 && !water.state.installed, water.state.waterOn ? 3 : 0,
                      walking, focused && !water.state.lift, !panel.empty());
    syncCursor();
}
void Game::waterCard() {
    box(0, 0, 1280, 800, sf::Color(3, 3, 5));
    float a = std::clamp(intro / .55f, 0.f, 1.f);
    auto r = sf::Color(197, 40, 45, sf::Uint8(255 * a)),
         w = sf::Color(244, 241, 236, sf::Uint8(255 * a));
    centered("ГЛАВА 02", 206, 16, r);
    line({573, 257}, {707, 257}, r, 2);
    centered("ЧИСТЫЙ", 292, 73, w);
    centered("ПОТОК", 374, 73, r);
    centered("В О Д О С Н А Б Ж Е Н И Е", 498, 13, dim);
    box(521, 574, 238, 2, sf::Color(52, 34, 35));
    box(521, 574, 238 * std::clamp(intro / 3.4f, 0.f, 1.f), 2, r);
    centered("ПРОБЕЛ — ПРОПУСТИТЬ", 736, 10, dim);
}
// Воспроизведение архива начинаем с первой реплики, в том числе при повторном просмотре.
void Game::waterStartArchive() {
    water.state.archive = true;
    water.archivePlaying = true;
    water.archiveTime = 0;
    water.dialogue.restart();
    water.archiveVoice.stop();
    water.voice.pause();
    panel = "waterArchive";
    notify("Архив CAM 04: разговор инженеров Орлова и Лебедевой. Запись сохранена в журнале.");
    saveWater();
}
int Game::waterHintTarget() const {
    const auto &w = water.state;
    if (w.waterOn) return w.room == 0 ? 15 : w.room == 1 ? 26 : 34;
    if (w.room == 0) {
        if (!w.note)
            return 10;
        if (!w.filterReady())
            return w.filterStage == 1 && !w.mesh ? 13 : 12;
        if (!w.diagnosed)
            return 14;
        return 15;
    }
    if (w.room == 1) {
        if (!w.attempted)
            return 20;
        if (!w.discovered)
            return -1;
        if (!w.toolRemoved)
            return 21;
        if (w.robot.mission() == water::Mission::Fetch)
            return 22;
        if (w.robot.mission() == water::Mission::Return)
            return w.robot.bypassOn() ? 22 : 23;
        if (w.robot.mission() == water::Mission::AtDock)
            return 24;
        if (!w.cartridge && !w.installed)
            return 24;
        if (!w.installed)
            return 25;
        return 26;
    }
    if (!regulationViewed)
        return 30;
    if (!w.routed())
        return 31;
    return w.waterOn ? 34 : 32;
}
// Формулируем текущую задачу по уже выполненным действиям игрока.
std::string Game::waterObjective() const {
    switch (waterHintTarget()) {
    case 10:
        return "Осмотреть рабочий стол инженера слева";
    case 12:
        return water.state.filterStage == 0 ? "Перекройте красный вентиль и снимите грязную сетку"
             : water.state.filterStage == 1 ? "Поставьте чистую сетку в открытый корпус"
             : water.state.filterStage == 2 ? "Нажмите на корпус: закрепите крышку фильтра"
             : "Откройте красный вентиль: восстановите поток через фильтр";
    case 13:
        return "Найти запасную сетку в хозяйственном шкафу справа";
    case 14:
        return "Проверить фильтры на маленьком мониторе над вентилем";
    case 15:
        return "Пройти в ремонтный отсек через правую дверь";
    case 20:
        return "Осмотреть сервисный люк слева от привода клапана";
    case 21:
        return "Освободить устройство из-под коробки на платформе";
    case 22:
        return water.chatting ? "R-02 проверяет колёса. Его пульт управления — справа"
                              : "Открыть камеру R-02 на правом пульте";
    case 23:
        return "Открыть обход D4 ручным рычагом слева от платформы";
    case 24:
        return water.state.robot.mission() == water::Mission::AtDock
            ? "Нажмите на R-02: подготовьте кассету и настройте манипулятор"
            : "Нажмите на R-02 и заберите картридж из кассеты на картинке";
    case 25:
        return "Заменить картридж в небольшом пульте клапана";
    case 26:
        return "Пройти в насосный зал через дверь справа";
    case 30:
        return "Прочитать записку на пюпитре перед насосами";
    case 31:
        return "Направить воду тремя рукоятками рядом с резервуаром";
    case 32:
        return "Задать запуск насосов на терминале справа";
    case 34:
        return "Пройти в лифт вместе с R-02";
    default:
        return "Прислушаться к звукам ремонтного отсека";
    }
}
int Game::waterFinalePhase() const {
    return water.ending < 3 ? 0 : water.ending < 6 ? 1 : water.ending < 13 ? 2 : 3;
}

} 
