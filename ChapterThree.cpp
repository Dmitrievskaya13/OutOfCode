// Связующая логика третьей главы. Здесь Game передаёт управление состоянию биосферы, её интерфейсу и переходам.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
namespace ooc {
// Подготавливаем ресурсы главы и сбрасываем временные эффекты, чтобы не перенести их из предыдущей сцены.
void Game::startBio(bool resume) {
    mainMenu = false;
    if (!bio.loaded) {

const char *names[] = {"greenhouse.png", "ventilation.png", "purification.png"};
        for (int i = 0; i < 3; ++i) {
            if (!bio.rooms[i].loadFromFile(std::string("assets/chapter3/") + names[i]))
                throw std::runtime_error("Missing chapter 3 room artwork");
            bio.rooms[i].setSmooth(true);
        }
        if (!bio.cabinetStates.loadFromFile("assets/chapter3/cabinet-states.png"))
            throw std::runtime_error("Missing botanical cabinet artwork");
        if (!bio.sensorStates.loadFromFile("assets/chapter3/sensor-states.png"))
            throw std::runtime_error("Missing sensor repair states");
        bio.sensorStates.setSmooth(true);
        if (!bio.channelStates.loadFromFile("assets/chapter3/channel-states.png"))
            throw std::runtime_error("Missing R-02 channel states");
        bio.channelStates.setSmooth(true);
        bio.sensorClose.loadFromFile("assets/chapter3/sensor-close.png");
        bio.filtersClose.loadFromFile("assets/chapter3/filters-close.png");
        bio.cityArt.loadFromFile("assets/chapter3/city-air.png");
        waterAssets();
        if (bio.radioBuffer.loadFromFile("assets/chapter3/air-radio.wav")) {
            bio.voice.setBuffer(bio.radioBuffer);
            bio.voice.setRelativeToListener(true);
            bio.voice.setAttenuation(0);
            bio.voice.setVolume(testMode ? 0.f : 60.f);
        }
        bio.radio.load("assets/chapter3/radio-cues.txt");
        bio.loaded = true;
    }
    bio::Station candidate;
    if (resume) {
        std::ifstream f(savePath.parent_path() / "chapter3-bio.sav");
        if (!candidate.read(f)) {
            notify("Сохранение третьей главы не найдено или повреждено.");
            return;
        }
    }
    chapter = 3;
    bio.sensorDoorClosed = true;
    bio.sensorPreviousFrame = -1;
    bio.sensorBlend = 1;
    bio.state = std::move(candidate);
    bio.running = bio.robotRunning = false;
    bio.clock = bio.stepClock = bio.ending = bio.radioTime = 0;
    bio.opening = resume ? 4.f : 0;
    bio.hints = 0;
    bio.robotLog = "R-02 на связи. Сначала обесточьте привод.";
    bio.result = {};
    bio.step = 0;
    news.stop();
    radio.stop();
    water.voice.stop();
    water.archiveVoice.stop();
    water.companionVoice.stop();
    bio.voice.stop();
    bio.radio.stop();
    intro = resume ? 4.f : 0;
    panel.clear();
    cursorFree = false;
    camera = {};
    camera.x = -1.5f;
    camera.z = 6.3f;
    camera.aimAt({-2, 1.7f, 0});
    editor = {};
    dragging = false;
    applying = simulating = false;
    transitionTarget = -1;
    notificationTime = thoughtTime = 0;
    state.won = false;
    think(resume
              ? "Продолжу осмотр сектора."
              : "Вода сюда уже дошла… А воздух будто стоит на месте. На столе раскрытая тетрадь.");
    bioNote(false);
    saveBio();
    syncCursor();
}
void Game::saveBio() {
    if (testMode)
        return;
    auto file = savePath.parent_path() / "chapter3-bio.sav", tmp = file;
    tmp += ".tmp";

{
        std::ofstream f(tmp);
        if (!bio.state.write(f)) {
            notify("Не удалось сохранить третью главу.");
            return;
        }
        f.flush();
        if (!f)
            return;
    }
    std::error_code ec;
    std::filesystem::rename(tmp, file, ec);
    if (ec) {
        std::filesystem::copy_file(tmp, file, std::filesystem::copy_options::overwrite_existing,
                                   ec);
        if (ec) {
            notify("Не удалось сохранить третью главу.");
            return;
        }
        std::filesystem::remove(tmp, ec);
    }
    std::ofstream c(savePath.parent_path() / "campaign.txt");
    c << 3;
    saveToast = 2;
}
// Номер устройства связывает его положение в комнате с проверкой наведения.
Point3 Game::bioPoint(int id) const {
    switch (id) {
    case 0:
        return {-4.1f, 1.8f, .1f};
    case 1:
        return {-.45f, 2.4f, .1f};
    case 2:
        return {2.2f, 2.3f, .1f};
    case 3:
        return {5.1f, 1.65f, .1f};
    case 4:
        return {-5.25f, 2.5f, .1f};
    case 5:
        return {-.4f, 1.1f, .1f};
    case 6:
        return {4.3f, 2.1f, .1f};
    case 7:
        return {-.7f, 1.9f, .1f};
    case 8:
        return {5.5f, 3.1f, .1f};
    case 9:
        return {0, 1.65f, 7.85f};
    }
    return {};
}
std::string Game::bioName(int id) const {
    switch (id) {
    case 0:
        return bio.state.room == 0 ? "Тетрадь ботаника" : "Записка инженера";
    case 1:
        return "Датчик влажности";
    case 2:
        return "Шкаф с расходниками";
    case 3:
        return bio.state.room == 0 ? "В вентиляционную" : "В пульт очистки";
    case 4:
        return "Рубильник привода";
    case 5:
        return "Сервисный канал / R-02";
    case 6:
        return bio.state.room == 1 ? "Пульт вентиляции и R-02" : "Терминал очистки";
    case 7:
        return "Кассеты и манометры";
    case 8:
        return "Городская линия";
    case 9:
        return "В предыдущую комнату";
    }
    return "";
}
// По направлению взгляда и расстоянию определяем доступный для взаимодействия объект.
int Game::bioTarget() const {
    std::vector<int> ids = bio.state.room == 0   ? std::vector<int>{0, 1, 2, 3}
                           : bio.state.room == 1 ? std::vector<int>{4, 5, 6, 3, 9}
                                                 : std::vector<int>{0, 7, 6, 8, 9};
    int best = -1;
    float d = 100;
    for (int id : ids) {
        auto p = bioPoint(id);
        if (camera.targets(p, id == 8 ? 6.f : 4.f) && camera.distance(p) < d) {
            best = id;
            d = camera.distance(p);
        }
    }
    return best;
}
int Game::bioHintTarget() const {
    const auto &s=bio.state;
    if (s.room==0) return !s.note?0:(!s.probe && !s.sensorReady())?2:
        (!s.sensorReady() || !bio.sensorDoorClosed)?1:3;
    if (s.room==1) return !s.isolated?4:!s.panelCleared?
        ((s.robotX==4 && s.robotY==0)?5:6):!s.ventilating?6:3;
    return !s.manual?0:!s.filterReady()?7:!s.city?6:8;
}
// Формулируем текущую задачу по уже выполненным действиям игрока.
std::string Game::bioObjective() const {
    const auto &s = bio.state;
    if (s.room == 0) {
        if (!s.note)
            return "Осмотреть раскрытую тетрадь на столе слева";
        if (!s.probe && s.sensorStage < 3)
            return "Найти сменный элемент в шкафу справа";
        if (!s.sensorReady())
            return !s.sprayOff ? "Датчик в центре: перекройте распылитель"
                 : s.sensorStage == 0 ? "Датчик в центре: откройте защитный кожух"
                 : s.sensorStage == 1 ? "Датчик в центре: просушите контакты"
                 : "Датчик в центре: вставьте сменный элемент из шкафа";
        if (!bio.sensorDoorClosed) return "Закройте кожух датчика нажатием на открытую дверцу";
        return "Пройти в вентиляционную через дверь справа";
    }
    if (s.room == 1) {
        if (!s.isolated)
            return "Обесточить привод рубильником слева";
        if (!s.panelCleared)
            return s.robotX==4 && s.robotY==0
                ? "Нажмите E у сервисного канала: управление манипулятором R-02"
                : "Пульт R-02 справа внизу: нажмите E и задайте маршрут к фиксатору E1";
        if (!s.ventilating)
            return "На правом пульте проверить и запустить три вентилятора";
        return "Пройти в пульт очистки через дверь справа";
    }
    if (!s.manual)
        return "Осмотреть рукописную записку на столе слева";
    if (!s.filterTaken)
        return "Найти чистую кассету в нижнем отсеке фильтров";
    if (!s.filterReady())
        return "Сравнить манометры и заменить забитую кассету № 2";
    if (!s.city)
        return "На правом терминале подготовить подачу воздуха в город";
    return "Осмотреть город за стеклом";
}
void Game::bioRoom(int r) {beginRoomFade([this,r]{bioRoomNow(r);});}
// При фактической смене комнаты одновременно обновляем номер помещения и положение камеры.
void Game::bioRoomNow(int r) {
    bio.state.room = r;
    camera = {};
    camera.x = -1.4f;
    camera.z = 6.3f;
    camera.aimAt({0, 1.8f, 0});
    panel.clear();
    editor = {};
    dragging = false;
    bio.result = {};
    bio.step = 0;
    bio.running = bio.robotRunning = false;
    think(r == 0 ? "Здесь уже легче дышать."
          : r == 1

              ? "Слышишь, как задевает лопасти? Сперва обесточу привод. Потом займёмся каналом."
              : "Воздух движется, но городская линия закрыта. На столе чьи-то пометки.");
    bioNote(r == 2);
    saveBio();
}
// Номер выбранного объекта определяет действие. Доступность проверяем по прогрессу главы.
void Game::bioUse(int id) {
    auto &s = bio.state;
    if (s.stability <= 0 || s.city || bio.running || bio.robotRunning)
        return;
    switch (id) {
    case 0:
        if (s.room == 0)
            s.note = true;
        else
            s.manual = true;
        bioNote(s.room == 2);
        panel = "bioNote";
        break;
    case 1:
        notificationTime = 0;
        panel = "bioSensor";
        break;
    case 2:
        panel = "bioCabinet";
        break;
    case 3:
        if ((s.room == 0 && (!s.sensorReady() || !bio.sensorDoorClosed)) || (s.room == 1 && !s.ventilating)) {
            notify(s.room == 0 ? "Из-за показаний датчика автоматика держит проход закрытым."
                               : "Сначала восстановите вентиляцию.");
            break;
        }
        bioRoom(s.room + 1);
        break;
    case 4:
        s.isolated = true;
        notify("Привод обесточен. Сервисный канал безопасен.");
        think("Теперь можно отправить R-02. Его пульт справа.");
        atmosphere.effect(6, 18);
        break;
    case 5:
        if (!s.isolated) {
            notify("Лопасти могут сдвинуться: сначала обесточьте привод слева.");
            break;
        }
        panel = s.panelCleared ? "bioRobotDone" : "bioChannel";
        think(
            "Панель застряла у решётки. R-02, доберёшься до фиксатора? Я буду смотреть по камере.");
        break;
    case 6:
        if (s.room==1 && !s.panelCleared) {
            if (!s.isolated) { notify("Сначала обесточьте привод рубильником слева."); break; }
            if (s.robotX==4 && s.robotY==0) panel="bioChannel";
            else {
                panel="bioRobot";
                editor={};
                editor.roots=s.route;
                bio.robotLog="Доведите R-02 из A3 к фиксатору E1. Затем откроется манипулятор.";
            }
            break;
        }
        bio.mode = s.room == 1 ? 0 : 1;
        editor = {};
        editor.roots = bio.mode == 0 ? s.ventilation : s.air;
        bio.result = {};
        bio.step = 0;
        panel = "bioTerminal";
        break;
    case 7:
        panel = "bioFilter";
        break;
    case 8:
        notify("Городская линия пока закрыта. Сначала запустите очистку на терминале.");
        break;
    case 9:
        bioRoom(std::max(0, s.room - 1));
        break;
    }
    saveBio();
    syncCursor();
}
// Разбираем события окна, затем передаём ввод активной панели или управлению персонажем.
void Game::bioEvent() {
    bool was = mouseCaptured;
    sf::Event e;
    clicked = released = false;
    while (window.pollEvent(e)) {
        if (chapterEscape(e))
            continue;
        // Закрытие окна обрабатываем независимо от того, какая панель сейчас открыта.
        if (e.type == sf::Event::Closed) {
            saveBio();
            window.close();
            return;
        }
        if (e.type == sf::Event::Resized)
            window.setView(fittedView({e.size.width, e.size.height}));
        if (e.type == sf::Event::LostFocus) {
            focused = false;
            dragging = false;
        }
        if (e.type == sf::Event::GainedFocus)
            focused = true;
        if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left)
            released = true;
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            if (mouseCaptured)
                bioUse(bioTarget());
            else
                clicked = true;
        }
        if (e.type == sf::Event::MouseWheelScrolled &&
            (panel == "bioTerminal" || panel == "bioRobot"))
            editor.scroll = std::clamp(editor.scroll - int(e.mouseWheelScroll.delta) * 35, 0, 1400);
        // Дальше читаем код клавиши только у событий нажатия клавиатуры.
        if (e.type != sf::Event::KeyPressed)
            continue;
        if (e.key.code == sf::Keyboard::F11 || (e.key.code == sf::Keyboard::Enter && e.key.alt)) {
            toggleFullscreen();
            was = false;
            continue;
        }
        if (e.key.code == sf::Keyboard::Space) {
            intro = 4;
            bio.opening = 4;
            // После восстановления воздуха показываем результат работы городской системы.
            if (bio.state.city)
                bio.ending = 15;
        }
        if (e.key.code == sf::Keyboard::M) {
            tvMuted = !tvMuted;
            bio.voice.setVolume(tvMuted || testMode ? 0.f : 60.f);
        }
        if (e.key.code == sf::Keyboard::F5) {
            saveBio();
            notify("Третья глава сохранена.");
        }
        if (e.key.code == sf::Keyboard::F9 && !bio.running && !bio.robotRunning)
            startBio(true);
        if (e.key.code == sf::Keyboard::Escape) {
            if (bio.running || bio.robotRunning) {
                notify("Оборудование выполняет программу. Дождитесь остановки.");
                continue;
            }
            panel.clear();
            cursorFree = !cursorFree;
            dragging = false;
        }
        if (e.key.code == sf::Keyboard::Tab && panel.empty())
            cursorFree = !cursorFree;
        if (e.key.code == sf::Keyboard::I && !bio.running && !bio.robotRunning)
            panel = panel == "bioInventory" ? "" : "bioInventory";
        if (e.key.code == sf::Keyboard::J && !bio.running && !bio.robotRunning)
            panel = panel == "bioJournal" ? "" : "bioJournal";
        // Планшет открывается общей функцией, которая учитывает доступность устройства в этой главе.
        if (e.key.code == sf::Keyboard::T)
            toggleAtlas();
        if (e.key.code == sf::Keyboard::E && panel.empty() && intro > 3.4f && bio.opening >= 3.4f)
            bioUse(bioTarget());
    }
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    syncCursor();
    if (mouseCaptured) {
        const auto anchor = window.mapCoordsToPixel({640, 400});
        const auto cursor = sf::Mouse::getPosition(window);
        if (was) {
            const auto delta = cursor - anchor;
            camera.look(float(delta.x), float(delta.y));
        }
        sf::Mouse::setPosition(anchor, window);
    }
}
void Game::bioRun(bool apply) {
    if (bio.running || bio.robotRunning)
        return;
    bio.apply = apply;
    bio.step = 0;
    bio.stepClock = 0;
    dragging = false;
    if (panel == "bioRobot") {
        bio.robotInstructions.clear();
        bool valid = true;
        int budget = 0;
        std::function<void(const std::vector<Block> &, int)> flatten = [&](const auto &a,
                                                                           int depth) {
            if (depth > 6) {
                valid = false;
                return;
            }
            for (const auto &b : a) {
                if (++budget > 192) {
                    valid = false;
                    return;
                }
                if (b.op == Op::Loop) {
                    if (b.count < 1 || b.count > 6 || b.children.empty()) {
                        valid = false;
                        return;
                    }
                    for (int i = 0; i < b.count; ++i)
                        flatten(b.children, depth + 1);
                } else if (b.op == Op::Spin || b.op == Op::LightsOff || b.op == Op::CoolingOn ||
                           b.op == Op::IfModule)
                    bio.robotInstructions.push_back(b.op);
                else
                    valid = false;
            }
        };
        flatten(editor.roots, 0);
        bio.state.route = editor.roots;
        if (!bio.state.isolated || !valid || bio.robotInstructions.empty()) {
            notify("Обесточьте привод и соберите маршрут из команд робота.");
            return;
        }
        bio.preview = bio.state;
        bio.robotPC = 0;
        bio.robotApply = apply;
        bio.robotRunning = true;
        bio.robotLog = apply ? "R-02 выполняет маршрут" : "Проверка на копии позиции";
        return;
    }
    if (bio.mode == 0)
        bio.state.ventilation = editor.roots;
    else
        bio.state.air = editor.roots;
    bio.result = bio.state.check(editor.roots, bio.mode);
    if (apply && !bio.result.ok) {
        bio.state.error();
        notify(bio.result.message + " Стабильность −20%.");
        saveBio();
        return;
    }
    bio.running = !bio.result.steps.empty();
    notify(apply ? "Программа применяется к оборудованию."
                 : "Безопасная проверка: оборудование не меняется.");
}
// Продвигаем маршрут на одну команду, чтобы движение робота совпало с подсветкой строки.
void Game::bioRobotStep() {

auto &s = bio.robotApply ? bio.state : bio.preview;
    if (bio.robotPC >= bio.robotInstructions.size()) {
        bio.robotRunning = false;
        bio.robotLog = s.robotX == 4 && s.robotY == 0

? "R-02 у фиксатора. Откройте манипулятор."
                           : "Маршрут завершён. Робот остаётся в достигнутой клетке.";
        if (bio.robotApply && s.robotX==4 && s.robotY==0) {
            panel="bioChannel";
            bio.robotLog="R-02 прибыл. Нажмите на манипулятор на изображении: выровнять, опустить, освободить фиксатор.";
        }
        notify(bio.robotLog);
        saveBio();
        return;
    }
    auto op = bio.robotInstructions[bio.robotPC++];
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    int nx = s.robotX + dx[s.robotDir], ny = s.robotY + dy[s.robotDir];
    if (op == Op::LightsOff)
        s.robotDir = (s.robotDir + 3) % 4;
    else if (op == Op::CoolingOn)
        s.robotDir = (s.robotDir + 1) % 4;
    else if (op == Op::Spin || op == Op::IfModule) {
        if (s.walkable(nx, ny)) {
            s.robotX = nx;
            s.robotY = ny;
        } else if (op == Op::Spin) {
            bio.robotRunning = false;
            bio.robotLog = "Проход перекрыт. R-02 остановился перед препятствием.";
            if (bio.robotApply)
                bio.state.error();
            notify(bio.robotLog);
            saveBio();
        }
    }
}
// Продвигаем таймеры по времени кадра и проверяем, пора ли перейти к следующему этапу.
void Game::bioUpdate(float dt) {
    bio.sensorBlend = std::min(1.f,bio.sensorBlend + dt/.35f);
    bio.clock += dt;
    intro += dt;
    if (intro >= 3.4f)
        bio.opening = std::min(4.f, bio.opening + dt);
    updateTextFlow(dt);
    if (thoughtTime <= 0 && !speechActive())
        notificationTime = std::max(0.f, notificationTime - dt);
    saveToast = std::max(0.f, saveToast - dt);
    if (bio.state.city) {
        bio.ending += dt;
        syncCursor();
        return;
    }
    if (bio.state.stability <= 0) {
        panel = "bioLost";
        syncCursor();
        return;
    }
    if (panel.empty() && focused && intro > 3.4f && bio.opening >= 3.4f && !cursorFree) {
        float f = 0, s = 0;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
            f++;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
            f--;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
            s--;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
            s++;
        camera.move(f, s, dt);
        walking = f != 0 || s != 0;
        walkPhase += dt * (walking ? 7.f : 0.f);
    } else
        walking = false;
    if (bio.clock > 9 && !(bio.hints & 1)) {
        bio.hints |= 1;
        think("Здесь слишком сыро. У датчика в центре запотело даже защитное стекло.");
    }
    bio.radioTime += dt;
    if (bio.radioTime >= 7 && !bio.radio.active && bio.radioTime < 8) {
        bio.radio.restart();
        if (!testMode)
            bio.voice.play();
    }
    if (bio.radio.active)
        bio.radio.advance(dt);
    if (bio.running || bio.robotRunning) {
        bio.stepClock += dt;
        if (bio.stepClock > .65f) {
            bio.stepClock = 0;
            if (bio.robotRunning)
                bioRobotStep();
            else if (bio.step < bio.result.steps.size()) {
                ++bio.step;
                if (bio.apply)
                    atmosphere.effect(6, 9);
            } else {
                bio.running = false;
                notify(bio.result.message);
                if (bio.apply && bio.result.ok) {
                    if (bio.mode == 0) {
                        bio.state.ventilating = true;
                        think(
                            "Пошёл воздух. Слышишь? Уже совсем другой звук. Осталась очистка и городская линия.");

} else {
                        bio.state.city = true;
                        bio.ending = 0;
                        panel.clear();
                        think("Свет есть. Вода есть. Теперь и дышать можно.");
                        bio.voice.stop();
                    }
                    saveBio();
                }
            }
        }
    }
    atmosphere.update(dt, bio.state.room, true, bio.state.ventilating,
                      bio.state.room == 1 && !bio.state.isolated && !bio.state.panelCleared,
                      bio.state.ventilating ? 3 : 0, walking, !tvMuted, panel.size() > 0);
    syncCursor();
}

} 
