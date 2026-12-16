// Автоматические проверки второй главы. Они проходят важные шаги сценария без ручной игры.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <iostream>
#include <stdexcept>
namespace ooc {
int Game::smokeWater(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    int checks = 0;
    auto expect = [&](bool v, const char *label) {
        ++checks;
        if (!v)
            throw std::runtime_error(label);
    };
    // Сохраняем контрольный кадр для визуальной проверки интерфейса после действий теста.
    auto snap = [&](const char *name) {
        clicked = false;
        released = false;
        scene();
        hud();
        modal();
        if (intro < 3.4f)
            chapterCard();
        canvas.display();
        expect(canvas.getTexture().copyToImage().saveToFile((dir / name).string()),
               "water screenshot");
    };
    // Имитируем щелчок по экранным координатам, чтобы проверить ту же область, которой пользуется игрок.
    auto click = [&](float x, float y) {
        mouse = {x, y};
        clicked = true;
        released = false;
        waterModal();
        clicked = false;
    };
    // Воспроизводим захват, перемещение и отпускание блока для проверки позиции вставки.
    auto drag = [&](float x, float y, float tx, float ty) {
        mouse = {x, y};
        clicked = true;
        released = false;
        waterModal();
        clicked = false;
        mouse = {tx, ty};
        released = true;
        waterModal();
        released = false;
    };
    bool safe = true;
    for (int i = 0; i < 256; ++i) {
        std::string invalid(1, char(i));
        safe = safe && safeText(invalid).getSize() == 1;
        text(invalid, 40, 30, 13);
        wrapped(invalid, 40, 50, 800, 13, sf::Color::White);
        centered(invalid, 70, 13, sf::Color::White);
    }
    expect(safe, "malformed bytes safe in SFML text, wrap, and center");
    chapter = 1;
    state.won = true;
    state.room = 2;
    panel = "win";
    finaleTime = 11;
    mouse = {900, 690};
    clicked = true;
    finale();
    clicked = false;
    expect(chapter == 2 && water.state.room == 0, "chapter 1 next starts chapter 2");
    intro = 1.5f;
    snap("01-chapter-card.png");
    intro = 4;
    expect(thought.find("нажму") == std::string::npos && thought.find("E") == std::string::npos,
           "hero thoughts stay in character");
    expect(waterHintTarget() == 10, "opening hint points to engineer note");
    water.moveFade = 0;
    camera.x = -.7f;
    camera.z = 6.9f;
    camera.aimAt({0, 2.f, 0});
    snap("02-filtration-room.png");
    for (int id = 10; id <= 16; ++id) {
        auto point = waterPoint(id);
        camera.x = point.x;
        camera.z = id == 16 ? point.z - 2 : point.z + 2;
        camera.aimAt(point);
        expect(waterTarget() == id, "filtration object reachable by gaze");
    }
    camera.x = -.7f;
    camera.z = 6.9f;
    camera.aimAt({0, 2.f, 0});
    waterUse(10); updateRoomFade(.7f);
    expect(water.state.note && panel == "waterNote", "note found");
    snap("03-engineer-note.png");
    waterClose();
    expect(water.state.archive && water.archivePlaying, "close note signals archive");
    waterUse(11); updateRoomFade(.7f);
    expect(water.dialogue.cues.size() == 6 && water.dialogueBuffer.getDuration().asSeconds() > 40,
           "two-engineer voiced recording loaded");
    waterUpdate(8);
    snap("04-archive.png");
    waterClose();
    waterUse(12); updateRoomFade(.7f);
    click(350,400);
    expect(water.state.filterStage==0 && !water.state.isolated,"pressure blocks opening");
    click(650,450);
    click(350,400);
    expect(water.state.filterStage==1 && water.state.isolated,"filter isolation and removal");
    waterUse(13); updateRoomFade(.7f);
    snap("04b-supply-open.png");
    click(210,350);
    expect(water.state.mesh,"spare mesh pickup");
    snap("04c-supply-after-pickup.png");
    waterUse(12); updateRoomFade(.7f);
    click(350,400);
    click(350,400);
    expect(water.state.filterStage==3,"filter lid closed");
    snap("05a-filter-closed.png");
    click(650,450);
    expect(water.state.filterReady(),"filter manual repair completed");
    snap("05-filter-service.png");
    waterUse(14); updateRoomFade(.7f);
    expect(water.state.diagnosed, "diagnosis after repair");
    waterUse(15); updateRoomFade(.7f);
    expect(water.state.room == 1, "enter workshop");
    expect(!water.archivePlaying && !water.dialogue.active && water.archiveVoice.getStatus()!=sf::Sound::Playing,"archive stops between rooms");
    water.moveFade = 0;
    snap("06-workshop-before-robot.png");
    waterUse(20); updateRoomFade(.7f);
    click(350, 400);
    expect(water.state.attempted && panel == "waterReach", "manual reach attempt");
    waterUpdate(1.4f);
    snap("06b-reaching-hand.png");
    waterUpdate(1.5f);
    expect(panel == "waterHatch", "failed reach resolves");
    waterClose();
    waterUpdate(2.1f);
    expect(water.state.discovered && !water.state.robot.activated(),
           "robot discovery after failure");
    for (int id : {20, 21, 22, 23, 25, 26, 27}) {
        auto point = waterPoint(id);
        camera.x = point.x;
        camera.z = id == 27 ? point.z - 2 : point.z + 2;
        camera.aimAt(point);
        expect(waterTarget() == id, "workshop object reachable by gaze");
    }
    camera.x = -.7f;
    camera.z = 6.9f;
    camera.aimAt({0, 2.f, 0});
    snap("07-robot-under-crate.png");
    expect(waterHintTarget() == 21, "beeping crate is next interaction");
    waterUse(21); updateRoomFade(.7f);
    expect(panel.empty() && water.state.toolRemoved && water.state.robot.activated(),
           "single direct interaction removes crate and frees robot");
    expect(water.chatting && water.companionChat.cues.size() == 8 &&
               water.companionBuffer.getDuration().asSeconds() > 20,

           "extended hero and beeping robot encounter");
    waterUpdate(1.3f);
    snap("07a-companion-conversation.png");
    waterUpdate(2);
    expect(water.chatting && water.departure == 0, "robot waits through the conversation");
    for (int i = 0; i < 120 && water.chatting; ++i)
        waterUpdate(.5f);
    expect(!water.chatting && water.departure > 0, "robot leaves after the conversation");
    waterUpdate(1.3f);
    snap("07b-robot-departure.png");
    waterUpdate(3);
    expect(waterHintTarget() == 22 && notification.find("пульте") != std::string::npos,

           "controls move to console after departure");
    snap("07-robot-discovery.png");
    waterUse(22); updateRoomFade(.7f);
    drag(200, 505, 410, 205);
    expect(water.state.robot.program().size() == 1 &&
               water.state.robot.program()[0].op == water::Op::For,
           "robot palette loop drag");
    drag(200, 220, 440, 245);
    expect(water.state.robot.program()[0].body.size() == 1, "robot move dragged inside loop");
    drag(460, 263, 412, 316);
    expect(water.state.robot.program().size() == 2 && water.state.robot.program()[0].body.empty(),
           "robot move dragged after closing brace");
    water.state.robot.clear();
    auto &r = water.state.robot;
    auto add = [&](water::Op op, int n = 1) {
        return r.insert(int(r.program().size()), -1, {op, n, {}});
    };
    auto loop = [&](int n) {
        return r.insert(int(r.program().size()), -1,
                        {water::Op::For, n, {{water::Op::Move, 1, {}}}});
    };
    loop(6);
    add(water::Op::Left);
    loop(4);
    add(water::Op::Take);
    waterRobotRun(false);
    for (int i = 0; i < 100 && water.running; ++i)
        waterUpdate(.6f);
    expect(r.mission() == water::Mission::Fetch &&
               water.preview.mission() == water::Mission::Return,
           "robot UI simulation safe");
    snap("08-robot-program.png");
    waterRobotRun(true);
    for (int i = 0; i < 100 && water.running; ++i)
        waterUpdate(.6f);
    expect(r.mission() == water::Mission::Return && water.state.stability == 100,
           "outbound application");
    waterUse(23); updateRoomFade(.7f);
    snap("09-bypass.png");
    click(350, 430);
    expect(r.bypassOn(), "manual bypass");
    add(water::Op::Left);
    loop(6);
    add(water::Op::Left);
    loop(2);
    add(water::Op::Left);
    loop(3);
    add(water::Op::Right);
    loop(2);
    add(water::Op::Right);
    loop(3);
    add(water::Op::Install);
    waterUse(22); updateRoomFade(.7f);
    waterRobotRun(true);
    for (int i = 0; i < 100 && water.running; ++i)
        waterUpdate(.6f);
    expect(r.mission() == water::Mission::AtDock, "robot returns");
    waterUse(24); updateRoomFade(.7f);
    click(650, 480);
    expect(r.connectorReady(), "cassette preparation");
    click(250, 400);
    expect(panel == "waterArm", "arm editor opens");
    for (int i = 0; i < 4; ++i)
        drag(200, 240 + i * 65.f, 500, 215 + i * 53.f);
    expect(r.armProgram().size() == 4, "arm blocks dragged");
    snap("10-manipulator.png");
    click(130, 620);
    for (int i = 0; i < 20 && water.running; ++i)
        waterUpdate(.6f);
    expect(r.mission() == water::Mission::AtDock &&
               water.preview.mission() == water::Mission::Delivered,
           "arm safe preview");
    click(300, 620);
    for (int i = 0; i < 20 && water.running; ++i)
        waterUpdate(.6f);
    expect(r.mission() == water::Mission::Delivered, "arm actual delivery");
    waterUse(24); updateRoomFade(.7f);
    snap("10b-cartridge-in-cassette.png");
    click(650, 480);
    expect(water.state.cartridge, "take cartridge from dock");
    snap("10c-cassette-after-pickup.png");
    panel="waterInventory";
    snap("10d-inventory-pictures.png");
    waterUse(25); updateRoomFade(.7f);
    click(350, 400);
    click(350, 400);
    expect(water.state.installed && !water.state.cartridge,
           "faulty removed and cartridge installed");
    waterUse(26); updateRoomFade(.7f);
    water.moveFade = 0;
    expect(water.state.room == 2, "enter pump room");
    snap("11-pump-room.png");
    waterUse(30); updateRoomFade(.7f);
    expect(regulationViewed && water.noteSurface.getSize() == sf::Vector2u(1120, 700),
           "handwritten note is a rendered document");
    snap("11a-handwritten-note.png");
    waterClose();
    for (int id = 30; id <= 35; ++id) {
        auto point = waterPoint(id);
        camera.x = point.x;
        camera.z = id == 35 ? point.z - 2 : point.z + 2;
        camera.aimAt(point);
        expect(waterTarget() == id, "pump hall object reachable by gaze");
    }
    camera.x = -.7f;
    camera.z = 6.9f;
    camera.aimAt({0, 2.f, 0});
    waterUse(31); updateRoomFade(.7f);
    click(300, 370);
    click(630, 370);
    click(630, 370);
    click(960, 370);
    expect(water.state.routed(), "manual water routing");
    snap("12-valves.png");
    waterUse(32); updateRoomFade(.7f);
    drag(210, 230, 430, 205);
    expect(editor.roots.size() == 1 && editor.roots[0].op == Op::IfModule, "pump condition drag");
    drag(210, 290, 450, 245);
    expect(editor.roots[0].children.size() == 1 && editor.roots[0].children[0].op == Op::Loop,
           "pump loop into condition");
    editor.roots = {{Op::IfModule,

1,
                     {{Op::Loop, 3, {{Op::Spin}}}, {Op::Loop, 3, {{Op::Vent}}}, {Op::Connect}}}};
    waterPumpRun(false);
    for (int i = 0; i < 30 && water.pumpRunning; ++i)
        waterUpdate(.9f);
    expect(water.pumpResult.ok && !water.state.waterOn, "pump safe preview");
    snap("13-pump-program.png");
    waterPumpRun(true);
    for (int i = 0; i < 30 && water.pumpRunning; ++i)
        waterUpdate(.9f);
    expect(water.state.waterOn && water.state.following, "water restored and companion");
    expect(water.restoredAnnouncements.active && !water.restoredAnnouncements.subtitle().empty(),"restoration speech has subtitles");
    expect(waterHintTarget()==34,"water restored points to lift even without rereading manual");
    waterClose();
    water.moveFade = 0;
    snap("14-water-restored.png");
    for (int room = 0; room < 3; ++room) {
        water.state.room = room;
        panel.clear();
        camera.x = -.6f;
        camera.z = 6.8f;
        camera.aimAt({0, 2.f, 0});
        water.moveFade = 0;
        std::string name = "room-" + std::to_string(room + 1) + "-overview.png";
        snap(name.c_str());
        camera.aimAt({-6, 2.4f, 4.f});
        name = "room-" + std::to_string(room + 1) + "-side.png";
        snap(name.c_str());
    }
    water.state.room = 2;
    waterUse(34); updateRoomFade(.7f);
    expect(water.state.lift && panel == "waterLift", "lift to biosphere");
    water.ending = 1.8f;
    expect(waterFinalePhase() == 0, "finale begins with boarding");
    snap("15a-boarding-with-robot.png");
    water.ending = 4.6f;
    expect(waterFinalePhase() == 1, "doors close before city flow");
    snap("15b-doors-closing.png");
    water.ending = 5.6f;
    snap("15c-doors-closed.png");
    water.ending = 9;
    expect(waterFinalePhase() == 2, "water travels through the city mains after doors close");
    snap("16a-city-pipeline-filling.png");
    water.ending = 12.2f;
    snap("16b-city-pipeline-full.png");
    water.ending = 14;
    expect(waterFinalePhase() == 3, "chapter completion keeps next sector behind closed doors");
    snap("17-chapter-complete.png");
    auto original = savePath, waterPath = water.savePath;
    savePath = dir / "first.sav";
    water.savePath = dir / "water.sav";
    testMode = false;
    saveWater();
    testMode = true;
    water.state.room = 0;
    startWater(true);
    expect(water.state.room == 2 && water.state.waterOn && water.state.lift,
           "resume second chapter");
    water::WaterState oldActivation;
    oldActivation.attempted = oldActivation.discovered = oldActivation.toolRemoved = true;
    oldActivation.filterStage = 4;
    oldActivation.save(water.savePath);
    startWater(true);
    expect(water.state.robot.activated(),
           "older save after removing blocker activates R-02 without softlock");
    savePath = original;
    water.savePath = waterPath;
    startWater();
    intro = 4;
    water.state.room = 2;
    water.state.installed = true;
    water.state.faultyRemoved = true;
    water.state.filterStage = 4;
    water.state.valves = {1, 2, 1};
    editor.roots = {{Op::Vent}};
    waterPumpRun(false);
    expect(water.state.stability == 100, "bad check no damage");
    for (int i = 0; i < 5 && water.pumpRunning; ++i)
        waterUpdate(.9f);
    for (int i = 0; i < 5; ++i)
        waterPumpRun(true);
    expect(water.state.stability == 0, "failed launches lose stability");
    waterUpdate(.1f);
    expect(panel == "waterLose", "loss panel");
    click(600, 450);
    expect(water.state.stability == 100 && water.state.room == 0, "chapter restart");
    intro = 4;
    water.state.robot.activate();
    water.state.robot.insert(0, -1, {water::Op::Move});
    waterRobotRun(true);
    for (int i = 0; i < 8 && water.running; ++i)
        waterUpdate(.6f);
    expect(water.state.robot.robot() == water::Cell{1, 4} && water.state.stability == 100,
           "short applied route keeps B5 without penalty");
    water.state.robot.clear();
    water.state.robot.insert(0, -1, {water::Op::Move});
    waterRobotRun(false);
    for (int i = 0; i < 8 && water.running; ++i)
        waterUpdate(.6f);
    expect(water.state.robot.robot() == water::Cell{1, 4} &&
               water.preview.robot() == water::Cell{2, 4},
           "preview uses current position but preserves real robot");
    waterRobotRun(true);
    for (int i = 0; i < 8 && water.running; ++i)
        waterUpdate(.6f);
    expect(water.state.robot.robot() == water::Cell{2, 4}, "next launch continues from B5");
    water.state.robot.clear();
    chapter = 1;
    expect(water.state.robot.program().empty(), "new chapter clears programs");
    std::cout << "PASS: " << checks << " chapter 2 interface and render checks\n";
    return 0;
}
} 
