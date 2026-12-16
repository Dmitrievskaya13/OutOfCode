// Автоматические проверки третьей главы. Они запускают короткие сценарии без игрока и убеждаются, что правила не сломаны.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <iostream>
#include <stdexcept>
namespace ooc {
int Game::smokeBio(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    int n = 0;
    auto expect = [&](bool b, const char *m) {
        ++n;
        if (!b)
            throw std::runtime_error(m);
    };
    // Сохраняем контрольный кадр для визуальной проверки интерфейса после действий теста.
    auto snap = [&](const std::string &name) {
        bioScene();
        hud();
        bioModal();
        if (intro < 3.4f)
            bioCard();
        canvas.display();
        expect(canvas.getTexture().copyToImage().saveToFile((dir / name).string()), "capture");
    };
    // Имитируем щелчок по экранным координатам, чтобы проверить ту же область, которой пользуется игрок.
    auto click = [&](float x, float y) {
        mouse = {x, y};
        clicked = true;
        released = false;
        bioModal();
        clicked = false;
    };
    // Продвигаем игровое время до завершения анимации, прежде чем проверять итоговое состояние.
    auto drain = [&]() {
        for (int i = 0; i < 250 && (bio.running || bio.robotRunning); ++i)
            bioUpdate(.7f);
        expect(!bio.running && !bio.robotRunning, "execution terminates");
    };
    // Воспроизводим захват, перемещение и отпускание блока для проверки позиции вставки.
    auto drag = [&](float x, float y, float tx, float ty) {
        mouse = {x, y};
        clicked = true;
        released = false;
        bioModal();
        clicked = false;
        mouse = {tx, ty};
        released = true;
        bioModal();
        released = false;
    };
    startBio();
    intro = 1.5f;
    snap("01-title.png");
    intro = 4;
    bio.opening = 1.3f;
    snap("02-lift-opening.png");
    bio.opening = 4;
    camera.x = 0;
    camera.z = 6.9f;
    camera.aimAt({0, 2, 0});
    snap("03-greenhouse.png");
    expect(chapter == 3 && bio.state.room == 0, "direct chapter 3");
    expect(bioHintTarget()==0,"opening guidance points to note");
    auto originalYaw=camera.yaw;
    camera.yaw+=3.14159265f;
    snap("03b-guidance-behind-player.png");
    camera.yaw=originalYaw;
    expect(thought.find("E") == std::string::npos, "natural thoughts");
    bioUse(3); updateRoomFade(.7f);
    expect(bio.state.room == 0, "sensor blocks exit");
    bioUse(0); updateRoomFade(.7f);
    expect(bio.state.note, "botanist note");
    snap("04-botanist-note.png");
    panel.clear();
    bioUse(2); updateRoomFade(.7f);
    snap("05-supply-cabinet.png");
    click(650, 405);
    click(170, 620);
    expect(bio.state.probe && bio.state.kit, "supply contents");
    panel="bioInventory";
    snap("05b-inventory-pictures.png");
    bioUse(1); updateRoomFade(.7f);
    snap("sensor-0-closed-wet.png");
    const auto tex=bio.sensorStates.getSize();
    const float sw=tex.x/2.f*.60f,sh=tex.y/3.f*.98f,k=std::min(1100.f/sw,500.f/sh);
    const sf::FloatRect sensorPicture(90+(1100-sw*k)/2,185+(500-sh*k)/2,sw*k,sh*k);
    auto sensorClick=[&](float u,float v) {
        click(sensorPicture.left+sensorPicture.width*u,sensorPicture.top+sensorPicture.height*v);
        bioUpdate(.36f);
    };
    click(850,245);
    expect(!bio.state.sprayOff,"old text button is not interactive");
    sensorClick(.255f,.735f);
    expect(bio.state.sprayOff && bio.state.sensorStage==0,"valve clicked on picture");
    snap("sensor-1-isolated.png");
    sensorClick(.67f,.57f);
    expect(bio.state.sensorStage==1,"cover opened on picture");
    snap("sensor-2-open-wet.png");
    sensorClick(.605f,.56f);
    expect(bio.state.sensorStage==2,"contacts dried on picture");
    snap("sensor-3-empty-dry.png");
    sensorClick(.42f,.70f);
    expect(bio.state.sensorReady() && !bio.sensorDoorClosed,"probe inserted on picture");
    snap("sensor-4-new-probe.png");
    sensorClick(.88f,.51f);
    expect(bio.sensorDoorClosed,"cover closed on picture");
    snap("sensor-5-closed-ready.png");
    expect(bio.state.sensorReady(), "sensor manual repair");
    snap("06-sensor-repaired.png");
    panel.clear();
    bioUse(3); updateRoomFade(.7f);
    expect(bio.state.room == 1, "ventilation unlocked");
    camera.x = 0;
    camera.z = 6.9f;
    camera.aimAt({0, 2, 0});
    snap("07-ventilation.png");
    bioUse(5); updateRoomFade(.7f);
    expect(panel.empty(), "robot isolation required");
    bioUse(4); updateRoomFade(.7f);
    expect(bioHintTarget()==6,"isolated drive points directly to robot console");
    bioUse(6); updateRoomFade(.7f);
    expect(panel=="bioRobot","world console opens robot routing directly");
    bioUse(5); updateRoomFade(.7f);
    snap("08-robot-channel.png");
    click(250, 690);
    expect(panel == "bioRobot", "remote robot console");
    drag(160, 445, 430, 210);
    expect(editor.roots.size() == 1 && editor.roots[0].op == Op::Loop, "drag loop");
    drag(160, 225, 462, 249);
    expect(editor.roots[0].children.size() == 1, "drag into loop");
    editor.roots = {{Op::Loop, 4, {{Op::Spin}}}, {Op::LightsOff}, {Op::Loop, 2, {{Op::Spin}}}};
    snap("09-robot-program.png");
    bioRun(false);
    drain();
    expect(bio.preview.robotX == 4 && bio.preview.robotY == 0 && bio.state.robotX == 0,
           "safe robot preview");
    bioRun(true);
    drain();
    expect(bio.state.robotX == 4 && bio.state.robotY == 0, "robot arrives");
    expect(panel=="bioChannel" && bioHintTarget()==5,"real arrival opens manipulator automatically");
    panel="bioRobot";
    editor = {};
    bioRun(true);
    expect(bio.state.robotX == 4 && bio.state.robotY == 0, "empty program keeps robot position");
    panel = "bioChannel";
    snap("arm-0-arrived.png");
    const auto armTex=bio.channelStates.getSize();
    const float acw=armTex.x/2.f,ach=armTex.y/2.f,ask=std::min(1100.f/acw,440.f/ach);
    const sf::FloatRect armPicture(90+(1100-acw*ask)/2,185+(440-ach*ask)/2,acw*ask,ach*ask);
    auto armClick=[&](float u,float v) {click(armPicture.left+u*armPicture.width,armPicture.top+v*armPicture.height);};
    armClick(.32f,.46f);
    expect(bio.state.robotAligned,"arm aligned through picture");
    snap("arm-1-aligned.png");
    armClick(.615f,.43f);
    expect(bio.state.robotLowered,"gripper moved through picture");
    snap("arm-2-at-latch.png");
    armClick(.795f,.23f);
    snap("arm-3-channel-clear.png");
    expect(bio.state.panelCleared, "robot frees panel");
    panel.clear();
    bioUse(6); updateRoomFade(.7f);
    editor.roots = bio::solution(0);
    bioRun(false);
    drain();
    expect(!bio.state.ventilating, "safe fan preview");
    bioRun(true);
    drain();
    expect(bio.state.ventilating, "fans start");
    snap("10-fans-running.png");
    panel.clear();
    bioUse(3); updateRoomFade(.7f);
    expect(bio.state.room == 2, "purification room");
    camera.x = 0;
    camera.z = 6.9f;
    camera.aimAt({0, 2, 0});
    snap("11-purification.png");
    bioUse(0); updateRoomFade(.7f);
    expect(bio.state.manual, "engineer manual");
    snap("12-handwritten-air-note.png");
    panel.clear();
    bioUse(7); updateRoomFade(.7f);
    snap("13-gauges.png");
    click(850, 225);
    click(850, 300);
    click(850, 370);
    click(850, 435);
    click(850, 500);
    expect(bio.state.filterReady(), "cassette repair");
    snap("14-filter-repaired.png");
    panel.clear();
    bioUse(6); updateRoomFade(.7f);
    editor.roots = bio::solution(1);
    snap("15-air-program.png");
    bioRun(false);
    drain();
    expect(!bio.state.city, "safe air preview");
    bioRun(true);
    drain();
    expect(bio.state.city, "city air restored");
    bio.ending = 5;
    snap("16-restored-city.png");
    bio.ending = 12;
    snap("17-complete.png");
    mouse={900,660};clicked=true;
    bioFinale();clicked=false;
    expect(chapter==4 && window.isOpen(),"chapter 3 completion opens chapter 4 without closing game");
    chapter=3;
    startBio();
    bio.opening = intro = 4;
    bio.state.room = 1;
    bio.state.sensorStage = 3;
    bio.state.isolated = true;
    panel = "bioRobot";
    editor.roots = {{Op::Spin}};
    bioRun(true);
    drain();
    expect(bio.state.robotX == 1, "short route retains position");
    bioRun(true);
    drain();
    expect(bio.state.robotX == 2, "next route begins current cell");
    editor.roots = {{Op::LightsOff}, {Op::Spin}};
    bioRun(true);
    drain();
    expect(bio.state.robotX == 2 && bio.state.robotY == 2 && bio.state.stability == 80,
           "collision penalty without teleport");
    bio.state.stability = 20;
    panel = "bioTerminal";
    bio.mode = 0;
    editor.roots = {{Op::Activate}};
    bioRun(true);
    expect(bio.state.stability == 0, "program failure loses last stability");
    bioUpdate(.1f);
    expect(panel == "bioLost", "loss panel");
    snap("18-loss.png");
    startBio();
    expect(bio.state.stability == 100 && bio.state.room == 0, "restart resets chapter");
    for (int room = 0; room < 3; ++room) {
        bioRoom(room);updateRoomFade(.7f);
        for (int id : room == 0   ? std::vector<int>{0, 1, 2, 3}
                      : room == 1 ? std::vector<int>{4, 5, 6, 3, 9}
                                  : std::vector<int>{0, 7, 6, 8, 9}) {
            auto p = bioPoint(id);
            camera.x = p.x;
            camera.z = id == 9 ? p.z - 2 : p.z + 2;
            camera.aimAt(p);
            if (bioTarget() != id)
                throw std::runtime_error("gaze room " + std::to_string(room) + " id " +
                                         std::to_string(id) + " got " +
                                         std::to_string(bioTarget()));
            expect(true, "gaze target reachable");
        }
    }

    std::cout << "PASS: " << n << " biosphere interface and render checks\n";
    return 0;
}
} 
