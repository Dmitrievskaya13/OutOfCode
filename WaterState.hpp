// Правила второй главы: фильтрация, клапан, картридж, насосы, стабильность и сохранение прогресса.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "Core.hpp"
#include "RobotLevel.hpp"
#include <sstream>
namespace ooc::water {
// Каждый шаг фиксирует показания насосов для последующего воспроизведения на пульте.
struct PumpStep {
    std::string message;
    std::array<bool, 3> pumps{};
    int valve = 0;
    bool supply = false;
    std::vector<int> path;
};
struct PumpResult {
    bool ok = false;
    std::string message;
    std::vector<PumpStep> steps;
};
// Здесь храним последствия действий игрока. Таймеры анимации и текстуры находятся отдельно в WaterRuntime.
struct WaterState {
    int room = 0, stability = 100, filterStage = 0;
    bool note = false, archive = false, isolated = false, mesh = false, diagnosed = false,
         attempted = false, discovered = false, toolRemoved = false;
    bool faultyRemoved = false, cartridge = false, installed = false, connector = false,
         waterOn = false, following = false, lift = false, repairTaken = false, repairUsed = false;
    std::array<int, 3> valves{{0, 0, 0}};
    RobotLevel robot;
    std::vector<ooc::Block> pumpProgram;
    bool filterReady() const {
        return filterStage == 4;
    }
    bool routed() const {
        return valves == std::array<int, 3>{1, 2, 1};
    }
    // За ошибку применения уменьшаем стабильность. Нижняя граница нужна для однозначной проверки проигрыша.
    void error() {
        stability = std::max(0, stability - 20);
    }
    // Перекрываем поток до разборки фильтра, чтобы снять сетку можно было только после изоляции.
    bool isolate() {
        if (filterReady())
            return false;
        isolated = true;
        return true;
    }
    bool removeMesh() {
        if (!isolated || filterStage != 0)
            return false;
        filterStage = 1;
        return true;
    }
    bool insertMesh() {
        if (!isolated || !mesh || filterStage != 1)
            return false;
        mesh = false;
        filterStage = 2;
        return true;
    }
    bool sealFilter() {
        if (filterStage != 2)
            return false;
        filterStage = 3;
        return true;
    }
    // Подачу воды разрешаем после обратной сборки фильтра.
    bool restoreFlow() {
        if (filterStage != 3)
            return false;
        isolated = false;
        filterStage = 4;
        return true;
    }
    bool diagnose() {
        if (!filterReady())
            return false;
        diagnosed = true;
        return true;
    }
    bool attempt() {
        if (!diagnosed)
            return false;
        attempted = true;
        return true;
    }
    // Обнаружение робота связано с попыткой получить картридж вручную и открывает следующий этап задания.
    bool discover() {
        if (!attempted)
            return false;
        discovered = true;
        return true;
    }
    bool activate() {
        if (!discovered || !toolRemoved)
            return false;
        robot.activate();
        return true;
    }
    // Передача картриджа меняет состояние робота и инвентарь героя в рамках одного действия.
    bool takeCartridge() {
        if (robot.mission() != Mission::Delivered || installed || cartridge)
            return false;
        cartridge = true;
        return true;
    }
    // Для установки нужен полученный от робота картридж. После установки он покидает инвентарь.
    bool install() {
        if (!cartridge || !faultyRemoved)
            return false;
        cartridge = false;
        installed = true;
        return true;
    }
    // Проверяем последовательность пуска на модели насосов и собираем кадры для пошагового просмотра.
    PumpResult checkPumps(const std::vector<ooc::Block> &program) const {

PumpResult r;
        std::array<bool, 3> pumps{};
        int valve = 0, budget = 0;
        bool supply = false, failed = false;
        // Фиксируем промежуточный результат до следующей команды, чтобы его можно было показать отдельно.
        auto emit = [&](std::string msg, const std::vector<int> &path) {
            r.steps.push_back({msg, pumps, valve, supply, path});
        };
        auto fail = [&](std::string msg, const std::vector<int> &path) {
            failed = true;
            r.message = msg;
            emit(msg, path);
        };
        std::function<void(const std::vector<ooc::Block> &, int, int, std::vector<int>)> run;
        run = [&](const auto &list, int index, int depth, auto parent) {
            if (depth > 7) {
                fail("Слишком глубокая вложенность.", parent);
                return;
            }
            for (int j = 0; j < int(list.size()) && !failed; ++j) {
                auto path = parent;
                path.push_back(j);
                const auto &b = list[j];
                if (++budget > 256) {
                    fail("Превышен лимит инструкций.", path);
                    return;
                }
                switch (b.op) {
                case ooc::Op::Loop:
                    if (b.count < 1 || b.count > 6 || b.children.empty()) {
                        fail("У цикла должны быть тело и 1–6 повторений.", path);
                        break;
                    }
                    for (int i = 0; i < b.count && !failed; ++i)
                        run(b.children, i, depth + 1, path);
                    break;
                case ooc::Op::IfModule:
                    if (installed && filterReady() && routed()) {
                        emit("Контур готов: фильтр, картридж и клапаны проверены.", path);
                        run(b.children, index, depth + 1, path);
                    } else
                        emit("ready() = false. Проверьте фильтр, картридж и направление воды.",
                             path);
                    break;
                case ooc::Op::Spin:
                    if (!installed || !filterReady() || !routed()) {
                        fail("Пуск запрещён: проверьте фильтр, установите картридж и настройте направление воды.", path);
                        break;
                    }
                    if (index < 0 || index >= 3 || pumps[index]) {
                        fail("Насосы запускаются по одному в цикле из трёх повторений.", path);
                        break;
                    }
                    pumps[index] = true;
                    emit("Насос " + std::to_string(index + 1) + " набирает обороты.", path);
                    break;
                case ooc::Op::Vent:
                    if (pumps != std::array<bool, 3>{true, true, true}) {
                        fail("Клапан открывается слишком рано. Сначала запустите три насоса: spin(i) в цикле из трёх повторений.", path);
                        break;
                    }
                    if (valve >= 3) {
                        fail("Клапан уже открыт. Лишний шаг вызовет перегрузку.", path);
                        break;
                    }

                    ++valve;
                    emit("Плавное открытие главного клапана: " + std::to_string(valve) + " / 3.",
                         path);
                    break;
                case ooc::Op::Connect:
                    if (valve != 3 || pumps != std::array<bool, 3>{true, true, true}) {
                        fail("Подача ещё не готова: нужны три насоса и три шага клапана.", path);
                        break;
                    }
                    supply = true;
                    emit("Чистая вода поступает в город.", path);
                    break;
                default:
                    fail("Неизвестная команда насосной станции.", path);
                    break;
                }
            }
        };
        run(program, -1, 0, {});
        r.ok = !failed && supply;
        if (!failed)
            r.message =
                supply
                    ? "Проверка пройдена. Можно восстановить подачу."
                    : "Программа закончилась без подачи воды. Проверьте условие ready(), три повтора запуска насосов и клапана, затем команду подключения города.";
        return r;
    }
    // Порядок полей составляет формат сохранения. При добавлении значения нужно согласовать его место с чтением.
    void write(std::ostream &s) const {
        s << "OOC_WATER_2\n" << room << ' ' << stability << ' ' << filterStage << '\n';
        for (bool b : {note, archive, isolated, mesh, diagnosed, attempted, discovered, toolRemoved,
                       faultyRemoved, cartridge, installed, connector, waterOn, following, lift,
                       repairTaken, repairUsed})
            s << b << ' ';
        s << '\n';
        for (int v : valves)

s << v << ' ';
        s << '\n';
        robot.write(s);
        std::function<void(const std::vector<ooc::Block> &)> put = [&](const auto &list) {
            s << list.size() << ' ';
            for (const auto &b : list) {
                s << int(b.op) << ' ' << b.count << ' ';
                put(b.children);
            }
        };
        put(pumpProgram);
        s << '\n';
    }
    // Читаем поля в порядке записи и проверяем допустимость значений, прежде чем продолжать игру.
    bool read(std::istream &s) {
        WaterState r;
        std::string magic;
        if (!(s >> magic) || magic != "OOC_WATER_2" ||
            !(s >> r.room >> r.stability >> r.filterStage) || r.room < 0 || r.room > 2 ||

r.stability < 0 || r.stability > 100 || r.filterStage < 0 || r.filterStage > 4)
            return false;
        for (bool *b :
             {&r.note, &r.archive, &r.isolated, &r.mesh, &r.diagnosed, &r.attempted, &r.discovered,

&r.toolRemoved, &r.faultyRemoved, &r.cartridge, &r.installed, &r.connector,
              &r.waterOn, &r.following, &r.lift, &r.repairTaken, &r.repairUsed})
            if (!(s >> *b))
                return false;
        for (int &v : r.valves)
            if (!(s >> v) || v < 0 || v > 3)
                return false;
        if (!r.robot.read(s))
            return false;
        int budget = 0;
        std::function<bool(std::vector<ooc::Block> &, int)> get = [&](auto &list, int depth) {
            int n;
            if (depth > 7 || !(s >> n) || n < 0 || n > 24 || budget + n > 128)
                return false;
            budget += n;
            for (int i = 0; i < n; ++i) {
                int op, count;
                if (!(s >> op >> count) || count < 1 || count > 6)
                    return false;
                if (op != int(ooc::Op::Loop) && op != int(ooc::Op::IfModule) &&
                    op != int(ooc::Op::Spin) && op != int(ooc::Op::Vent) &&
                    op != int(ooc::Op::Connect))
                    return false;
                ooc::Block b{ooc::Op(op), count, {}};
                if (!get(b.children, depth + 1))
                    return false;
                list.push_back(b);
            }
            return true;
        };
        if (!get(r.pumpProgram, 0))
            return false;
        if ((r.waterOn && (!r.installed || !r.filterReady() || !r.routed())) ||
            (r.installed && !r.faultyRemoved) || (r.discovered && !r.attempted) ||
            (r.following && !r.waterOn) || (r.lift && !r.waterOn))
            return false;
        *this = std::move(r);
        return true;
    }
    // Записываем прогресс в файл. Об успешном сохранении сообщаем только по результату записи.
    bool save(const std::filesystem::path &path) const {
        auto temp = path;
        temp += ".tmp";
        {
            std::ofstream s(temp);
            if (!s)
                return false;
            write(s);
            s.flush();
            if (!s)
                return false;
        }
        std::error_code ec;
        std::filesystem::rename(temp, path, ec);
        if (ec) {
            std::filesystem::copy_file(temp, path,
                                       std::filesystem::copy_options::overwrite_existing, ec);
            if (ec)
                return false;
            std::filesystem::remove(temp, ec);
        }
        return true;
    }
};
} 
