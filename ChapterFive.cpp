// Четвёртая глава о городской связи. Старое имя файла сохранено для совместимости с проектом.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
namespace ooc {
// Подготавливаем ресурсы главы и сбрасываем временные эффекты, чтобы не перенести их из предыдущей сцены.
void Game::startNetwork(bool resume) {
    mainMenu = false;
    if (!net.loaded) {
        if (!testMode) {
            networkCard();
            canvas.display();
            window.clear();
            window.draw(sf::Sprite(canvas.getTexture()));
            window.display();
        }
        const char *names[] = {"receiving-v2.png", "switching.png", "dispatch.png"};
        for (int i = 0; i < 3; ++i) {
            if (!net.rooms[i].loadFromFile(std::string("assets/chapter5/") + names[i]))
                throw std::runtime_error("Missing chapter 5 room artwork");
            net.rooms[i].setSmooth(true);
        }
        if (!net.wallSurface.loadFromFile("assets/chapter5/wall-panels.png") ||
            !net.floorSurface.loadFromFile("assets/chapter5/floor-tiles.png") ||
            !net.ceilingSurface.loadFromFile("assets/chapter5/ceiling-panels.png"))
            throw std::runtime_error("Missing network room surfaces");
        net.wallSurface.setSmooth(true);
        net.floorSurface.setSmooth(true);
        net.ceilingSurface.setSmooth(true);
        if (!net.cabinetStates.loadFromFile("assets/chapter5/cabinet-states.png") ||
            !net.receiverStates.loadFromFile("assets/chapter5/receiver-states.png"))
            throw std::runtime_error("Missing network interaction images");
        net.cabinetStates.setSmooth(true);net.receiverStates.setSmooth(true);
        waterAssets();
        if (!net.voiceBuffer.loadFromFile("assets/chapter5/network-radio.wav") ||
            !net.radio.load("assets/chapter5/radio-cues.txt"))
            throw std::runtime_error("Missing chapter 5 radio");
        net.voice.setBuffer(net.voiceBuffer);
        net.voice.setRelativeToListener(true);
        net.voice.setAttenuation(0);
        net.voice.setVolume(testMode ? 0.f : 55.f);
        net.loaded = true;
    }
    network::Station s;
    if (resume) {
        std::ifstream f(savePath.parent_path() / "chapter4-network.sav");
        if (!s.read(f)) {
            notify("Сохранение четвёртой главы не найдено или повреждено.");
            return;
        }
    }
    net.state = std::move(s);
    chapter = 4;
    window.setTitle("OUT OF CODE | Chapter 4 - On Air");
    net.receiverOpen=false;net.robotRunning=false;net.robotProgram.clear();
    net.program = net.state.programs[net.state.room];
    net.result = {};
    net.selected.clear();
    net.running = net.dragging = false;
    net.clock = net.ending = net.stepClock = 0;
    net.step = 0;
    net.scroll = 0;
    net.robotLog = "R-02 на связи. Перед работой отключите питание стойки.";
    news.stop();
    radio.stop();
    water.voice.stop();
    water.archiveVoice.stop();
    water.companionVoice.stop();
    bio.voice.stop();
    net.voice.stop();
    net.radio.stop();
    intro = resume ? 4.f : 0;
    panel.clear();
    cursorFree = false;
    camera = {};
    camera.x = -1.2f;
    camera.z = 6.2f;
    camera.aimAt({0, 2, 0});
    transitionTarget = -1;
    notificationTime = thoughtTime = 0;
    think(
        resume
            ? "Продолжу проверку связи."
            : "В городе уже есть свет и вода. Но в эфире — одни помехи. На столе лежат записи связиста.");
    networkNote();
    saveNetwork();
    syncCursor();
}
void Game::saveNetwork() {
    if (testMode)
        return;
    net.state.programs[net.state.room] = net.program;
    auto file = savePath.parent_path() / "chapter4-network.sav", temp = file;
    temp += ".tmp";
    {
        std::ofstream f(temp);
        if (!net.state.write(f)) {
            notify("Не удалось сохранить четвёртую главу.");
            return;
        }
        f.flush();
        if (!f)
            return;
    }
    std::error_code ec;
    std::filesystem::rename(temp, file, ec);
    if (ec) {
        std::filesystem::copy_file(temp, file, std::filesystem::copy_options::overwrite_existing,

ec);
        if (ec) {
            notify("Ошибка сохранения четвёртой главы.");
            return;
        }
        std::filesystem::remove(temp, ec);
    }
    std::ofstream c(savePath.parent_path() / "campaign.txt");
    c << 4;
    saveToast = 2;
}
// Номер устройства связывает его положение в комнате с проверкой наведения.
Point3 Game::networkPoint(int id) const {
    switch (id) {
    case 0:
        return net.state.room == 0 ? Point3{-4.8f, 2.30f, .1f} : Point3{-4.1f, 1.8f, .1f};
    case 1:
        return {.22f, 2.8f, .1f};
    case 2:
        return {3.3f, 2.f, .1f};
    case 3:
        return {5.1f, 2.f, .1f};
    case 4:
        return {-5, 2.2f, .1f};
    case 5:
        return {2.1f, 1.f, .1f};
    case 6:
        return net.state.room == 0   ? Point3{-3.05f, 2.65f, .1f}
               : net.state.room == 1 ? Point3{3.7f, 2.f, .1f}
                                     : Point3{5.f, 1.8f, .1f};
    case 7:
        return {0, 2.5f, .1f};
    case 8:
        return {3.4f, 2.8f, .1f};
    case 9:
        return {0, 1.7f, 7.85f};
    }
    return {};
}
std::string Game::networkName(int id) const {
    switch (id) {
    case 0:
        return "Рукописные записи связиста";
    case 1:
        return "Повреждённый приёмник № 3";
    case 2:
        return "Шкаф с запасными деталями";
    case 3:
        return net.state.room == 0 ? "В коммутаторную" : "В диспетчерскую";
    case 4:
        return "Выключатель сервисного питания";
    case 5:
        return "Канал / пульт R-02";
    case 6:
        return net.state.room == 0   ? "Пульт приёмников"
               : net.state.room == 2 ? "Диспетчерский пульт"

: "Терминал программирования";
    case 7:
        return "Карта районов города";
    case 8:
        return "Ручная настройка антенны";
    case 9:
        return "В предыдущую комнату";
    }
    return "";
}
// По направлению взгляда и расстоянию определяем доступный для взаимодействия объект.
int Game::networkTarget() const {
    auto ids = net.state.room == 0   ? std::vector<int>{0, 1, 2, 3, 6}

: net.state.room == 1 ? std::vector<int>{0, 4, 5, 6, 3, 9}
                                     : std::vector<int>{8,9};
    int hit = -1;
    float best = 100;
    for (int id : ids) {
        auto p = networkPoint(id);
        if (camera.targets(p, 4.5f) && camera.distance(p) < best) {
            best = camera.distance(p);
            hit = id;
        }
    }
    return hit;
}
// Формулируем текущую задачу по уже выполненным действиям игрока.
std::string Game::networkObjective() const {
    const auto &s = net.state;
    if(s.room==2)return "Настройте антенну: добейтесь сигнала не ниже 60%.";
    if (!s.note)
        return "Осмотреть записи связиста на столе слева";
    if (s.room == 0) {
        if (!s.spare && s.repairStage < 3)
            return "Найти запасной модуль в шкафу справа";
        if (s.repairStage < 3)
            return "Заменить модуль третьего приёмника";
        if (!s.receiving)
            return "На пульте слева выбрать третий приёмник — receivers[2]";
        return "Пройти в коммутаторную через дверь справа";
    }
    if (s.room == 1) {
        if (!s.isolated)
            return "Отключить сервисное питание рычагом слева";
        if (!s.connector)
            return "Провести R-02 к соединителю через сервисный канал";
        if (!s.linked)
            return "На терминале проверить и подключить пять линий";
        return "Пройти в диспетчерскую";
    }
    if (!s.manual)
        return "Прочитать заметку о массиве signal на столе";
    if (s.signal[2] < 60)
        return "Настроить антенну третьего района справа";
    if (!s.city)
        return "На карте сравнить signal[i] и подтвердить связь с районами";
    return "Все районы на связи";
}
// Номер выбранного объекта определяет действие. Доступность проверяем по прогрессу главы.
void Game::networkUse(int id) {
    auto &s = net.state;
    if (s.city || s.stability <= 0 || net.running)
        return;
    if(s.room==2 && id!=9){panel="netAntenna";return;}
    switch (id) {
    case 0:
        s.note = true;
        if (s.room == 2)
            s.manual = true;
        networkNote();
        panel = "netNote";
        break;
    case 1:
        panel = "netRepair";
        break;
    case 2:
        panel = "netCabinet";
        break;
    case 3:
        if ((s.room == 0 && !s.receiving) || (s.room == 1 && !s.linked)) {
            notify("Проход откроется после восстановления связи в этой комнате.");
            break;
        }
        beginRoomFade([this]{auto &s=net.state;
        s.programs[s.room] = net.program;
        ++s.room;
        net.program = s.programs[s.room];
        net.result = {};
        net.step = 0;
        net.selected.clear();
        net.scroll = 0;
        camera = {};
        camera.z = 6.2f;
        camera.aimAt({0, 2, 0});
        panel.clear();
        think(
            s.room == 1
                ? "Сигналы принимаются. Теперь нужно провести их к центру. У стойки трещит кабель."

: "Четыре района слышно, а третий молчит. Проверю показания на карте и записи на столе.");
            saveNetwork();
        });
        break;
    case 4:
        s.isolated = true;
        notify("Сервисное питание отключено. Канал безопасен.");
        think("R-02, теперь можно. Я буду смотреть по камере.");
        break;
    case 5:
        if (!s.isolated) {
            notify("Сначала отключите сервисное питание рычагом слева.");
            break;
        }
        panel = "netRobot";
        editor={};editor.roots=net.robotProgram;
        break;
    case 6:
        panel = s.room == 0 ? "netReceiverPanel" : s.room == 2 ? "netMap" : "netTerminal";
        net.result = {};
        net.step = 0;
        break;
    case 7:
        panel = "netMap";
        break;
    case 8:
        panel = "netAntenna";
        break;
    case 9:
        if (s.room > 0) {
            beginRoomFade([this]{auto &s=net.state;
            s.programs[s.room] = net.program;
            --s.room;
            net.program = s.programs[s.room];
            panel.clear();
            net.selected.clear();
            net.result = {};
            net.step = 0;
            camera = {};
            camera.z = 6.2f;
                saveNetwork();
            });
        }
        break;
    }
    saveNetwork();
    syncCursor();
}
// Разбираем события окна, затем передаём ввод активной панели или управлению персонажем.
void Game::networkEvent() {
    bool was = mouseCaptured;
    sf::Event e;
    clicked = released = false;
    while (window.pollEvent(e)) {
        if (chapterEscape(e))
            continue;
        // Закрытие окна обрабатываем независимо от того, какая панель сейчас открыта.
        if (e.type == sf::Event::Closed) {
            saveNetwork();
            window.close();
            return;
        }
        if (e.type == sf::Event::Resized) {
            window.setView(fittedView({e.size.width, e.size.height}));
            was = false;
        }
        if (e.type == sf::Event::LostFocus) {
            focused = false;
            net.dragging = false;
            was = false;
        }
        if (e.type == sf::Event::GainedFocus) {
            focused = true;
            was = false;
        }
        if (e.type == sf::Event::MouseButtonReleased && e.mouseButton.button == sf::Mouse::Left)
            released = true;
        if (e.type == sf::Event::MouseButtonPressed && e.mouseButton.button == sf::Mouse::Left) {
            if (mouseCaptured)
                networkUse(networkTarget());
            else
                clicked = true;
        }
        if (e.type == sf::Event::MouseWheelScrolled && panel == "netTerminal")
            net.scroll = std::clamp(net.scroll - int(e.mouseWheelScroll.delta) * 35, 0, 1500);
        if(e.type==sf::Event::MouseWheelScrolled && panel=="netRobot")
            editor.scroll=std::max(0,editor.scroll-int(e.mouseWheelScroll.delta)*35);
        // Дальше читаем код клавиши только у событий нажатия клавиатуры.
        if (e.type != sf::Event::KeyPressed)
            continue;
        if (e.key.code == sf::Keyboard::F11) {
            toggleFullscreen();
            was = false;
        }
        if (e.key.code == sf::Keyboard::F5)
            saveNetwork();
        if (e.key.code == sf::Keyboard::F9 && !net.running)
            startNetwork(true);
        if (e.key.code == sf::Keyboard::M) {
            tvMuted = !tvMuted;
            net.voice.setVolume(tvMuted || testMode ? 0.f : 55.f);
        }
        if (e.key.code == sf::Keyboard::Space)
            intro = 4;
        if (e.key.code == sf::Keyboard::Escape && !net.running) {
            if (panel.empty())
                cursorFree = !cursorFree;
            else {
                panel.clear();
                net.dragging = false;
                cursorFree = false;
                saveNetwork();
            }
        }
        if (e.key.code == sf::Keyboard::Tab && panel.empty())
            cursorFree = !cursorFree;
        if (e.key.code == sf::Keyboard::I && !net.running)
            panel = "netInventory";
        if (e.key.code == sf::Keyboard::J && !net.running)
            panel = "netJournal";
        // Планшет открывается общей функцией, которая учитывает доступность устройства в этой главе.
        if (e.key.code == sf::Keyboard::T)
            toggleAtlas();
        if (e.key.code == sf::Keyboard::E && panel.empty() && intro > 3.4f)
            networkUse(networkTarget());
    }
    mouse = window.mapPixelToCoords(sf::Mouse::getPosition(window));
    syncCursor();
    if (mouseCaptured) {
        auto anchor = window.mapCoordsToPixel({640, 400});
        auto cursor = sf::Mouse::getPosition(window);
        if (was) {
            auto delta = cursor - anchor;
            camera.look(float(delta.x), float(delta.y));
        }
        sf::Mouse::setPosition(anchor, window);
    }
}
// Готовим маршрут к пошаговому выполнению и различаем проверку и запуск на оборудовании.
void Game::networkRobotRun(bool apply) {
    if(net.robotRunning) return;
    net.robotProgram=editor.roots;net.robotInstructions.clear();net.robotPaths.clear();
    std::function<void(const std::vector<Block>&,int,std::vector<int>)> flatten=[&](const auto &list,int depth,std::vector<int> path) {
        if(depth>5) return;
        for(int index=0;index<int(list.size());++index) {
            if(net.robotInstructions.size()>128) return;
            const auto &b=list[index];auto p=path;p.push_back(index);
            if(b.op==Op::Loop) for(int i=0;i<std::clamp(b.count,1,6);++i) flatten(b.children,depth+1,p);
            else {net.robotInstructions.push_back(b.op);net.robotPaths.push_back(p);}
        }
    };
    flatten(net.robotProgram,0,{});
    if(net.robotInstructions.empty() || net.robotInstructions.size()>128) {
        net.robotLog="Добавьте команды движения и поворотов. Цель — E1.";return;
    }
    net.robotPreview=net.state;net.robotApply=apply;net.robotPreviewMode=!apply;net.robotPC=0;net.robotClock=0;net.robotRunning=true;
    net.robotLog=apply?"R-02 выполняет программу":"Проверка маршрута: настоящее положение не изменится";
}
// Продвигаем маршрут на одну команду, чтобы движение робота совпало с подсветкой строки.
void Game::networkRobotStep() {
    auto &s=net.robotApply?net.state:net.robotPreview;
    if(net.robotPC>=net.robotInstructions.size()) {
        net.robotRunning=false;
        bool goal=s.robotX==4 && s.robotY==0;
        net.robotLog=goal?(net.robotApply?"Цель E1 достигнута. Соединитель закреплён.":"Проверка: E1 достижима. Настоящее положение робота не изменилось."):"Маршрут окончен. Нужно довести робота до E1.";
        if(goal && net.robotApply) {s.connector=true;notify("Соединитель закреплён. Следующий шаг — правый терминал пяти линий.");saveNetwork();}
        return;
    }
    auto op=net.robotInstructions[net.robotPC++];
    if(op==Op::LightsOff)s.robotDir=(s.robotDir+3)%4;
    else if(op==Op::CoolingOn)s.robotDir=(s.robotDir+1)%4;
    else if(op==Op::Spin || op==Op::IfModule) {
        const int dx[]={0,1,0,-1},dy[]={-1,0,1,0};int x=s.robotX+dx[s.robotDir],y=s.robotY+dy[s.robotDir];
        if(s.walkable(x,y)){s.robotX=x;s.robotY=y;}
        else if(op==Op::Spin){net.robotRunning=false;if(net.robotApply)s.error();net.robotLog="Препятствие или граница. Проверьте повороты и число шагов.";}
    }
    const char *command=op==Op::LightsOff?"turnLeft()":op==Op::CoolingOn?"turnRight()":op==Op::IfModule?"if(pathClear()) move()":"move()";
    if(net.robotRunning)net.robotLog=std::string(command)+" · шаг "+std::to_string(net.robotPC)+" / "+std::to_string(net.robotInstructions.size())+" · клетка "+std::string(1,char('A'+s.robotX))+std::to_string(s.robotY+1);
    if(net.robotApply)saveNetwork();
}
void Game::networkRun(bool apply) {
    if (net.running)
        return;
    net.state.programs[net.state.room] = net.program;
    net.result = net.state.check(net.program);
    net.step = 0;
    net.stepClock = 0;
    net.apply = apply;
    net.dragging = false;
    if (apply && !net.result.ok) {
        net.state.error();
        notify(net.result.message + " Стабильность −20%.");
        saveNetwork();
        return;
    }
    net.running = !net.result.frames.empty();
    notify(apply ? "Программа применяется к оборудованию."
                 : "Безопасная проверка на копии состояния.");
}
// Продвигаем таймеры по времени кадра и проверяем, пора ли перейти к следующему этапу.
void Game::networkUpdate(float dt) {
    if (net.robotRunning) {
        net.robotClock+=dt;
        if (net.robotClock>=.45f) {net.robotClock=0;networkRobotStep();}
    }
    net.clock += dt;
    intro += dt;
    updateTextFlow(dt);
    if (thoughtTime <= 0 && !speechActive())
        notificationTime = std::max(0.f, notificationTime - dt);
    saveToast = std::max(0.f, saveToast - dt);
    // После восстановления связи показываем ответы городских районов.
    if (net.state.city) {
        net.ending += dt;
        syncCursor();
        return;
    }
    if (net.state.stability <= 0) {
        panel = "netLost";
        syncCursor();
        return;
    }
    if (panel.empty() && focused && !cursorFree && intro > 3.4f) {
        float forward = 0, side = 0;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W))
            forward++;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S))
            forward--;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A))
            side--;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D))
            side++;
        camera.move(forward, side, dt);
        walking = forward != 0 || side != 0;

} else
        walking = false;
    if (net.clock > 7 && net.clock - dt <= 7) {
        net.radio.restart();
        if (!testMode)
            net.voice.play();
    }
    if (net.radio.active)
        net.radio.advance(dt);
    if (net.running) {
        net.stepClock += dt;
        if (net.stepClock > .65f) {
            net.stepClock = 0;
            if (net.step < net.result.frames.size())
                ++net.step;
            else {
                net.running = false;
                notify(net.result.message);
                if (net.apply && net.result.ok) {
                    if (net.state.room == 0) {
                        net.state.receiving = true;
                        think(
                            "Поймал! Северный район пытается дозваться. Значит, они всё это время были там.");
                    } else if (net.state.room == 1) {
                        net.state.linked = true;
                        think("Пять линий подключены. Теперь можно проверить городскую карту.");
                    } else {
                        net.state.city = true;
                        net.ending = 0;
                        panel.clear();
                        net.voice.stop();
                        think("Ну вот. Теперь хотя бы слышим друг друга.");
                    }
                    saveNetwork();
                }
            }
        }
    }
    atmosphere.update(dt, net.state.room, true, true,
                      net.state.room == 0 && net.state.repairStage < 3, 0, walking, !tvMuted,
                      !panel.empty());
    syncCursor();
}

} 
