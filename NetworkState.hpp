// Правила сетевой главы: состояние контуров, стабильность, этапы восстановления и чтение/запись сохранения.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "Core.hpp"
namespace ooc::network {
enum class Command { Enable, Loop, Diagnose, IfReady, Connect, IfSignal, Report };
struct Instruction {
    Command op = Command::Enable;
    int value = 2;
    std::vector<Instruction> body;
};
struct Frame {
    std::array<bool, 5> enabled{}, checked{}, connected{}, reports{};
    int index = -1;
    std::string message;
};
// Объединяем итог проверки и её историю, чтобы терминал мог показать причину остановки по шагам.
struct Result {
    bool ok = false;
    std::string message;
    std::vector<Frame> frames;
};
// Объект станции хранит прогресс сектора и проверяет, допустим ли переход к следующему этапу.
class Station {
  public:
    int room = 0, stability = 100, repairStage = 0, robotX = 0, robotY = 2, robotDir = 1,
        antenna = 0;
    bool note = false, spare = false, kit = false, kitTaken = false, isolated = false,
         connector = false, receiving = false, linked = false, manual = false, city = false;

std::array<bool, 5> reports{};
    // Проверяем условия включения приёмника перед изменением состояния линии.
    bool enableReceiver(int index) {
        if (room != 0 || repairStage != 3 || index != 2)
            return false;
        receiving = true;
        return true;
    }
    // Перед отправкой сверяем готовность системы связи. Результат определяет дальнейший ход главы.
    bool sendReport(int index) {
        if (room != 2 || !linked || index < 0 || index >= 5 || signal[index] < 60)
            return false;
        reports[index] = true;
        city = std::all_of(reports.begin(), reports.end(), [](bool b) { return b; });
        return true;
    }
    std::array<int, 5> signal{{82, 76, 0, 91, 68}};
    std::array<std::vector<Instruction>, 3> programs;
    // За ошибку применения уменьшаем стабильность. Нижняя граница нужна для однозначной проверки проигрыша.
    void error() {
        stability = std::max(0, stability - 20);
    }
    // Восстановление ограничено максимальной стабильностью, даже если запас до ремонта был почти полным.
    bool repair(int action) {
        if (action != repairStage || repairStage >= 3 || (action == 2 && !spare))
            return false;
        ++repairStage;
        if (action == 2)
            spare = false;
        return true;
    }
    bool useKit() {
        if (!kit || stability <= 0 || stability >= 100)
            return false;
        kit = false;
        stability = std::min(100, stability + 20);
        return true;
    }
    // Меняем настройку выбранного канала, сохраняя остальные значения массива.
    void tune(int delta) {
        antenna = std::clamp(antenna + delta, -5, 5);
        signal[2] = antenna == 2 ? 84 : std::max(0, 52 - std::abs(antenna - 2) * 14);
    }
    // Проверяем границы поля и препятствия до перемещения, чтобы робот остался на последней доступной клетке.
    bool walkable(int x, int y) const {
        return x >= 0 && x < 5 && y >= 0 && y < 3 && !(x == 2 && y == 1);
    }
    // Проверка собирает последовательность состояний для показа на терминале. Решение о применении принимает код главы.
    Result check(const std::vector<Instruction> &program) const {
        Result r;
        Frame state;
        state.enabled = {true, true, false, true, true};
        int budget = 0;
        bool failed = false;
        // Фиксируем промежуточный результат до следующей команды, чтобы его можно было показать отдельно.
        auto emit = [&](std::string text) {
            state.message = std::move(text);
            r.frames.push_back(state);
        };
        // Сохраняем причину ошибки вместе с уже пройденными шагами для разбора на терминале.
        auto fail = [&](const std::string &text) {
            failed = true;
            r.message = text;
            emit(text);
        };
        std::function<void(const std::vector<Instruction> &, int, int)> run;
        run = [&](const auto &list, int index, int depth) {
            if (depth > 6) {
                fail("Слишком глубокая вложенность.");
                return;
            }
            for (const auto &b : list) {
                if (failed)
                    return;
                if (++budget > 192) {
                    fail("Превышен лимит инструкций.");
                    return;
                }
                if (b.op == Command::Loop) {
                    if (b.value < 1 || b.value > 6 || b.body.empty()) {
                        fail("Цикл должен иметь тело и 1–6 повторений.");
                        return;
                    }
                    for (int i = 0; i < b.value && !failed; ++i) {
                        state.index = i;
                        emit("i = " + std::to_string(i));
                        run(b.body, i, depth + 1);
                    }
                    continue;
                }
                int slot = b.op == Command::Enable ? b.value : index;
                state.index = slot;
                if (slot < 0 || slot >= 5) {
                    fail("Выход за границы массива: допустимы индексы 0…4.");
                    return;
                }
                switch (b.op) {
                case Command::Enable:
                    if (room != 0 || repairStage != 3) {
                        fail("Сначала замените повреждённый модуль приёмника.");
                        return;
                    }
                    state.enabled[slot] = true;
                    emit("receivers[" + std::to_string(slot) + "] включён");
                    break;
                case Command::Diagnose:
                    if (room != 1 || !receiving || !isolated || !connector) {
                        fail("Проверьте резервную линию и соединитель в канале.");
                        return;
                    }
                    state.checked[slot] = true;
                    emit("lines[" + std::to_string(slot) + "] исправна");
                    break;
                case Command::IfReady:
                    if (state.checked[slot]) {
                        emit("lines[" + std::to_string(slot) + "].isReady() = true");
                        run(b.body, index, depth + 1);
                    } else
                        emit("isReady() = false: сначала диагностика");
                    break;
                case Command::Connect:
                    if (room != 1 || !state.checked[slot]) {
                        fail("Перед подключением нужна диагностика той же линии.");
                        return;
                    }
                    state.connected[slot] = true;
                    emit("Линия " + std::to_string(slot) + " подключена");
                    break;
                case Command::IfSignal:
                    emit("signal[" + std::to_string(slot) + "] = " + std::to_string(signal[slot]) +
                         (signal[slot] >= 60 ? " ≥ 60" : " < 60"));
                    if (signal[slot] >= 60)
                        run(b.body, index, depth + 1);
                    break;
                case Command::Report:
                    if (room != 2 || !linked || signal[slot] < 60) {
                        fail("Нельзя передать отчёт: слабый сигнал или нет связи.");
                        return;
                    }
                    state.reports[slot] = true;
                    emit("Район " + std::to_string(slot + 1) + " подтвердил приём");
                    break;
                default:
                    fail("Неизвестная команда.");
                    return;
                }
            }
        };
        run(program, -1, 0);
        auto all = [](const auto &a) {
            return std::all_of(a.begin(), a.end(), [](bool b) { return b; });
        };
        r.ok = !failed && (room == 0   ? all(state.enabled)
                           : room == 1 ? all(state.connected)
                                       : all(state.reports));
        if (!failed)
            r.message =
                r.ok
                    ? "Проверка пройдена. Все пять районов на связи."
                    : "Программа завершена, но не все элементы обработаны. Проверьте индексы и сигнал.";
        return r;
    }
    // Порядок полей составляет формат сохранения. При добавлении значения нужно согласовать его место с чтением.
    bool write(std::ostream &f) const {
        f << "OOC_NETWORK_2\n"

<< room << ' ' << stability << ' ' << repairStage << ' ' << robotX << ' ' << robotY << ' '
          << robotDir << ' ' << antenna << '\n';
        for (bool b :
             {note, spare, kit, kitTaken, isolated, connector, receiving, linked, manual, city})

f << b << ' ';
        for (int n : signal)
            f << n << ' ';
        for (bool b : reports)
            f << b << ' ';
        std::function<void(const std::vector<Instruction> &)> put = [&](const auto &a) {
            f << a.size() << ' ';
            for (const auto &b : a) {
                f << int(b.op) << ' ' << b.value << ' ';
                put(b.body);
            }
        };
        for (const auto &a : programs)
            put(a);
        return bool(f);
    }
    // Читаем поля в порядке записи и проверяем допустимость значений, прежде чем продолжать игру.
    bool read(std::istream &f) {
        Station s;
        std::string tag;
        if (!(f >> tag) || (tag != "OOC_NETWORK_1" && tag != "OOC_NETWORK_2") ||

!(f >> s.room >> s.stability >> s.repairStage >> s.robotX >> s.robotY >> s.robotDir >>
              s.antenna))
            return false;
        if (s.room < 0 || s.room > 2 || s.stability < 0 || s.stability > 100 || s.repairStage < 0 ||
            s.repairStage > 3 || !s.walkable(s.robotX, s.robotY) || s.robotDir < 0 ||
            s.robotDir > 3 || s.antenna < -5 || s.antenna > 5)
            return false;
        for (bool *b : {&s.note, &s.spare, &s.kit, &s.kitTaken, &s.isolated, &s.connector,
                        &s.receiving, &s.linked, &s.manual, &s.city})
            if (!(f >> *b))
                return false;
        for (int &n : s.signal)
            if (!(f >> n) || n < 0 || n > 100)
                return false;
        if (tag == "OOC_NETWORK_2") {
            for (bool &b : s.reports)
                if (!(f >> b))
                    return false;
        } else if (s.city)
            s.reports.fill(true);
        int budget = 0;
        std::function<bool(std::vector<Instruction> &, int)> get = [&](auto &a, int depth) {
            int n;
            if (depth > 6 || !(f >> n) || n < 0 || n > 24 || (budget += n) > 128)
                return false;
            for (int i = 0; i < n; ++i) {
                int op, value;
                if (!(f >> op >> value) || op < 0 || op > 6 || value < 0 || value > 6)
                    return false;
                Instruction b{Command(op), value, {}};
                if (!get(b.body, depth + 1))
                    return false;
                a.push_back(b);
            }
            return true;
        };
        for (auto &a : s.programs)
            if (!get(a, 0))
                return false;
        if ((s.receiving && s.repairStage != 3) || (s.connector && !s.isolated) ||

(s.linked && (!s.receiving || !s.connector)) || (s.city && !s.linked))
            return false;
        *this = std::move(s);
        return true;
    }
};
// Эталонная программа задаёт порядок действий для проверки механики уровня.
inline std::vector<Instruction> solution(int room) {
    if (room == 0)
        return {{Command::Enable, 2, {}}};
    if (room == 1)
        return {{Command::Loop,
                 5,
                 {{Command::Diagnose, 0, {}}, {Command::IfReady, 0, {{Command::Connect, 0, {}}}}}}};
    return {{Command::Loop, 5, {{Command::IfSignal, 0, {{Command::Report, 0, {}}}}}}};
}

} 
