// Интерфейс второй главы: записки, архивная запись, шкаф, фильтр, робот и панели управления.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <cmath>
namespace ooc {
namespace {
const sf::Color paper(237, 232, 218), dim(151, 164, 163), teal(102, 193, 177), red(204, 64, 55),
    gold(220, 169, 100);
}
// Поверх сцены выводим состояние главы и доступные действия. Открытая панель меняет доступность элементов.
void Game::waterHud() {
    auto &w = water.state;
    if (w.lift)
        return;
    text("ГЛАВА 02", 33, 25, 10, red);
    text("ЧИСТЫЙ ПОТОК", 32, 43, 19, paper);
    const char *places[] = {"ЗАЛ ФИЛЬТРАЦИИ", "РЕМОНТНЫЙ ОТСЕК", "НАСОСНЫЙ ЗАЛ"};
    text(places[w.room], 34, 72, 10, dim);
    rounded(1041, 25, 206, 58, 10, sf::Color(4, 15, 20, 215), sf::Color(72, 174, 166, 130));
    text("СТАБИЛЬНОСТЬ", 1056, 37, 10, paper);
    text(std::to_string(w.stability) + "%", 1183, 34, 16, w.stability > 40 ? teal : red);
    box(1057, 65, 174, 2, sf::Color(47, 78, 78));
    box(1057, 65, 1.74f * w.stability, 2, w.stability > 40 ? teal : red);
    if (panel.empty()) {
        if (w.room == 0 && !w.note) drawItemGlow(waterPoint(10));
        if (false ) {
        rounded(25, 102, 640, 67, 10, sf::Color(4, 15, 20, 210), sf::Color(194, 64, 55, 185));
        text("СЕЙЧАС", 40, 113, 10, red);
        wrapped(waterObjective(), 40, 132, 605, 17, paper);
        }
        int hint = waterHintTarget();
        if (false ) {
            auto p = waterPoint(hint);
            float dx = p.x - camera.x, dy = p.y - camera.y, dz = p.z - camera.z;
            float forward = std::sin(camera.yaw) * dx - std::cos(camera.yaw) * dz;
            float depth = dy * std::sin(camera.pitch) + forward * std::cos(camera.pitch);
            if (depth > .2f) {
                float side = std::cos(camera.yaw) * dx + std::sin(camera.yaw) * dz,
                      vertical = dy * std::cos(camera.pitch) - forward * std::sin(camera.pitch);
                float sx = 640 + side / depth * 785, sy = 400 - vertical / depth * 785;
                if (sx > 45 && sx < 1235 && sy > 190 && sy < 590) {
                    float pulse = .5f + .5f * std::sin(water.clock * 2.4f), radius = 21 + 6 * pulse;
                    glow(sx, sy, radius * 2.6f, sf::Color(242, 184, 80, 55));
                    sf::CircleShape ring(radius, 48);
                    ring.setOrigin(radius, radius);
                    ring.setPosition(sx, sy);
                    ring.setFillColor(sf::Color(222, 170, 76, 45));
                    ring.setOutlineThickness(3);
                    ring.setOutlineColor(sf::Color(255, 220, 144, 245));
                    canvas.draw(ring);
                    float lx = std::clamp(sx - 145, 35.f, 945.f);
                    rounded(lx, sy + 32, 300, 34, 7, sf::Color(4, 13, 17, 215),
                            sf::Color(211, 167, 88, 160));
                    text(waterName(hint), lx + 11, sy + 40, 14, gold);
                }
            }
        }
        int target = waterTarget();
        circle(640, 400, 2, target >= 0 ? paper : dim);
        if (target >= 0) {
            rounded(420, 447, 440, 48, 5, sf::Color(0, 0, 0, 125));
            rounded(433, 457, 26, 26, 3, paper);
            text("E", 441, 460, 15, sf::Color(12, 17, 17));
            text(waterName(target), 475, 460, 16, paper);
        }
        drawHeroThought();
        if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0 && !water.archivePlaying && !water.chatting &&
            !water.announcements.active) {
            rounded(810, 102, 437, 112, 10, sf::Color(4, 15, 20, 205), sf::Color(72, 174, 166, 90));
            text("ДЕЙСТВИЕ", 828, 113, 9, teal);
            wrapped(notification, 828, 134, 400, 16, paper);
        }
        if (subtitlesEnabled && water.radioTime >= 1 && !water.archivePlaying && !water.chatting &&
            water.announcements.active && water.voiceBuffer.getDuration().asSeconds() > 0) {
            rounded(166, 620, 948, 82, 5, sf::Color(0, 0, 0, 120));
            text("РАДИО · ГОРОДСКАЯ СЛУЖБА", 186, 630, 10, dim);
            wrapped(water.announcements.subtitle(), 186, 650, 906, 18, paper);
        }
        if (subtitlesEnabled && water.restoredAnnouncements.active) {
            rounded(166,620,948,82,5,sf::Color(0,0,0,160));
            text("РАДИО / ГОРОДСКАЯ СЛУЖБА",186,630,10,dim);
            wrapped(water.restoredAnnouncements.subtitle(),186,650,906,18,paper);
        }
        if (water.archivePlaying) {
            rounded(166, 620, 948, 82, 5, sf::Color(0, 0, 0, 120));
            text("CAM 04 · РАЗГОВОР ИНЖЕНЕРОВ", 186, 630, 10, dim);
            wrapped(water.archiveLine(), 186, 650, 906, 18, paper);
        }
        if (water.chatting) {
            rounded(166, 620, 948, 82, 5, sf::Color(0, 0, 0, 145));
            text("ГЕРОЙ / R-02", 186, 630, 10, teal);
            wrapped(water.companionChat.subtitle(), 186, 650, 906, 18, paper);
        }
        if (cursorFree)
            text("КУРСОР СВОБОДЕН · TAB — ВЕРНУТЬСЯ К ОСМОТРУ", 438, 600, 11, paper);
        if (iconButton(0, 1007, 718, "I", "Инвентарь и состояние предметов"))
            panel = "waterInventory";
        if (iconButton(1, 1069, 718, "J", "Журнал, архив и найденные сведения"))
            panel = "waterJournal";
        if (false )
            panel = "waterControls";
        if (iconButton(3, 1193, 718, "F5", "Сохранить обе главы")) {
            saveWater();
            notify("Прогресс второй главы сохранён.");
        }
    }
    text("WASD  ДВИЖЕНИЕ     МЫШЬ  ОСМОТР     E  ДЕЙСТВИЕ     TAB  КУРСОР", 33, 758, 10, dim);
    if (saveToast > 0)
        text("ПРОГРЕСС СОХРАНЁН", 1021, 692, 11, teal);
}
// Имя открытой панели определяет, какое оборудование показать крупным планом и где обрабатывать щелчки.
void Game::waterModal() {
    auto &w = water.state;
    if (panel.empty())
        return;
    auto changed = [&](const std::string &msg) {
        notify(msg);
        saveWater();
        atmosphere.effect(4, 14.f);
        clicked = false;
    };
    if (panel == "waterLift") {
        waterFinale();
        return;
    }
    if (panel == "waterLose") {
        box(0, 0, 1280, 800, sf::Color(4, 4, 6, 225));
        centered("КОНТУР ОТКЛЮЧЁН", 240, 45, red);
        centered("Проверяйте программу перед применением.", 330, 21, paper);
        if (button(420, 430, 440, 50, "Повторить вторую главу"))
            startWater();
        return;
    }
    if (panel == "waterCamera") {
        frame("СЕРВИСНАЯ КАМЕРА / R-02", water.previewMode
                                             ? "БЕЗОПАСНАЯ ПРОВЕРКА"
                                             : "ЖИВОЕ ИЗОБРАЖЕНИЕ / схема сервисного коридора");
        waterCamera(115, 215, 76);
        auto &r = water.previewMode ? water.preview : w.robot;
        wrapped(r.log(), 710, 230, 470, 22, paper);
        if (button(710, 430, 460, 44,
                   water.grid ? "Скрыть координатную сетку" : "Показать координатную сетку"))
            water.grid = !water.grid;
        if (water.running &&
            button(710, 495, 460, 44, water.paused ? "Продолжить" : "Приостановить"))
            water.paused = !water.paused;
        if (button(710, 575, 460, 44, "Вернуться к программе"))
            panel = "waterRobot";
    } else if (panel == "waterRobot")
        waterRobotEditor();
    else if (panel == "waterArm")
        waterArm();
    else if (panel == "waterPump")
        waterPumpEditor();
    else if (panel == "waterNote") {
        frame("ЗАПИСКА ИНЖЕНЕРА", "СЕКТОР 02 / можно перечитывать из журнала");
        rounded(270, 185, 730, 455, 3, sf::Color(213, 202, 173));
        sf::Color ink(54, 50, 42);
        text("ТЕХНИЧЕСКАЯ ЗАМЕТКА", 320, 226, 26, ink);
        text("Сектор 02", 320, 282, 19, ink);
        wrapped(
            "Проверить привод главного клапана при следующем обслуживании. Возможны сбои автоматического управления. Не забыть!",
            320, 344, 620, 24, ink);
        text("— Дежурный инженер", 610, 553, 21, ink);
    // Текущая позиция записи определяет реплику инженера и возможность перейти дальше.
    } else if (panel == "waterArchive") {
        frame("АРХИВ НАБЛЮДЕНИЯ", "CAM 04 / SERVICE CORRIDOR · архив доступен в журнале");
        rounded(85, 177, 660, 410, 8, sf::Color(5, 7, 8), dim);
        imageAsset(water.engineers, 95, 187, 640, 390);
        for (int i = 0; i < 145; ++i) {
            float x = 100 + float((i * 137 + int(water.clock * 9) * 47) % 630),
                  y = 190 + float((i * 53) % 360);
            box(x, y, float(2 + i % 4), 1, sf::Color(200, 200, 200, 50));
        }
        for (int y = 190; y < 573; y += 4)
            box(95, float(y), 640, 1, sf::Color(0, 0, 0, 70));
        text("CAM 04 / SERVICE CORRIDOR", 110, 200, 15, paper);
        text("19.10.2084  03:17:42", 110, 535, 13, paper);
        if (std::fmod(water.clock, 1.f) < .6f)
            text("REC", 666, 200, 15, paper);
        text("АРХИВНАЯ ЗАПИСЬ", 780, 202, 19, teal);
        text("ОРЛОВ / ЛЕБЕДЕВА", 780, 238, 13, dim);
        wrapped(
            water.archivePlaying
                ? water.archiveLine()
                : "Разговор инженеров завершён. Фильтры нужно осмотреть, затем проверить привод главного клапана в ремонтном отсеке.",
            780, 287, 395, 21, paper);
        text("ПРОБЕЛ / E / → — СЛЕДУЮЩАЯ РЕПЛИКА", 780, 505, 12, teal);
        if (button(785, 545, 385, 42, "Пересмотреть запись"))
            waterStartArchive();
    // По этапу ремонта определяем доступность вентиля и сетки. Нажатия относятся к деталям на рисунке.
    } else if (panel == "waterFilter") {
        frame("ФИЛЬТРАЦИОННЫЙ БЛОК",

"Механический вентиль справа / корпус фильтра слева / манометр над вентилем");
        imageAsset(w.filterStage >= 3 ? water.filterClosed : w.filterStage == 1 ? water.filterEmpty : water.filterClose, 85, 190, 675, 450);
        const float gaugeX = 576.3f, gaugeY = 287.1f;
        circle(gaugeX, gaugeY, 39, sf::Color(211, 202, 177));
        for (int tick = 0; tick < 9; ++tick) {
            float a = 2.3f + tick * 4.8f / 8;
            line({gaugeX + std::cos(a) * 32, gaugeY + std::sin(a) * 32},
                 {gaugeX + std::cos(a) * 36, gaugeY + std::sin(a) * 36}, sf::Color(75, 69, 56), 1);
        }
        float needle = w.isolated ? 2.3f : -.7f;
        line({gaugeX, gaugeY}, {gaugeX + std::cos(needle) * 29, gaugeY + std::sin(needle) * 29},
             sf::Color(47, 44, 36), 2);
        circle(gaugeX, gaugeY, 3, sf::Color(61, 57, 45));
        if (w.filterStage == 0) {
            rounded(284, 318, 135, 190, 30, sf::Color(77, 55, 22, 44));
        }
        if (w.isolated) {
            rounded(500, 206, 220, 36, 4, sf::Color(0, 0, 0, 155));
            text("ВЕНТИЛЬ ПЕРЕКРЫТ", 511, 215, 13, teal);
        }
        if (sf::FloatRect(553, 360, 182, 194).contains(mouse)) {
            tooltip = "Механический вентиль перекрывает местный поток перед открытием корпуса.";
            if (clicked && w.filterStage == 0 && !w.isolated) {
                w.isolate();
                changed("Вентиль перекрыт. Манометр показывает ноль, крышка разблокирована.");
            }
        }
        text(w.isolated ? "ДАВЛЕНИЕ: 0 / ДОСТУП ОТКРЫТ" : "ДАВЛЕНИЕ В КОРПУСЕ", 790, 195, 13,
             w.isolated ? teal : gold);
        const char *desc[] = {"Сетка засорена. Перед открытием корпуса перекройте местный поток.",
                              "Грязная сетка снята. Нужна чистая из хозяйственного шкафа.",
                              "Чистая сетка на месте. Закрепите крышку корпуса.",
                              "Корпус закрыт. Верните вентиль в рабочее положение.",
                              "Поток восстановлен. Фильтр работает нормально."};
        wrapped(desc[w.filterStage], 790, 235, 395, 19, paper);
        sf::FloatRect coverBounds(282, 318, 150, 190);
        if (coverBounds.contains(mouse)) {
            box(coverBounds.left, coverBounds.top, coverBounds.width, coverBounds.height,
                sf::Color::Transparent, 1.5f, gold);
            tooltip = w.filterStage == 0   ? "Снять крышку и загрязнённую сетку."
                      : w.filterStage == 1 ? "Поставить чистую сетку."
                      : w.filterStage == 2 ? "Закрепить крышку фильтра."
                                           : "Фильтр закрыт.";
            if (clicked) {
                if (w.filterStage == 0) {
                    if (w.removeMesh())
                        changed("Засорённая сетка снята.");
                    else
                        notify("Сначала поверните вентиль справа и сбросьте давление.");
                } else if (w.filterStage == 1) {
                    if (w.insertMesh())
                        changed("Чистая сетка установлена.");
                    else
                        notify("Чистая сетка лежит в хозяйственном шкафу.");
                } else if (w.filterStage == 2) {
                    w.sealFilter();
                    changed("Крышка фильтра закреплена.");
                }
            }
        }
        if (w.isolated && w.filterStage == 3 && sf::FloatRect(553, 360, 182, 194).contains(mouse) &&
            clicked) {
            w.restoreFlow();
            changed("Вентиль возвращён в рабочее положение. Вода снова идёт через фильтр.");
            think("Здесь всё чисто. Проверю показания диагностики.");
        }
        if (w.filterReady())
            text("ФИЛЬТР ГОТОВ К ДИАГНОСТИКЕ", 790, 485, 15, teal);
    // Каждая полка проверяет наличие предмета перед отрисовкой и обработкой щелчка.
    } else if (panel == "waterCupboard") {
        frame("ХОЗЯЙСТВЕННЫЙ ШКАФ", "Предметы забираются один раз. Шкаф можно открывать повторно.");
        bool meshAvailable = !w.mesh && w.filterStage < 2, repairAvailable = !w.repairTaken;
        const float ix = 82, iy = 192, iw = 680, ih = 453;
        imageAsset(meshAvailable && repairAvailable ? water.supplyOpen : water.supplyEmpty, ix, iy,
                   iw, ih);
        auto detail = [&](sf::FloatRect uv) {
            auto z = water.supplyOpen.getSize();
            sf::IntRect pixels(int(uv.left * z.x), int(uv.top * z.y), int(uv.width * z.x),
                               int(uv.height * z.y));
            sf::Sprite sprite(water.supplyOpen, pixels);
            sprite.setPosition(ix + uv.left * iw, iy + uv.top * ih);
            sprite.setScale(iw / z.x, ih / z.y);
            canvas.draw(sprite);
        };
        if (!(meshAvailable && repairAvailable)) {
            if (meshAvailable)
                detail({.115f, .13f, .17f, .405f});
            if (repairAvailable)
                detail({.59f, .59f, .34f, .30f});
        }
        sf::FloatRect meshBounds(ix + iw * .115f, iy + ih * .13f, iw * .17f, ih * .405f),
            repairBounds(ix + iw * .59f, iy + ih * .59f, iw * .34f, ih * .30f);
        if (meshAvailable && meshBounds.contains(mouse)) {
            box(meshBounds.left, meshBounds.top, meshBounds.width, meshBounds.height,

sf::Color::Transparent, 1.5f, gold);
            tooltip = "Взять чистую цилиндрическую сетку из шкафа.";
            if (clicked) {
                w.mesh = true;
                changed(
                    "Чистая сетка взята. Вернусь к корпусу фильтра и поставлю её вместо старой.");
            }
        }
        if (repairAvailable && repairBounds.contains(mouse)) {
            box(repairBounds.left, repairBounds.top, repairBounds.width, repairBounds.height,
                sf::Color::Transparent, 1.5f, gold);
            tooltip = "Взять ремонтный модуль: +20% стабильности.";
            if (clicked) {
                w.repairTaken = true;
                changed("Ремонтный модуль взят. Он доступен в инвентаре I.");
            }
        }
        text("ЗАПАСНАЯ СЕТКА", 790, 220, 23, paper);
        wrapped("Чистая металлическая сетка для фильтра. Можно нажать прямо на предмет в шкафу.",
                790, 266, 390, 19, dim);
        if (!meshAvailable)
            text("ПОЛКА ПУСТА", 790, 389, 15, teal);
        text("РЕМОНТНЫЙ МОДУЛЬ", 790, 445, 19, paper);
        if (w.repairTaken)
            text("ПОЛКА ПУСТА", 790, 500, 15, teal);
    } else if (panel == "waterDiagnosis") {
        frame("ДИАГНОСТИКА ФИЛЬТРАЦИИ", "Локальная проверка оборудования");
        text(w.filterReady() ? "ФИЛЬТРЫ: В НОРМЕ" : "ФИЛЬТР 02: ЗАСОРЕНИЕ", 135, 215, 30,
             w.filterReady() ? teal : gold);
        text("РЕЗЕРВУАР: ЧИСТАЯ ВОДА / ЗАПОЛНЕН", 135, 293, 23, paper);
        text("ГЛАВНЫЙ КЛАПАН: НЕТ ОТВЕТА", 135, 356, 26, red);
        wrapped(
            w.diagnosed

                ? "Очистка подтверждена. Неисправность находится в приводе главного клапана. Ремонтный отсек доступен через дверь справа."
                : "Сначала осмотрите корпус фильтра и восстановите поток. После ремонта повторите диагностику.",
            135, 438, 980, 22, paper);
        if (button(135, 588, 480, 45, "Повторить диагностику")) {
            if (w.diagnose())
                changed("Фильтры в норме. Неисправно управление клапаном.");
            else
                notify("Фильтр ещё не подготовлен.");
        }
    } else if (panel == "waterHatch" || panel == "waterReach") {
        frame("СЕРВИСНЫЙ КАНАЛ / ГЛАВНЫЙ КЛАПАН",
              "За защитной решёткой находится исправный запасной картридж");
        imageAsset(water.hatch, 85, 190, 675, 450);
        if (panel == "waterReach") {
            float reach = std::sin(std::clamp(water.discoveryTime / 2.8f, 0.f, 1.f) * 3.14159f);
            sf::View clipped(sf::FloatRect(85, 190, 675, 450));
            clipped.setViewport({85.f / 1280, 190.f / 800, 675.f / 1280, 450.f / 800});
            canvas.setView(clipped);
            imageAsset(water.hand, 290 - reach * 68, 465 - reach * 110, 520, 347);
            canvas.setView(canvas.getDefaultView());
            wrapped("Пальцы упираются в защитную решётку. Картридж глубоко в сервисной кассете…",

780, 285, 370, 22, paper);
        } else if (!w.attempted) {
            wrapped("Управляющий картридж находится за защитной решёткой. Попробовать достать?",
                    780, 245, 370, 23, paper);
            if (button(780, 430, 380, 48, "Попробовать дотянуться")) {
                if (w.attempt()) {
                    panel = "waterReach";
                    water.discoveryTime = 0;
                    atmosphere.effect(7, 24.f);
                    saveWater();
                } else
                    notify("Сначала завершите диагностику фильтров.");
            }
        } else
            wrapped(
                "Слишком далеко. Проход слишком узкий, чтобы забраться внутрь. Похоже, здесь понадобится специальное оборудование.",
                780, 245, 370, 23, paper);
    } else if (panel == "waterStation") {
        frame("РЕМОНТНЫЙ ОТСЕК / R-02", "Устройство под упавшей коробкой");
        imageAsset(water.robot, 110, 202, 540, 365);
        if (!w.toolRemoved) {
            imageAsset(water.crate, 95, 198, 550, 350);
            wrapped(
                "Коробка упала на маленького робота. Из-под края мерцает огонёк и слышны сигналы.",
                700, 253, 460, 23, paper);
            sf::FloatRect crate(95, 198, 550, 350);
            if (crate.contains(mouse)) {
                box(95, 198, 550, 350, sf::Color::Transparent, 2, gold);
                tooltip = "Поднять коробку и освободить того, кто под ней.";
                if (clicked)
                    waterUse(21);
            }
        } else {
            text("R-02 ОСВОБОЖДЁН", 700, 215, 23, teal);
            wrapped("Робот выехал к сервисному входу. Камера и команды доступны на пульте справа.",
                    700, 285, 460, 23, paper);
            sf::FloatRect console(690, 405, 470, 135);
            rounded(console.left, console.top, console.width, console.height, 10,
                    sf::Color(87, 206, 185, 20), teal);
            text("ПУЛЬТ R-02", 722, 438, 19, paper);
            wrapped("Нажмите на экран пульта, чтобы открыть камеру и маршрут.", 722, 469, 400, 17,

dim);
            if (console.contains(mouse)) {
                tooltip = "Открыть пульт управления R-02.";
                if (clicked)
                    panel = "waterRobot";
            }
        }
    // Положение рычага связано с доступностью обходного пути для робота.
    } else if (panel == "waterBypass") {
        frame("РУЧНОЙ ПРИВОД / СЕРВИСНЫЙ ОБХОД D4",
              "Открывает проход для робота, не водопроводную трубу");
        imageState(water.leverStates,w.robot.bypassOn()?1:0,1,2,85,190,675,450);
        wrapped(
            w.robot.mission() == water::Mission::Fetch
                ? "Обход заблокирован системой. Основной коридор пока открыт."
            : w.robot.bypassOn()
                ? "Обходной коридор открыт. Можно возвращать R-02 по новому маршруту."
                : "В основном коридоре обнаружена протечка. Защитная заслонка G3 закрыта. Ручной привод откроет сухой обход D4.",
            550, 245, 585, 23, paper);
        sf::FloatRect lever(85, 190, 675, 450);
        if (!w.robot.bypassOn() && w.robot.mission() != water::Mission::Fetch &&
            lever.contains(mouse)) {
            box(190, 213, 250, 350, sf::Color::Transparent, 2, gold);
            tooltip = "Потянуть тяжёлый ручной рычаг.";
            if (clicked) {
                w.robot.enableBypass();
                changed("Обход D4 открыт. Вернитесь к правому пульту R-02 и задайте обратный маршрут в док A5.");
                think("Теперь обратно к пульту робота справа. Верну R-02 в док по обходу D4.");
            }
        }
    } else if (panel == "waterDock") {
        frame("ДОК ВЫДАЧИ / R-02", "Подготовка кассеты и управление манипулятором");
        const auto mission = w.robot.mission();
        int dockFrame = mission == water::Mission::Delivered ? 5 : w.robot.connectorReady() ? 1 : 0;
        if (!w.cartridge && !w.installed)
            imageState(water.dockStates,dockFrame,2,3,85,190,740,440);
        const sf::FloatRect robot(95,240,430,330), cassette(545,360,270,240);
        if (mission == water::Mission::AtDock) {
            wrapped(w.robot.connectorReady() ? "Кассета открыта. Нажмите на робота, чтобы настроить манипулятор."
                      : "Нажмите на кассету справа от робота: выровняйте её и откройте фиксатор.",
                    860,225,330,22,paper);
            bool prepare = !w.robot.connectorReady() &&
                ((cassette.contains(mouse) && clicked) || button(860,430,330,48,"Подготовить кассету"));
            if (prepare) { w.robot.prepareConnector(); changed("Кассета готова. Нажмите на R-02: настройка манипулятора."); }
            bool control = w.robot.connectorReady() &&
                ((robot.contains(mouse) && clicked) || button(860,495,330,48,"Манипулятор R-02"));
            if (control) panel = "waterArm";
            if (cassette.contains(mouse)) tooltip = "Подготовить кассету выдачи.";
            if (robot.contains(mouse)) tooltip = "Открыть настройку манипулятора R-02.";
        } else if (mission == water::Mission::Delivered && !w.cartridge && !w.installed) {
            wrapped("Картридж лежит в открытой кассете. Нажмите прямо на него, чтобы забрать.",860,225,330,22,paper);
            glow(665,497,42,sf::Color(228,185,90,40));
            if ((cassette.contains(mouse) && clicked) || button(860,430,330,48,"Забрать картридж")) {
                w.takeCartridge();
                changed("Картридж в инвентаре. Установите его в пульт главного клапана слева от двери.");
                think("Картридж у меня. Теперь к пульту главного клапана, затем в насосный зал.");
            }
            if (cassette.contains(mouse)) tooltip = "Взять исправный картридж из кассеты R-02.";
        } else if (w.cartridge || w.installed) {
            imageRegion(water.dockStates,{.79f,.13f,.20f,.19f},85,190,740,440);
            wrapped(w.installed ? "Управление клапаном восстановлено. Пройдите через правую дверь в насосный зал."
                                 : "Картридж в инвентаре. Нажмите E у пульта главного клапана и замените неисправный.",860,225,330,22,paper);
        } else {
            wrapped("Верните R-02 в док A5 по обходному маршруту и завершите программу командой install().",860,225,330,22,paper);
        }
    } else if (panel == "waterCartridge") {
        frame("ПУЛЬТ ГЛАВНОГО КЛАПАНА",
              "Исправный картридж восстанавливает управление, насосы питаются от общей сети");
        rounded(155, 210, 380, 360, 22, sf::Color(48, 62, 65), dim);
        imageAsset(water.cartridge, 185, 290, 320, 200,
                   w.installed ? sf::Color::White : sf::Color(138, 113, 100));
        wrapped(w.installed ? "Управление восстановлено. Насосный зал доступен."
                : !w.faultyRemoved

                    ? "Неисправный картридж застрял в аварийном режиме. Сначала извлеките его."
                    : "Гнездо свободно. Установите исправный картридж из кассеты R-02.",
                620, 235, 540, 23, paper);
        sf::FloatRect slot(185, 290, 320, 200);
        if (slot.contains(mouse) && !w.installed) {
            box(slot.left, slot.top, slot.width, slot.height, sf::Color::Transparent, 2, gold);
            tooltip = !w.faultyRemoved ? "Извлечь неисправный картридж."
                                       : "Установить исправный картридж.";
            if (clicked) {
                if (!w.faultyRemoved) {
                    w.faultyRemoved = true;
                    changed("Неисправный картридж извлечён.");
                } else if (w.install()) {
                    changed("Главный клапан на связи. Дверь насосного зала разблокирована.");
                    think("Есть ответ. Теперь можно запустить насосы.");
                } else
                    notify("Нужен исправный картридж из дока R-02.");
            }
        }
    // Положение вентилей определяет, по каким ветвям распределяется поток.
    } else if (panel == "waterValves") {
        frame("РАСПРЕДЕЛЕНИЕ ПОТОКА",
              "Поверните рукоятки по стрелкам: резервуар → фильтрация → насосы → город");
        const char *targets[] = {"ВПРАВО →", "ВНИЗ ↓", "ВПРАВО →"};
        line({150, 350}, {1130, 350}, sf::Color(60, 82, 85), 12);
        for (int i = 0; i < 3; ++i) {
            float x = 300 + i * 330.f;
            text("КЛАПАН 0" + std::to_string(i + 1), x - 75, 210, 17, paper);
            text(targets[i], x - 55, 258, 15, teal);
            circle(x, 370, 77, sf::Color(39, 51, 54));
            circle(x, 370, 61, w.valves[i] == (i == 1 ? 2 : 1) ? teal : red);
            circle(x, 370, 49, sf::Color(22, 33, 36));
            float a = (w.valves[i] - 1) * 1.5707963f;
            line({x, 370}, {x + std::cos(a) * 45, 370 + std::sin(a) * 45}, paper, 6);
            if (sf::FloatRect(x - 77, 293, 154, 154).contains(mouse)) {
                tooltip = "Повернуть рукоятку на четверть оборота.";
                if (clicked) {
                    if (!w.waterOn && !water.pumpRunning) {
                        w.valves[i] = (w.valves[i] + 1) % 4;
                        changed(w.routed() ? "Маршрут воды собран. Терминал насосов ожил."
                                           : "Рукоятка повёрнута.");

                    } else
                        notify("После запуска поток зафиксирован.");
                }
            }
        }
        text(w.routed() ? "МАГИСТРАЛЬ: ГОТОВА" : "ПОТОК ПЕРЕКРЫТ / ПРОВЕРЬТЕ НАПРАВЛЕНИЯ", 280, 585,
             19, w.routed() ? teal : gold);
    } else if (panel == "waterManual") {
        box(0, 0, 1280, 800, sf::Color(0, 0, 0, 160));
        imageAsset(water.noteSurface.getTexture(), 76, 45, 1120, 700);
        text("НА ПОЛЯХ — ЧЕРНОВИК ПРОГРАММЫ. ЗАПИСКУ МОЖНО ПЕРЕЧИТЫВАТЬ.", 284, 752, 11, paper);
    } else if (panel == "waterTank") {
        frame("РЕЗЕРВУАР ЧИСТОЙ ВОДЫ", "Уровень и состояние подачи");
        imageRegion(water.rooms[2],{.355f,.06f,.15f,.78f},110,190,430,450);
        wrapped(w.waterOn ? "Вода поступает в город. Следующий шаг — лифт справа, сектор Биосфера."
                           : "Резервуар заполнен. Чтобы открыть подачу, настройте три рукоятки и запустите программу насосов на терминале справа.",620,230,530,24,paper);
    } else if (panel == "waterInventory") {
        frame("ИНВЕНТАРЬ / СЕКТОР 02", "Предметы, состояние и назначение");
        float y = 210;
        auto item = [&](const std::string &a, const std::string &b) {
            if (a == "Чистая сетка") imageRegion(water.supplyOpen,{.10f,.12f,.22f,.43f},95,y-8,115,80);
            else if (a == "Ремонтный модуль") repairKitArt(95,y-8,115,80);
            else if (a == "Исправный картридж") imageRegion(water.dockStates,{.80f,.885f,.12f,.06f},95,y-8,115,80);
            else imageAsset(water.cartridge,95,y-8,115,80);
            text(a, 245, y, 23, paper);
            wrapped(b, 245, y + 35, 880, 18, dim);
            y += 100;
        };
        if (w.mesh)
            item("Чистая сетка",
                 "Запасной фильтрующий элемент. Устанавливается в открытый корпус фильтра.");
        if (w.faultyRemoved)
            item("Неисправный картридж",

                 "Извлечён из главного клапана. Повторно установить нельзя.");
        if (w.cartridge)
            item("Исправный картридж", "Доставлен R-02. Устанавливается в пульт главного клапана.");
        if (w.repairTaken && !w.repairUsed) {
            item("Ремонтный модуль", "Восстанавливает 20% стабильности, максимум 100%.");
            if (button(730, 650, 420, 44, "Использовать ремонтный модуль")) {
                w.stability = std::min(100, w.stability + 20);
                w.repairUsed = true;
                changed("Ремонтный модуль использован: +20% стабильности.");
            }
        }
        if (y == 210)
            wrapped(
                "В инвентаре пока нет предметов. Найденные детали появятся здесь с описанием назначения.",
                160, 250, 950, 23, dim);
        if (w.discovered)
            text(w.following ? "R-02 / СОПРОВОЖДЕНИЕ" : "R-02 / СЕРВИСНЫЙ РОБОТ", 175, 635, 15,
                 teal);
    } else if (panel == "waterJournal") {
        frame("ЖУРНАЛ / ЧИСТЫЙ ПОТОК",

              "Найденные сведения и архив. Здесь можно получить подсказку по желанию.");
        std::string goal = !w.filterReady()       ? "Восстановить фильтрацию воды."
                           : !w.diagnosed         ? "Проверить показания диагностики."
                           : !w.attempted         ? "Осмотреть привод главного клапана."

                           : !w.discovered        ? "Прислушаться к звукам ремонтного отсека."
                           : !w.robot.activated() ? "Убрать упавшую коробку и освободить R-02."
                           : w.robot.mission() == water::Mission::Fetch
                               ? "Доставить запасной картридж из сервисного канала."
                           : w.robot.mission() == water::Mission::Return
                               ? "Вернуть R-02 в док по обходу."
                           : !w.installed ? "Восстановить управляющий пульт главного клапана."
                           : !w.routed()  ? "Направить воду по городской магистрали."

                           : !w.waterOn   ? "Безопасно запустить насосную станцию."
                                          : "Подняться на лифте вместе с R-02.";
        text("ТЕКУЩАЯ ЗАДАЧА", 120, 193, 14, teal);
        wrapped(goal, 120, 228, 1030, 25, paper);
        if (w.note && button(120, 330, 470, 45, "Перечитать записку инженера")) {
            water.pendingArchive = false;
            panel = "waterNote";
        }
        if (w.archive && button(650, 330, 500, 45, "Пересмотреть запись CAM 04")) {
            waterStartArchive();
        }
        if (button(120, 405, 470, 45, "Записка инженера у насосов"))
            panel = "waterManual";
        if (button(650, 405, 500, 45, "Схема проходов и помощь с R-02"))
            panel = "waterHelp";
        wrapped(

            "Город получил электричество. Запас чистой воды есть, но автоматика клапана вышла из строя. Каждый выполненный ремонт остаётся в сохранении.",
            120, 520, 1010, 21, dim);
    } else if (panel == "waterHelp") {
        frame("ПАМЯТКА ОПЕРАТОРА R-02",
              "Необязательная помощь. Все блоки добавляются перетаскиванием.");
        const char *help[] = {
            "Дорога туда: A5 → G5 → G1. На G1 — взять картридж.",
            "После захвата робот смотрит на север. Закрывается G3; вручную откройте обход D4.",
            "Обратно: G1 → A1 → A3 → D3 → D5 → A5. В доке выполните install().",
            "У циклов есть + и −. Для команды после цикла выбирайте линию НИЖЕ закрывающей скобки }.",
            "В доке подготовьте кассету. Манипулятор: выровнять → опустить → отпустить → проверить контакт."};
        float y = 205;
        for (auto s : help) {
            wrapped(s, 120, y, 1030, 22, paper);
            y += 82;
        }
    } else if (panel == "waterControls") {
        frame("УПРАВЛЕНИЕ", "То же управление, что и в первой главе");
        wrapped(
            "WASD — движение. Мышь — осмотр. E или левая кнопка при захваченном курсоре — взаимодействие с предметом под прицелом. TAB — освободить курсор. ESC — закрыть окно. I — инвентарь. J — журнал и архив. F5 — сохранить. F9 — продолжить вторую главу. F11 или Alt+Enter — полный экран. M — звук радио.",

            130, 215, 1010, 24, paper);
        wrapped(
            "В редакторе перетащите блок на подсвеченную линию. Отступ и скобки показывают вложенность. Колесо мыши прокручивает программу. «Проверить» безопасно проигрывает команды. Ошибка при «Запустить» уменьшает стабильность на 20%.",
            130, 443, 1010, 23, teal);
        if (button(130, 613, 500, 44, "Повторить радиообъявление")) {
            water.radioTime = 0;
            waterClose();
        }
    }
    if (panel != "waterReach" && button(1133, 76, 88, 34, "Закрыть"))
        waterClose();
    if (subtitlesEnabled && water.restoredAnnouncements.active) {
        rounded(44,729,1192,53,5,sf::Color(0,0,0,170));
        wrapped(water.restoredAnnouncements.subtitle(),60,739,1158,17,paper);
    } else if (water.chatting && panel != "waterNote") {
        rounded(44, 729, 1192, 53, 5, sf::Color(0, 0, 0, 155));
        wrapped(water.companionChat.subtitle(), 60, 739, 1158, 15, paper);
    } else if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0 && panel != "waterNote") {
        rounded(44, 729, 1192, 53, 5, sf::Color(0, 0, 0, 145));
        wrapped(notification, 60, 739, 1158, 15, paper);
    }
}
void Game::renderWaterNote() {
    if (!water.noteSurface.create(1120, 700))
        throw std::runtime_error("Could not create handwritten note surface");
    water.noteSurface.setSmooth(true);
    water.noteSurface.clear(sf::Color(205, 193, 161));
    sf::Sprite book(notebookTexture);
    auto z = notebookTexture.getSize();
    book.setScale(1120.f / z.x, 700.f / z.y);
    water.noteSurface.draw(book);
    const sf::Font &script = handFont.getInfo().family.empty() ? font : handFont;
    sf::Color pencil(62, 44, 29), redInk(136, 50, 37);
    // Размещаем строки в координатах страницы, чтобы надписи совпадали с изображением бумаги.
    auto write = [&](const std::string &str, float x, float y, unsigned size, float angle,
                     sf::Color color) {
        sf::Text t(safeText(str), script, size);
        t.setPosition(x, y);
        t.setRotation(angle);
        t.setFillColor(color);
        water.noteSurface.draw(t);
    };
    auto stroke = [&](sf::Vector2f a, sf::Vector2f b, sf::Color color, float thick) {
        auto delta = b - a;
        sf::RectangleShape r({std::sqrt(delta.x * delta.x + delta.y * delta.y), thick});
        r.setPosition(a);
        r.setRotation(std::atan2(delta.y, delta.x) * 57.29578f);
        r.setFillColor(color);
        water.noteSurface.draw(r);
    };
    write("Пуск насосной", 145, 136, 30, -3, pencil);
    write("Если всё опять встанет…", 143, 184, 20, -3, pencil);
    write("1. Проверить картридж клапана.", 140, 237, 18, -3, pencil);
    write("2. Рукоятки: вправо, вниз, вправо.", 137, 278, 18, -3, pencil);
    write("3. Если контур готов —", 134, 321, 21, -3, pencil);
    write("   по очереди запустить 3 насоса.", 132, 364, 18, -3, pencil);
    write("4. Затем открыть клапан:", 129, 407, 20, -3, pencil);
    write("   ровно 3 коротких шага!", 127, 451, 21, -3, redInk);
    write("5. Только потом — воду в город.", 124, 500, 18, -3, pencil);
    stroke({129, 481}, {448, 466}, redInk, 2);
    write("Орлов. Порядок не путать.", 174, 566, 17, -3, pencil);
    write("Черновик для терминала", 605, 138, 24, 1, pencil);
    const char *code[] = {"if (ready()) {",
                          "  for (int i=0; i<3; ++i) {",
                          "    startPump(i);",
                          "  }",
                          "  for (int i=0; i<3; ++i) {",
                          "    openValveStep();",
                          "  }",
                          "  supplyCityWater();",
                          "}"};
    float y = 193;
    for (auto line : code) {
        write(line, 608, y, 17, 1, pencil);
        y += 34;
    }
    write("Проверить, а потом запускать.", 603, 535, 18, 1, redInk);
    stroke({607, 565}, {961, 572}, redInk, 2);
    write("Иначе город опять без воды…", 601, 584, 17, 1, pencil);
    water.noteSurface.display();
}

} 
