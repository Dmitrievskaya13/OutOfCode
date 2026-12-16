// Основа первой главы без рисования. World описывает оборудование, State — прогресс, Interpreter выполняет блоки программы, SaveStore читает и пишет сохранения.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "ProgramCommand.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <functional>
#include <string>
#include <vector>
namespace ooc {
enum class Op {
    Loop,
    IfModule,

    IfDiagnosed,
    IfHot,
    IfCool,
    Seal,
    Vent,
    Open,
    Diagnose,
    Activate,

    LightsOff,
    CoolingOn,
    Lubricate,
    Spin,

    Connect
};
// Дочерние команды принадлежат своему блоку. Так редактор отличает тело цикла от следующей за ним команды.
struct Block {
    Op op;
    int count = 1;
    std::vector<Block> children;
};
// Снимок оборудования можно скопировать для проверки программы без изменений в действующей комнате.
struct World {
    bool module = false, sealed = false, opened = false, repaired = false, lights = true,
         cooling = false, connected = false;
    int pressure = 3;
    std::array<bool, 4> diagnosed{}, active{};

std::array<bool, 3> oil{}, spin{};
};
// Для подсветки вложенного цикла нужно знать его положение в дереве и текущую итерацию.
struct LoopFrame {
    std::vector<int> path;
    int iteration = 0, total = 0;
};
struct Step {
    std::string text;

World world;
    bool error = false;
    std::vector<int> path;
    std::vector<LoopFrame> loops;
};
// Объединяем итог проверки и её историю, чтобы терминал мог показать причину остановки по шагам.
struct Result {
    bool ok = false;
    World world;
    std::vector<Step> steps;
    std::string message;
};
class Interpreter {
    Result r;
    int budget = 0;
    std::vector<int> currentPath;
    std::vector<LoopFrame> currentLoops;
    // Сохраняем состояние в момент выполнения команды, чтобы при просмотре шагов видеть и промежуточный результат.
    bool emit(const std::string &text, bool error = false) {
        r.steps.push_back({text, r.world, error, currentPath, currentLoops});
        if (error)
            r.message = text;
        return !error;
    }
    // Обходим вложенные команды, сохраняя путь к блоку для подсветки текущей строки в редакторе.
    bool execute(const std::vector<Block> &blocks, int index, int depth,
                 std::vector<int> parent = {}, std::vector<LoopFrame> frames = {}) {
        if (depth > 8)
            return emit("Превышена глубина вложения", true);
        for (std::size_t bi = 0; bi < blocks.size(); ++bi) {
            const auto &b = blocks[bi];
            currentPath = parent;
            currentPath.push_back(static_cast<int>(bi));
            currentLoops = frames;
            const auto blockPath = currentPath;
            if (++budget > 256)
                return emit("Лимит 256 инструкций: программа остановлена", true);

auto &w = r.world;
            // Повторяем вложенные команды блока. Ограничение повторов защищает симуляцию от слишком длинного запуска.
            if (b.op == Op::Loop) {
                if (b.count < 1 || b.count > 8)
                    return emit("Цикл: допустимо 1–8 повторений", true);
                std::unique_ptr<ProgramCommand> command = std::make_unique<LoopCommand>(b.count, [&](int i) {
                    auto nested = frames;
                    nested.push_back({blockPath, i + 1, b.count});
                    currentPath = blockPath;
                    currentLoops = nested;
                    emit("Повторение " + std::to_string(i + 1) + " из " + std::to_string(b.count));
                    return execute(b.children, i, depth + 1, blockPath, nested);
                });
                if (!command->execute()) return false;
                continue;
            }
            bool condition = true, isIf = true;
            switch (b.op) {
            case Op::IfModule:
                condition = w.module;
                break;
            case Op::IfDiagnosed:
                condition = index < 4 && w.diagnosed[index];
                break;
            case Op::IfHot:
                condition = w.lights;
                break;
            case Op::IfCool:
                condition = w.cooling;
                break;
            default:
                isIf = false;
            }
            if (isIf) {
                emit(condition ? "if: условие истинно" : "if: условие ложно; ветка пропущена");
                std::unique_ptr<ProgramCommand> command = std::make_unique<ConditionCommand>(condition, [&](int) {
                    return execute(b.children, index, depth + 1, blockPath, frames);
                });
                if (!command->execute()) return false;
                continue;
            }
            std::unique_ptr<ProgramCommand> command = std::make_unique<EquipmentCommand>([&](int) {
            switch (b.op) {
            case Op::Seal:
                w.sealed = true;
                emit("Внешний шлюз заблокирован");
                break;
            case Op::Vent:
                if (!w.module || !w.sealed)
                    return emit("Продувка требует модуль и блокировку шлюза", true);
                if (w.pressure <= 0)
                    return emit("Лишний импульс: клапан уже разгружен", true);

                --w.pressure;
                emit("Продувка: давление = " + std::to_string(w.pressure));
                break;
            case Op::Open:
                if (!w.module || !w.sealed || w.pressure != 0)
                    return emit("Дверь: давление должно быть 0, шлюз закрыт", true);
                w.opened = true;
                emit("Дверь разблокирована");
                break;
            case Op::Diagnose:
                if (index >= 4)
                    return emit("Нет распределителя с таким индексом", true);
                if (index == 2 && !w.repaired)
                    return emit("Распределитель 2: разрыв контактов; нужен ручной ремонт", true);
                w.diagnosed[index] = true;
                emit("Диагностика узла " + std::to_string(index) + ": исправен");
                break;
            case Op::Activate:
                if (index >= 4 || !w.diagnosed[index])
                    return emit("Сначала диагностируйте этот распределитель", true);
                w.active[index] = true;
                emit("Узел " + std::to_string(index) + " активирован");
                break;
            case Op::LightsOff:
                w.lights = false;
                emit("Освещение переведено на аварийную линию");
                break;
            case Op::CoolingOn:
                if (w.lights)
                    return emit("Не хватает мощности: отключите основное освещение", true);
                if (!std::all_of(w.active.begin(), w.active.end(), [](bool v) { return v; }))
                    return emit("Сначала активируйте все четыре узла", true);
                w.cooling = true;
                emit("Контур охлаждения активен");
                break;
            case Op::Lubricate:
                if (index >= 3)
                    return emit("Турбин всего три", true);
                if (!w.cooling)
                    return emit("Нет охлаждения", true);
                w.oil[index] = true;
                emit("Масло: турбина " + std::to_string(index + 1));
                break;
            case Op::Spin:
                if (index >= 3 || !w.oil[index] || !w.cooling)
                    return emit("Турбина требует смазку и охлаждение", true);
                w.spin[index] = true;
                emit("Турбина " + std::to_string(index + 1) + " (i=" + std::to_string(index) +

") синхронизирована");
                break;
            case Op::Connect:
                if (!std::all_of(w.spin.begin(), w.spin.end(), [](bool v) { return v; }))
                    return emit("Не все три турбины синхронизированы", true);
                w.connected = true;
                emit("Городская сеть подключена");
                break;
            default:
                break;
            }
            return true;
            });
            if (!command->execute()) return false;
        }
        return true;
    }
  public:
    // Запускаем интерпретатор с исходным состоянием оборудования. Результат содержит шаги и итог проверки.
    Result run(const std::vector<Block> &blocks, World world, int room) {
        r = {};
        r.world = world;
        budget = 0;
        currentPath.clear();
        currentLoops.clear();
        if (!execute(blocks, 0, 0))
            return r;
        r.ok = room == 0 ? r.world.opened : room == 1 ? r.world.cooling : r.world.connected;
        r.message = r.ok ? "Программа выполнена. Цель достигнута."
                         : "Программа завершена, но цель не достигнута.";
        if (!r.ok) {
            currentPath.clear();
            currentLoops.clear();
            emit(r.message, true);
        }
        return r;
    }
};
// Состояние главы объединяет оборудование, инвентарь и прогресс. Эти данные переживают закрытие окон.
struct State {
    int room = 0, stability = 100;
    // До выхода из шлюза игрок может оставить планшет на полке и вернуться за ним.
    bool tabletTaken = false;
    bool notebook = false, cabinet = false, carrying = false, hidden = false, won = false,
         faultyModule = false, tvHeard = false, cabinetRepairTaken = false, hasRepairKit = false;

std::array<bool, 4> panelScrews{{true, true, true, true}};
    bool panelCoverRemoved = false;
    World world;
    void penalty() {
        stability = std::max(0, stability - 20);
    }
    // Восстановление ограничено максимальной стабильностью, даже если запас до ремонта был почти полным.
    void repair() {
        if (!hidden) {
            hidden = true;
            stability = std::min(100, stability + 20);
        }
    }
    // Сравниваем собранные цифры с кодом шкафа. Успешное открытие сохраняется при повторном осмотре.
    bool unlock(const std::array<int, 4> &digits) {
        if (!notebook || digits != std::array<int, 4>{4, 4, 6, 7})
            return false;
        cabinet = true;
        return true;
    }
    // Проверяем и инвентарь, и щиток, чтобы установленный модуль не появился на полке снова.
    bool takeModule() {
        if (!cabinet || carrying || world.module)
            return false;
        carrying = true;
        return true;
    }
    // Отметка о пустой полке сохраняется и после расходования ремонтного модуля.
    bool takeRepairKit() {
        if (!cabinet || cabinetRepairTaken)
            return false;
        cabinetRepairTaken = true;
        hasRepairKit = true;
        return true;
    }
    bool useRepairKit() {
        if (!hasRepairKit || stability <= 0 || stability >= 100)
            return false;
        stability = std::min(100, stability + 20);
        hasRepairKit = false;
        return true;
    }
    bool allPanelScrewsRemoved() const {
        return std::none_of(panelScrews.begin(), panelScrews.end(),

[](bool installed) { return installed; });
    }
    bool allPanelScrewsInstalled() const {
        return std::all_of(panelScrews.begin(), panelScrews.end(),
                           [](bool installed) { return installed; });
    }
    // Для запуска нужен установленный модуль, возвращённая крышка и все затянутые винты.
    bool panelClosed() const {
        return world.module && !panelCoverRemoved && allPanelScrewsInstalled();
    }
    // До снятия крышки модуль недоступен. После извлечения он учитывается отдельно от запасного.
    bool removeFaulty() {
        if (!panelCoverRemoved || faultyModule || world.module)
            return false;
        faultyModule = true;
        return true;
    }
    // Проверяем готовность гнезда и наличие детали перед переносом из инвентаря в оборудование.
    bool install() {
        if (!panelCoverRemoved || !carrying || !faultyModule || world.module)
            return false;
        carrying = false;
        world.module = true;
        return true;
    }
    // Отделяем проверку программы от применения результата, которое меняет состояние оборудования.
    bool apply(const Result &r) {
        if (!r.ok) {
            penalty();
            return false;
        }
        world = r.world;
        if (room == 2)
            won = true;
        return true;
    }
};
class SaveStore {
  public:
    // Записываем прогресс в файл. Об успешном сохранении сообщаем только по результату записи.
    static bool save(const State &s, const std::filesystem::path &file) {
        auto temp = file;
        temp += ".tmp";
        std::ofstream f(temp);
        if (!f)
            return false;

f << "OOC_5\n"
          << s.room << ' ' << s.stability << ' ' << s.notebook << ' ' << s.cabinet << ' '
          << s.carrying << ' ' << s.hidden << ' ' << s.won << ' ' << s.faultyModule << ' '
          << s.tvHeard << ' ' << s.cabinetRepairTaken << ' ' << s.hasRepairKit << '\n';
        for (bool screw : s.panelScrews)
            f << screw << ' ';
        f << s.panelCoverRemoved << ' ' << s.tabletTaken << '\n';
        const auto &w = s.world;
        f << w.module << ' ' << w.sealed << ' ' << w.opened << ' ' << w.repaired << ' ' << w.lights
          << ' ' << w.cooling << ' ' << w.connected << ' ' << w.pressure << '\n';
        for (auto a : {w.diagnosed, w.active})
            for (bool b : a)

f << b << ' ';
        for (auto a : {w.oil, w.spin})
            for (bool b : a)
                f << b << ' ';
        f.close();
        if (!f)
            return false;
        std::error_code ec;
        std::filesystem::rename(temp, file, ec);
        if (ec) {
            std::filesystem::remove(file, ec);
            ec.clear();
            std::filesystem::rename(temp, file, ec);
        }
        return !ec;
    }
    // Разбираем сохранение во временный объект. Текущий прогресс заменяем только после проверки всех полей.
    static bool load(State &s, const std::filesystem::path &file) {
        State t;
        std::ifstream f(file);
        std::string magic;
        f >> magic;
        // Пятая версия отличается одним полем после состояния крышки.
        const bool hasTabletField = magic == "OOC_5";
        if (hasTabletField) magic = "OOC_4";
        f >> t.room >> t.stability >> t.notebook >> t.cabinet >> t.carrying >> t.hidden >> t.won;
        if (magic == "OOC_2" || magic == "OOC_3" || magic == "OOC_4")
            f >> t.faultyModule >> t.tvHeard;
        if (magic == "OOC_3" || magic == "OOC_4")
            f >> t.cabinetRepairTaken >> t.hasRepairKit;
        if (magic == "OOC_4") {
            for (bool &screw : t.panelScrews)

                f >> screw;
            f >> t.panelCoverRemoved;
            if (hasTabletField) f >> t.tabletTaken;
        }
        auto &w = t.world;
        f >> w.module >> w.sealed >> w.opened >> w.repaired >> w.lights >> w.cooling >>
            w.connected >> w.pressure;
        for (auto &b : w.diagnosed)
            f >> b;
        for (auto &b : w.active)
            f >> b;
        for (auto &b : w.oil)
            f >> b;
        for (auto &b : w.spin)
            f >> b;
        if (magic != "OOC_4" && t.faultyModule && !w.module) {
            t.panelScrews = {false, false, false, false};
            t.panelCoverRemoved = true;
        }
        if (magic == "OOC_1" && w.module)
            t.faultyModule = true;
        if (!f || (magic != "OOC_1" && magic != "OOC_2" && magic != "OOC_3" && magic != "OOC_4") ||
            t.room < 0 || t.room > 2 || t.stability < 0 || t.stability > 100 || t.stability % 20 ||
            w.pressure < 0 || w.pressure > 3)
            return false;
        if ((w.opened && !w.module) || (w.cooling && !w.repaired) || (t.room > 0 && !w.opened) ||
            (t.room > 1 && !w.cooling) || (t.won && !w.connected) || (t.carrying && w.module) ||

(w.module && !t.faultyModule) || (t.hasRepairKit && !t.cabinetRepairTaken))
            return false;
        if (t.room > 0) t.tabletTaken = true;
        s = t;
        return true;
    }
};
// Эталонная программа задаёт порядок действий для проверки механики уровня.
inline std::vector<Block> solution(int room) {
    if (room == 0)
        return {{Op::Seal}, {Op::IfModule, 1, {{Op::Loop, 3, {{Op::Vent}}}, {Op::Open}}}};
    if (room == 1)
        return {{Op::Loop, 4, {{Op::Diagnose}, {Op::IfDiagnosed, 1, {{Op::Activate}}}}},
                {Op::IfHot, 1, {{Op::LightsOff}, {Op::CoolingOn}}}};
    return {{Op::IfCool, 1, {{Op::Loop, 3, {{Op::Lubricate}, {Op::Spin}}}, {Op::Connect}}}};
}

} 
