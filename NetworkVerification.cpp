// Автоматические проверки сетевой главы. Они подтверждают, что сценарии запуска и ошибки работают предсказуемо.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <iostream>
#include <stdexcept>
namespace ooc {
int Game::smokeNetwork(const std::filesystem::path &dir) {
    std::filesystem::create_directories(dir);
    int n = 0;
    auto expect = [&](bool b, const char *m) {
        ++n;
        if (!b)
            throw std::runtime_error(m);
    };
    // Сохраняем контрольный кадр для визуальной проверки интерфейса после действий теста.
    auto snap = [&](const char *file) {
        networkScene();
        networkHud();
        networkModal();
        if (intro < 3.4f)
            networkCard();
        canvas.display();
        expect(canvas.getTexture().copyToImage().saveToFile((dir / file).string()), "capture");
    };
    // Имитируем щелчок по экранным координатам, чтобы проверить ту же область, которой пользуется игрок.
    auto click = [&](float x, float y) {
        mouse = {x, y};
        clicked = true;
        released = false;
        networkModal();
        clicked = false;
    };
    // Воспроизводим захват, перемещение и отпускание блока для проверки позиции вставки.
    auto drag = [&](float x, float y, float tx, float ty) {
        mouse = {x, y};
        clicked = true;
        released = false;
        networkModal();
        clicked = false;
        mouse = {tx, ty};
        released = true;
        networkModal();
        released = false;
    };
    // Продвигаем игровое время до завершения анимации, прежде чем проверять итоговое состояние.
    auto drain = [&]() {
        for (int i = 0; i < 200 && net.running; ++i)
            networkUpdate(.7f);
        expect(!net.running, "program terminates");
    };
    startNetwork();
    expect(chapter == 4 && net.state.room == 0, "direct chapter 5");
    intro = 1.5f;
    snap("01-title.png");
    intro = 4;
    camera.x = 0;
    camera.z = 6.9f;
    camera.aimAt({0, 2, 0});
    snap("02-receiving.png");
    expect(net.wallSurface.getSize().x>0 && net.floorSurface.getSize().x>0 && net.ceilingSurface.getSize().x>0,"network surfaces loaded");
    auto initialCamera=camera;
    camera.aimAt({-6,2.2f,3});snap("02a-left-wall.png");
    camera.aimAt({6,2.2f,3});snap("02b-right-wall.png");
    camera.aimAt({0,2.2f,8});snap("02c-rear-wall.png");
    camera.aimAt({0,.1f,3});snap("02d-floor.png");
    camera.aimAt({0,4.4f,3});snap("02e-ceiling.png");
    camera=initialCamera;
    networkUse(0); updateRoomFade(.7f);
    expect(net.state.note, "note found");
    snap("03-note.png");
    panel.clear();
    networkUse(3);
    expect(roomFadeClock<0,"locked door does not start transition");
    updateRoomFade(.7f);
    expect(net.state.room == 0, "room gate");
    networkUse(2); updateRoomFade(.7f);
    snap("04-cabinet.png");
    const auto ct=net.cabinetStates.getSize();float cw=ct.x/2.f,ch=ct.y/2.f,k=std::min(1100.f/cw,440.f/ch);
    const sf::FloatRect cabinet(90+(1100-cw*k)/2,185+(440-ch*k)/2,cw*k,ch*k);
    click(cabinet.left+cabinet.width*.35f,cabinet.top+cabinet.height*.52f);
    click(cabinet.left+cabinet.width*.70f,cabinet.top+cabinet.height*.48f);
    expect(net.state.spare && net.state.kit,"picture supplies");
    snap("04b-cabinet-empty.png");
    networkUse(1);updateRoomFade(.7f);
    auto rt=net.receiverStates.getSize();float rw=rt.x/2.f,rh=rt.y/3.f,rk=std::min(1100.f/rw,480.f/rh);
    const sf::FloatRect receiver(90+(1100-rw*rk)/2,185+(480-rh*rk)/2,rw*rk,rh*rk);
    auto part=[&](float u,float v){click(receiver.left+receiver.width*u,receiver.top+receiver.height*v);};
    part(.27f,.40f);snap("receiver-1-off.png");
    part(.39f,.45f);snap("receiver-2-open.png");
    part(.52f,.55f);snap("receiver-3-empty.png");
    part(.52f,.55f);snap("receiver-4-new.png");
    part(.845f,.48f);
    expect(net.state.repairStage==3 && !net.receiverOpen,"picture receiver repair completed");
    snap("05-receiver-repaired.png");
    panel.clear();
    networkUse(6); updateRoomFade(.7f);
    expect(panel == "netReceiverPanel", "physical receiver panel");
    click(150, 465);
    expect(!net.state.receiving, "working receiver not substituted for damaged one");
    click(580, 465);
    expect(net.state.receiving, "third receiver physical button");
    snap("06-index-preview.png");
    panel.clear();
    networkUse(3);
    expect(roomFadeClock>=0,"door starts fade");
    updateRoomFade(.15f);expect(net.state.room==0,"old room remains during fade out");
    networkScene();hud();drawRoomFade();canvas.display();
    expect(canvas.getTexture().copyToImage().saveToFile((dir/"06b-door-fade.png").string()),"door fade capture");
    updateRoomFade(.16f);expect(net.state.room==1,"room changes only under dark fade");
    updateRoomFade(.4f);
    expect(net.state.room == 1, "switch room");
    snap("07-switching.png");
    networkUse(5); updateRoomFade(.7f);
    expect(panel.empty(), "robot safety");
    networkUse(4); updateRoomFade(.7f);
    networkUse(5); updateRoomFade(.7f);
    snap("08-robot-channel.png");
    drag(150,445,430,210);
    expect(editor.roots.size()==1 && editor.roots[0].op==Op::Loop,"robot loop dragged");
    drag(150,225,462,249);
    expect(editor.roots[0].children.size()==1,"robot move inside loop");
    editor.roots={{Op::Loop,4,{{Op::Spin}}},{Op::LightsOff},{Op::Loop,2,{{Op::Spin}}}};
    networkRobotRun(false);
    networkUpdate(.5f);snap("08c-active-command.png");
    for(int i=0;i<40 && net.robotRunning;++i)networkUpdate(.5f);
    expect(net.state.robotX==0 && net.robotPreview.robotX==4 && net.robotPreview.robotY==0,"robot preview safe and reaches E1");
    snap("08b-robot-program.png");
    networkRobotRun(true);
    for(int i=0;i<40 && net.robotRunning;++i)networkUpdate(.5f);
    expect(net.state.robotX==4 && net.state.robotY==0 && net.state.connector,"robot program fixes connector at E1");
    snap("09-robot-goal.png");
    panel.clear();
    networkUse(6); updateRoomFade(.7f);
    drag(150, 225, 430, 210);
    expect(net.program.size() == 1 && net.program[0].op == network::Command::Loop, "loop drag");
    drag(150, 285, 462, 249);
    expect(net.program[0].body.size() == 1, "nested action drop");
    drag(480, 260, 430, 320);
    expect(net.program.size() == 2 && net.program[0].body.empty(), "move outside loop");
    net.program = network::solution(1);
    networkRun(false);
    drain();
    expect(!net.state.linked, "line preview safe");
    snap("10-array-cycle.png");
    networkRun(true);
    drain();
    expect(net.state.linked, "all lines connected");
    panel.clear();
    networkUse(3);
    expect(roomFadeClock>=0,"door starts fade");
    updateRoomFade(.7f);
    expect(net.state.room == 2, "dispatch room");
    snap("11-dispatch.png");
    networkUse(8);updateRoomFade(.7f);
    expect(panel=="netAntenna","last room has only antenna task");
    snap("14-antenna.png");
    for(int i=0;i<10 && !net.state.city;++i)click(1050,395);
    expect(net.state.city && net.state.signal[2]>=60,"antenna alone completes chapter");
    net.ending = 6;
    snap("16-complete.png");
    mouse={960,710};clicked=true;networkScene();clicked=false;
    expect(chapter==4 && loadingAction==25 && loadingClock==0,"core transition starts pixel loading");
    updateLoading(.5f);expect(chapter==4,"loading precedes processor room");
    drawLoading();canvas.display();expect(canvas.getTexture().copyToImage().saveToFile((dir/"16b-core-loading.png").string()),"loading capture");
    updateLoading(.61f);expect(chapter==5 && finalState.arrival>=2.5f,"processor room opens without elevator arrival");
    updateLoading(.7f);expect(loadingClock<0,"processor room fades in");
    startNetwork();
    net.state.stability = 20;
    panel = "netTerminal";
    net.program = {{network::Command::Enable, 5, {}}};
    networkRun(true);
    expect(net.state.stability == 0, "failed apply penalty");
    networkUpdate(.1f);
    expect(panel == "netLost", "loss screen");
    snap("17-loss.png");
    startNetwork();
    expect(net.state.stability == 100, "restart");
    for (int room = 0; room < 3; ++room) {
        net.state.room = room;
        for (int id : room == 0   ? std::vector<int>{0, 1, 2, 3, 6}
                      : room == 1 ? std::vector<int>{0, 4, 5, 6, 3, 9}
                                  : std::vector<int>{8,9}) {
            auto p = networkPoint(id);
            camera.x = p.x;
            camera.z = id == 9 ? p.z - 2 : p.z + 2;
            camera.aimAt(p);
            if (networkTarget() != id)
                throw std::runtime_error("gaze room " + std::to_string(room) + " id " +
                                         std::to_string(id) + " got " +
                                         std::to_string(networkTarget()));
            expect(true, "gaze target");
        }
    }

    std::cout << "PASS: " << n << " chapter 5 interface checks\n";
    return 0;
}
} 
