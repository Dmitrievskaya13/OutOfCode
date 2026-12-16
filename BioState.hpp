// Логика третьей главы. Здесь хранятся факты о биосфере и проверяются действия игрока, отдельно от рисунка комнаты.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "Core.hpp"
#include <cmath>
namespace ooc::bio {
struct Snapshot {
    int unit = 0, pressure = 0;
    std::array<bool, 3> checked{}, fans{};
    bool exhaust = false, city = false;
    std::string message;
    std::vector<int> path;
};
// Объединяем итог проверки и её историю, чтобы терминал мог показать причину остановки по шагам.
struct Result {
    bool ok = false;
    std::string message;
    std::vector<Snapshot> steps;
};
// Объект станции хранит прогресс сектора и проверяет, допустим ли переход к следующему этапу.
class Station {
  public:
    int room = 0, stability = 100, sensorStage = 0, filterStage = 0, robotX = 0, robotY = 2,
        robotDir = 1;
    bool note = false, sprayOff = false, probe = false, kit = false, kitTaken = false,
         isolated = false, panelCleared = false, ventilating = false, filterStopped = false,
         cleanFilter = false, filterTaken = false, manual = false, city = false;
    bool robotAligned = false, robotLowered = false;
    std::vector<Block> ventilation, air, route;
    // Остальные механизмы проверяют готовность датчика здесь, чтобы порядок ремонта задавался в одном месте.
    bool sensorReady() const {
        return sensorStage == 3;
    }
    bool filterReady() const {
        return filterStage == 3;
    }
    // За ошибку применения уменьшаем стабильность. Нижняя граница нужна для однозначной проверки проигрыша.
    void error() {
        stability = std::max(0, stability - 20);
    }
    // Восстановление ограничено максимальной стабильностью, даже если запас до ремонта был почти полным.
    bool repair() {
        if (!kit || stability <= 0 || stability >= 100)
            return false;
        kit = false;
        stability = std::min(100, stability + 20);
        return true;
    }
    // Каждое действие допустимо только на своём этапе ремонта. Неверный выбор оставляет датчик на прежнем этапе.
    bool serviceSensor(int action) {
        if (action == 0) {
            sprayOff = true;
            return true;
        }
        if (!sprayOff)
            return false;
        if (action == 1 && sensorStage == 0) {
            sensorStage = 1;
            return true;
        }
        if (action == 2 && sensorStage == 1) {
            sensorStage = 2;
            return true;
        }
        if (action == 3 && sensorStage == 2 && probe) {
            probe = false;
            sensorStage = 3;
            return true;
        }
        return false;
    }
    // Состояние фильтра определяет, какая деталь доступна и какой кадр показать после действия.
    bool serviceFilter(int action) {
        if (action == 0) {
            filterStopped = true;
            return true;
        }
        if (!filterStopped)
            return false;
        if (action == 1 && filterStage == 0) {
            filterStage = 1;
            return true;
        }
        if (action == 2 && filterStage == 1 && cleanFilter) {
            cleanFilter = false;
            filterStage = 2;
            return true;
        }
        if (action == 3 && filterStage == 2) {
            filterStage = 3;
            filterStopped = false;
            return true;
        }
        return false;
    }
    // Проверяем границы поля и препятствия до перемещения, чтобы робот остался на последней доступной клетке.
    bool walkable(int x, int y) const {
        return x >= 0 && x < 5 && y >= 0 && y < 3 && !(x == 2 && y == 1);
    }
    // Проверка собирает последовательность состояний для показа на терминале. Решение о применении принимает код главы.
    Result check(const std::vector<Block> &program, int mode) const {
        Result r;
        Snapshot s;
        s.unit = -1;
        int budget = 0;
        bool failed = false;
        // Сохраняем причину ошибки вместе с уже пройденными шагами для разбора на терминале.
        auto fail = [&](const std::string &m) {
            failed = true;
            r.message = m;
            s.message = m;
            r.steps.push_back(s);
        };
        std::function<void(const std::vector<Block> &, int, int, std::vector<int>)> run;
        run = [&](const auto &list, int index, int depth, auto parent) {
            if (depth > 6) {
                fail("Слишком глубокая вложенность.");
                return;
            }
            for (int j = 0; j < int(list.size()) && !failed; ++j) {
                const auto &b = list[j];
                s.path = parent;
                s.path.push_back(j);
                if (++budget > 192) {
                    fail("Превышен лимит инструкций.");
                    return;
                }
                auto path = s.path;
                if (b.op == Op::Loop) {
                    if (b.count < 1 || b.count > 6 || b.children.empty()) {
                        fail("Нужен цикл с телом: 1–6 повторений.");
                        break;
                    }
                    for (int i = 0; i < b.count && !failed; ++i)
                        run(b.children, i, depth + 1, path);
                    continue;
                }
                if (b.op == Op::IfModule) {
                    bool ready = mode == 0 ? (sensorReady() && isolated && panelCleared)
                                           : (ventilating && filterReady());
                    s.message = ready ? "ready() = true" : "ready() = false: контур не подготовлен";
                    r.steps.push_back(s);
                    if (ready)
                        run(b.children, index, depth + 1, path);
                    continue;
                }
                if (b.op == Op::IfCool) {
                    if (s.pressure == 3) {
                        s.message = "pressureOK() = true";
                        r.steps.push_back(s);
                        run(b.children, index, depth + 1, path);
                    } else {
                        s.message = "pressureOK() = false";
                        r.steps.push_back(s);
                    }
                    continue;
                }
                s.unit = index;
                switch (b.op) {
                case Op::Diagnose:
                    if (mode != 0 || !sensorReady() || !isolated || !panelCleared || index < 0 ||
                        index >= 3) {
                        fail(
                            "Диагностика: подготовьте привод и используйте цикл из трёх повторений.");
                        break;
                    }
                    s.checked[index] = true;
                    s.message =
                        "Вентилятор " + std::to_string(index + 1) + ": диагностика пройдена";
                    break;
                case Op::Activate:
                    if (mode != 0 || index < 0 || index >= 3 || !s.checked[index] ||

                        s.fans[index]) {
                        fail("Перед пуском каждого вентилятора нужна его диагностика.");
                        break;
                    }
                    s.fans[index] = true;
                    s.message = "Вентилятор " + std::to_string(index + 1) + " набирает обороты";
                    break;
                case Op::Seal:
                    if (mode != 1 || !ventilating || !filterReady()) {
                        fail("Вытяжка требует рабочую вентиляцию и чистый фильтр.");
                        break;
                    }
                    s.exhaust = true;
                    s.message = "Вытяжка запущена";
                    break;
                case Op::Vent:
                    if (!s.exhaust || s.pressure >= 3) {
                        fail("Сначала вытяжка, затем ровно три шага выравнивания давления.");
                        break;
                    }

                    ++s.pressure;
                    s.message = "Давление: " + std::to_string(s.pressure) + " / 3";
                    break;
                case Op::Connect:
                    if (!s.exhaust || s.pressure != 3) {
                        fail("Городская линия закрыта: давление ещё не выровнено.");
                        break;
                    }
                    s.city = true;
                    s.message = "Чистый воздух поступает в город";
                    break;
                default:
                    fail("Эта команда здесь не применяется.");
                    break;
                }
                if (!failed)
                    r.steps.push_back(s);
            }
        };
        run(program, -1, 0, {});
        r.ok = !failed && !r.steps.empty() &&
               (mode == 0 ? s.fans == std::array<bool, 3>{true, true, true} : s.city);
        if (!failed)
            r.message = r.ok ? "Проверка пройдена. Цель достигнута."

: "Программа завершилась без достижения цели.";
        return r;
    }
    // Порядок полей составляет формат сохранения. При добавлении значения нужно согласовать его место с чтением.
    bool write(std::ostream &f) const {

f << "OOC_BIO_1\n"
          << room << ' ' << stability << ' ' << sensorStage << ' ' << filterStage << ' ' << robotX
          << ' ' << robotY << ' ' << robotDir << '\n';
        for (bool b :
             {note, sprayOff, probe, kit, kitTaken, isolated, panelCleared, ventilating,
              filterStopped, cleanFilter, filterTaken, manual, city, robotAligned, robotLowered})
            f << b << ' ';
        f << '\n';
        std::function<void(const std::vector<Block> &)> put = [&](const auto &a) {
            f << a.size() << ' ';
            for (const auto &b : a) {
                f << int(b.op) << ' ' << b.count << ' ';
                put(b.children);
            }
        };
        put(ventilation);
        put(air);
        put(route);
        return bool(f);
    }
    // Читаем поля в порядке записи и проверяем допустимость значений, прежде чем продолжать игру.
    bool read(std::istream &f) {
        Station c;
        std::string tag;
        if (!(f >> tag) || tag != "OOC_BIO_1" ||

!(f >> c.room >> c.stability >> c.sensorStage >> c.filterStage >> c.robotX >>
              c.robotY >> c.robotDir))
            return false;
        if (c.room < 0 || c.room > 2 || c.stability < 0 || c.stability > 100 || c.sensorStage < 0 ||
            c.sensorStage > 3 || c.filterStage < 0 || c.filterStage > 3 ||
            !c.walkable(c.robotX, c.robotY) || c.robotDir < 0 || c.robotDir > 3)
            return false;
        for (bool *b : {&c.note, &c.sprayOff, &c.probe, &c.kit, &c.kitTaken, &c.isolated,

&c.panelCleared, &c.ventilating, &c.filterStopped, &c.cleanFilter,
                        &c.filterTaken, &c.manual, &c.city, &c.robotAligned, &c.robotLowered})
            if (!(f >> *b))
                return false;
        int budget = 0;
        std::function<bool(std::vector<Block> &, int)> get = [&](auto &a, int depth) {
            int n;
            if (depth > 6 || !(f >> n) || n < 0 || n > 24 || (budget += n) > 96)
                return false;
            for (int i = 0; i < n; ++i) {
                int op, count;
                if (!(f >> op >> count) || op < 0 || op > int(Op::Connect) || count < 1 ||

count > 6)
                    return false;
                Block b{Op(op), count, {}};
                if (!get(b.children, depth + 1))
                    return false;
                a.push_back(b);
            }
            return true;
        };
        if (!get(c.ventilation, 0) || !get(c.air, 0) || !get(c.route, 0))
            return false;
        if ((c.panelCleared && !c.isolated) ||
            (c.ventilating && (!c.sensorReady() || !c.panelCleared)) ||
            (c.city && (!c.ventilating || !c.filterReady())))
            return false;
        *this = std::move(c);
        return true;
    }
};
// Эталонная программа задаёт порядок действий для проверки механики уровня.
inline std::vector<Block> solution(int mode) {
    if (mode == 0)
        return {{Op::IfModule, 1, {{Op::Loop, 3, {{Op::Diagnose}, {Op::Activate}}}}}};
    return {{Op::IfModule,
             1,
             {{Op::Seal}, {Op::Loop, 3, {{Op::Vent}}}, {Op::IfCool, 1, {{Op::Connect}}}}}};
}
} 
