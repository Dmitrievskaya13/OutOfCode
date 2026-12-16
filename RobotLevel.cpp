// Головоломка с роботом R-02: маршрут, команды движения, проверка программы и реакция на результат.
#include "ProgramCommand.hpp"
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "RobotLevel.hpp"
#include <istream>
#include <ostream>
#include <algorithm>
namespace ooc::water {
std::string opCode(Op op) {
    static const char *code[]{"move();",
                              "turnLeft();",
                              "turnRight();",
                              "if (cartridgeFound()) take();",
                              "if (atDock()) install();",
                              "if (pathClear()) move();",
                              "for (int i=0; i<N; ++i)"};
    const int n = static_cast<int>(op);
    return n >= 0 && n < OpCount ? code[n] : "?";
}
std::string opHelp(Op op) {
    switch (op) {
    case Op::Move:
        return U(

u8"Двигает робота на одну клетку вперёд по направлению стрелки. Если впереди стена или закрытый переход, выполнение остановится. Поворот сам по себе не перемещает робота.");
    case Op::Left:
        return U(
            u8"Поворачивает робота на 90 градусов влево относительно его текущего направления. Например, при взгляде на север слева будет запад.");
    case Op::Right:
        return U(
            u8"Поворачивает робота на 90 градусов вправо. Положение остаётся тем же. Смотрите на стрелку направления на карте.");
    case Op::Take:
        return U(

u8"Условие: если картридж находится в текущей клетке, робот забирает его. Иначе действие пропускается. После подбора откроется отдельная программа возвращения.");
    case Op::Install:
        return U(
            u8"Условие: если робот стоит на доке A5 и несёт картридж, он подключает его к кассете выдачи. Иначе действие пропускается.");
    case Op::IfClear:
        return U(
            u8"Проверяет клетку впереди. Если путь свободен, делает шаг; если нет — пропускает шаг без ошибки. Полезно, но само по себе не помогает обойти препятствие.");
    case Op::For:
        return U(

            u8"Цикл повторяет блоки внутри рамки N раз. Число N меняется кнопками − и +. Сначала заполните тело цикла. Внутрь можно вставить до трёх действий; они выполняются по порядку на каждом повторе.");
    }
    return {};
}
const std::vector<Block> &RobotLevel::program() const {
    return mission_ == Mission::Fetch ? outbound_ : returning_;
}
std::vector<Block> &RobotLevel::editProgram() {
    return mission_ == Mission::Fetch ? outbound_ : returning_;
}
// Запоминаем причину остановки, чтобы пульт мог объяснить, на какой операции прервался маршрут.
bool RobotLevel::fail(const std::string &message) {
    status_ = Status::Error;
    log_ = message;
    return false;
}
// Направление задаёт смещение на одну клетку. Сама проверка соседней клетки робота не перемещает.
Cell RobotLevel::ahead() const {

static const int dx[]{0, 1, 0, -1}, dy[]{-1, 0, 1, 0};
    return {robot_.x + dx[direction_], robot_.y + dy[direction_]};
}
// Проверяем границы поля и препятствия до перемещения, чтобы робот остался на последней доступной клетке.
bool RobotLevel::walkable(Cell c) const {
    static const char *map[]{".......", ".#####.", ".......", "###.##.", "......."};
    if (c.x < 0 || c.x >= 7 || c.y < 0 || c.y >= 5 || map[c.y][c.x] == '#')
        return false;
    if (c.x == 3 && c.y == 3 && !bypass_)
        return false;
    if (c.x == 6 && c.y == 2 && mission_ != Mission::Fetch)
        return false;
    return true;
}
void RobotLevel::enableBypass() {
    bypass_ = true;
    log_ = U(u8"Переход D4 разблокирован. Обратный маршрут открыт.");
}
// Очищаем счётчики выполнения отдельно от положения робота и состояния задания.
void RobotLevel::clearExecution() {
    obstacle_ = {-1, -1};
    instructions_.clear();
    pc_ = 0;
    activeTop_ = activeChild_ = -1;
    iteration_ = iterationCount_ = 0;
    status_ = Status::Ready;
    log_ = U(u8"R-02 ожидает команды в ") + std::string(1, char('A' + robot_.x)) +
           std::to_string(robot_.y + 1) + U(u8". Новый запуск начинается отсюда.");
}
void RobotLevel::reset() {
    clearExecution();
    if (mission_ == Mission::Fetch) {
        robot_ = {0, 4};
        direction_ = 1;
        carrying_ = false;
    } else if (mission_ == Mission::Return) {
        robot_ = {6, 0};
        direction_ = 0;
        carrying_ = true;
    } else {
        robot_ = {0, 4};
        direction_ = 3;
        carrying_ = mission_ == Mission::AtDock;
    }
    trail_ = {robot_};
    status_ = Status::Ready;
    log_ = mission_ == Mission::Fetch ? U(u8"Робот на A5, смотрит на восток. Картридж — G1.")
           : mission_ == Mission::Return
               ? U(u8"Робот на G1, смотрит на север. Возврат — к доку A5. G3 закрыта.")
               : U(u8"Картридж выдан. Можно восстановить главный клапан.");
}
bool RobotLevel::insert(int top, int child, Block block) {
    if (mission_ != Mission::Fetch && mission_ != Mission::Return)
        return false;
    auto &p = editProgram();
    // Отрицательный индекс обозначает верхний уровень. Иначе обращаемся к телу выбранного цикла.
    if (child < 0) {
        if (p.size() >= 12 || top < 0 || top > static_cast<int>(p.size()))
            return false;
        p.insert(p.begin() + top, std::move(block));
    } else {
        if (top < 0 || top >= static_cast<int>(p.size()) || p[top].op != Op::For ||
            block.op == Op::For)
            return false;
        auto &body = p[top].body;
        if (body.size() >= 3 || child > static_cast<int>(body.size()))
            return false;
        body.insert(body.begin() + child, std::move(block));
    }
    clearExecution();
    return true;
}
bool RobotLevel::remove(int top, int child) {
    if (mission_ != Mission::Fetch && mission_ != Mission::Return)
        return false;
    auto &p = editProgram();
    if (top < 0 || top >= static_cast<int>(p.size()))
        return false;
    if (child < 0)
        p.erase(p.begin() + top);
    else {

auto &body = p[top].body;
        if (child >= static_cast<int>(body.size()))
            return false;
        body.erase(body.begin() + child);
    }
    clearExecution();
    return true;
}
// При переносе внутри одного списка удаление исходной команды может сдвинуть позицию вставки.
bool RobotLevel::moveBlock(int ft, int fc, int tt, int tc) {
    auto &p = editProgram();
    if (ft < 0 || ft >= static_cast<int>(p.size()))
        return false;
    if (fc >= static_cast<int>(p[ft].body.size()) && fc >= 0)
        return false;
    const Block copy = fc < 0 ? p[ft] : p[ft].body[fc];
    if (tc >= 0 && copy.op == Op::For)
        return false;
    const auto backup = p;
    if (!remove(ft, fc))
        return false;
    // После удаления блока все следующие позиции сдвигаются на одну. Учитываем это при вставке.
    if (fc < 0 && tt > ft)

--tt;
    if (fc >= 0 && ft == tt && tc > fc)
        --tc;
    // Если новая позиция не подходит, возвращаем команду на прежнее место.
    if (insert(tt, tc, copy))
        return true;
    p = backup;
    clearExecution();
    return false;
}
// Меняем число повторений выбранного цикла в пределах, разрешённых редактором.
bool RobotLevel::changeRepeat(int top, int delta) {
    if (mission_ != Mission::Fetch && mission_ != Mission::Return)
        return false;
    auto &p = editProgram();
    if (top < 0 || top >= static_cast<int>(p.size()) || p[top].op != Op::For)
        return false;
    p[top].repeat = std::clamp(p[top].repeat + delta, 1, 6);
    clearExecution();
    return true;
}
void RobotLevel::clear() {
    if (mission_ != Mission::Fetch && mission_ != Mission::Return)
        return;
    editProgram().clear();
    clearExecution();
}
// Готовим счётчики для нового запуска. Маршрут продолжается с текущей позиции робота.
bool RobotLevel::begin() {
    if (mission_ != Mission::Fetch && mission_ != Mission::Return)
        return false;
    clearExecution();
    if (!activated_)
        return fail(U(
            u8"Робот выключен. Закройте редактор и нажмите станцию робота за стеклом. Затем «Включить робота»."));
    if (mission_ == Mission::Return && !bypass_)
        return fail(U(
            u8"Переход D4 закрыт. В техническом проходе нажмите переключатель справа, затем вернитесь к пульту."));
    const auto &p = program();
    if (p.empty())
        return fail(U(u8"Программа пуста. Перетащите команды в редактор."));
    for (int i = 0; i < static_cast<int>(p.size()); ++i) {
        const auto &b = p[i];
        if (b.op == Op::For) {
            if (b.body.empty())
                return fail(U(u8"У цикла пустое тело. Перетащите действие внутрь его рамки."));
            if (b.repeat < 1 || b.repeat > 6 || b.body.size() > 3)
                return fail(U(u8"Недопустимые параметры цикла."));
            for (int repeat = 1; repeat <= b.repeat; ++repeat)
                for (int j = 0; j < static_cast<int>(b.body.size()); ++j) {
                    if (b.body[j].op == Op::For)
                        return fail(U(u8"В этой главе цикл нельзя помещать внутрь другого цикла."));
                    instructions_.push_back({b.body[j].op, i, j, repeat, b.repeat});
                }
        } else
            instructions_.push_back({b.op, i, -1, 0, 0});
    }
    if (instructions_.size() > 256)
        return fail(U(u8"Программа слишком длинная."));
    status_ = Status::Running;
    log_ = U(u8"Программа загружена. Можно запускать по шагам.");
    return true;
}

// Один вызов продвигает программу на один шаг. Пульт успевает показать движение до следующей команды.
bool RobotLevel::step() {
    if (status_ == Status::Ready && !begin())
        return false;
    if (status_ != Status::Running)
        return false;
    if (pc_ >= instructions_.size()) {
        status_ = Status::Stopped;
        log_ = U(u8"Программа завершена. R-02 остаётся в ") + std::string(1, char('A' + robot_.x)) +
               std::to_string(robot_.y + 1) + U(u8". Следующие команды начнутся с этой позиции.");
        return true;
    }
    const auto instruction = instructions_[pc_++];
    activeTop_ = instruction.top;
    activeChild_ = instruction.child;
    iteration_ = instruction.iteration;
    iterationCount_ = instruction.count;
    std::unique_ptr<ooc::ProgramCommand> command = std::make_unique<ooc::RobotCommand>([&](int) {
    switch (instruction.op) {
    case Op::Move:
        if (!walkable(ahead())) {
            obstacle_ = ahead();
            if (obstacle_ == Cell{3, 3} && !bypass_)
                return fail(U(
                    u8"D4 закрыт: нужен переключатель справа в техническом проходе. Код менять не надо."));
            if (obstacle_ == Cell{6, 2} && mission_ != Mission::Fetch)
                return fail(U(u8"G3 перекрыта заслонкой. Осмотрите схему: нужен другой путь."));
            const std::string cell =
                obstacle_.x < 0 || obstacle_.x >= 7 || obstacle_.y < 0 || obstacle_.y >= 5
                    ? U(u8"за границей пути")
                    : std::string(1, static_cast<char>('A' + obstacle_.x)) +
                          std::to_string(obstacle_.y + 1);
            return fail(
                U(u8"Препятствие: ") + cell +
                U(u8". Робот не сделал опасный шаг. Проверьте последний поворот и число повторов; в камере место подсвечено."));
        }
        robot_ = ahead();
        trail_.push_back(robot_);
        log_ = U(u8"Шаг выполнен.");
        break;
    case Op::IfClear:
        if (walkable(ahead())) {
            robot_ = ahead();
            trail_.push_back(robot_);
            log_ = U(u8"Условие pathClear() истинно — шаг выполнен.");

        } else
            log_ = U(u8"Условие pathClear() ложно — шаг пропущен.");
        break;

    case Op::Left:
        direction_ = (direction_ + 3) % 4;
        log_ = U(u8"Поворот влево.");
        break;
    case Op::Right:
        direction_ = (direction_ + 1) % 4;
        log_ = U(u8"Поворот вправо.");
        break;
    case Op::Take:
        if (mission_ == Mission::Fetch && robot_ == Cell{6, 0}) {
            carrying_ = true;
            mission_ = Mission::Return;
            status_ = Status::Checkpoint;
            log_ = U(
                u8"Картридж забран. G3 перекрыта аварийной заслонкой. В проходе включите обход D4 и составьте обратную программу.");
            return true;
        }

        log_ = U(u8"cartridgeFound() ложно. Картридж находится на G1.");
        break;
    case Op::Install:
        if (mission_ == Mission::Return && carrying_ && robot_ == Cell{0, 4}) {
            mission_ = Mission::AtDock;
            status_ = Status::Checkpoint;
            log_ = U(
                u8"Робот доставил картридж к доку выдачи. Разъём повреждён: осмотрите док выдачи и подготовьте подключение.");
            return true;
        }
        log_ = U(u8"atDock() ложно или картридж не взят. Док подключения — A5.");
        break;
    case Op::For:
        return fail(U(u8"Внутренняя ошибка компиляции цикла."));
    }
    if (iteration_ > 0)
        log_ = U(u8"Повтор ") + std::to_string(iteration_) + U(u8" из ") +
               std::to_string(iterationCount_) + ". " + log_;
    return true;
    });
    return command->execute();
}
// Последовательно выполняем команды до остановки или контрольной точки задания.
bool RobotLevel::runToCheckpoint() {
    if (!begin())
        return false;
    for (int guard = 0; guard < 300 && status_ == Status::Running; ++guard)
        step();
    return status_ == Status::Checkpoint;
}
bool RobotLevel::finish() {
    if (mission_ != Mission::Delivered || !memoryRead_)
        return false;
    mission_ = Mission::Finished;
    return true;
}
std::string RobotLevel::goal() const {
    if (mission_ == Mission::Finished)
        return U(u8"Глава 2 пройдена");
    if (!activated_)
        return U(u8"Включите робота на станции за стеклом");
    if (mission_ == Mission::Delivered)
        return memoryRead_ ? U(u8"Вызовите лифт кнопкой справа от двери")
                           : U(u8"Прочитайте запись из памяти робота");
    if (mission_ == Mission::AtDock)
        return connectorReady_ ? U(u8"Запрограммируйте установку картриджа")
                               : U(u8"В ремонтном отсеке подготовьте разъём щита");
    if (mission_ == Mission::Return)
        return bypass_ ? U(u8"Верните робота к A5 по обходному маршруту")
                       : U(u8"В проходе включите переключатель D4 справа");
    return mapRead_ ? U(u8"На пульте отправьте робота за картриджем")
                    : U(u8"Изучите карту прохода: лист справа на столе");
}
void RobotLevel::activate() {
    if (activated_)
        return;
    activated_ = true;
    reset();
    log_ = U(u8"Робот включён. Камера и манипулятор исправны. Изучите карту на столе.");
}
bool RobotLevel::prepareConnector() {
    if (mission_ != Mission::AtDock)
        return false;
    connectorReady_ = true;
    resetArm();
    log_ = U(u8"Кабель выровнен, фиксатор открыт. Теперь задайте программу манипулятора.");
    return true;
}
bool RobotLevel::readMemory() {
    if (mission_ != Mission::Delivered && mission_ != Mission::Finished)
        return false;
    memoryRead_ = true;
    return true;
}
std::string armCode(ArmOp op) {
    switch (op) {
    case ArmOp::Align:
        return "arm.align();";
    case ArmOp::Lower:
        return "arm.lower();";
    case ArmOp::Release:
        return "grip.release();";
    case ArmOp::Check:
        return "if (contactOK()) power.on();";
    }
    return "?";
}
std::string armHelp(ArmOp op) {
    switch (op) {
    case ArmOp::Align:
        return U(
            u8"Выравнивает картридж над разъёмом. Герой сначала должен подготовить сам разъём в доке выдачи.");
    case ArmOp::Lower:
        return U(
            u8"Опускает груз в гнездо. Без выравнивания нельзя опускать: контакты могут погнуться.");
    case ArmOp::Release:
        return U(
            u8"Разжимает захват. Делайте это только после опускания картриджа: груз должен стоять в гнезде.");
    case ArmOp::Check:
        return U(
            u8"Проверяет контакт и включает питание. Сработает после правильной установки и освобождения груза.");
    }
    return {};
}
bool RobotLevel::appendArm(ArmOp op) {
    if (mission_ != Mission::AtDock || arm_.size() >= 6)
        return false;
    arm_.push_back(op);
    resetArm();
    return true;
}
bool RobotLevel::removeArm(int index) {
    if (mission_ != Mission::AtDock || index < 0 || index >= static_cast<int>(arm_.size()))
        return false;
    arm_.erase(arm_.begin() + index);
    resetArm();
    return true;
}
void RobotLevel::resetArm() {
    if (mission_ != Mission::AtDock)
        return;
    aligned_ = false;
    lowered_ = false;
    released_ = false;
    armPC_ = 0;
    status_ = Status::Ready;
}
void RobotLevel::clearArm() {
    if (mission_ == Mission::AtDock) {
        arm_.clear();
        resetArm();
    }
}
// Перед запуском манипулятора проверяем готовность робота и возвращаем счётчик команд в начало.
bool RobotLevel::beginArm() {
    if (mission_ != Mission::AtDock)
        return false;
    resetArm();
    if (!connectorReady_)
        return fail(U(u8"Сначала подготовьте разъём в доке выдачи."));
    if (arm_.empty())
        return fail(U(u8"Программа манипулятора пуста. Перетащите блоки из библиотеки."));
    status_ = Status::Running;
    return true;
}
// Положение захвата ограничивает следующую операцию. Ошибка останавливает выполнение последовательности.
bool RobotLevel::stepArm() {
    if (status_ == Status::Ready && !beginArm())
        return false;
    if (status_ != Status::Running || mission_ != Mission::AtDock)
        return false;
    if (armPC_ >= static_cast<int>(arm_.size()))
        return fail(U(u8"Команды закончились. Добавьте проверку контакта и включение питания."));
    switch (arm_[armPC_++]) {
    case ArmOp::Align:
        aligned_ = true;
        log_ = U(u8"Манипулятор выровнен над гнездом.");
        break;
    case ArmOp::Lower:
        if (!aligned_)
            return fail(
                U(u8"Груз нельзя опустить: сначала arm.align(). Картридж остаётся в захвате."));
        lowered_ = true;
        log_ = U(u8"Картридж опущен в гнездо.");
        break;
    case ArmOp::Release:
        if (!lowered_)
            return fail(U(u8"Нельзя отпускать груз в воздухе. Сначала опустите его в гнездо."));
        released_ = true;
        log_ = U(u8"Захват освобождён. Осталось проверить контакт.");
        break;
    case ArmOp::Check:
        if (!released_ || !lowered_)
            return fail(U(u8"Контакт не готов: картридж должен стоять в гнезде, захват открыт."));
        carrying_ = false;
        mission_ = Mission::Delivered;
        status_ = Status::Checkpoint;
        log_ = U(
            u8"Картридж помещён в кассету выдачи. Заберите его и установите в пульт главного клапана.");
        return true;
    }
    return true;
}
// Порядок полей составляет формат сохранения. При добавлении значения нужно согласовать его место с чтением.
void RobotLevel::write(std::ostream &s) const {
    s << "R02_3\n"

<< activated_ << ' ' << connectorReady_ << ' ' << memoryRead_ << ' ' << bypass_ << ' '
      << mapRead_ << ' ' << logRead_ << ' ' << powerRead_ << ' ' << int(mission_) << '\n';
    s << robot_.x << ' ' << robot_.y << ' ' << direction_ << ' ' << carrying_ << '\n';
    for (const auto *p : {&outbound_, &returning_}) {
        s << p->size() << '\n';
        for (const auto &b : *p) {
            s << int(b.op) << ' ' << b.repeat << ' ' << b.body.size();
            for (const auto &a : b.body)
                s << ' ' << int(a.op);
            s << '\n';
        }
    }
    s << arm_.size();
    for (auto a : arm_)
        s << ' ' << int(a);
    s << '\n';
}
// Читаем поля в порядке записи и проверяем допустимость значений, прежде чем продолжать игру.
bool RobotLevel::read(std::istream &s) {
    RobotLevel r;
    int m;
    std::string marker;
    if (!(s >> marker))
        return false;
    bool modern = marker == "R02_3";
    if (modern) {
        if (!(s >> r.activated_))
            return false;
    } else {
        if (marker != "0" && marker != "1")
            return false;
        r.activated_ = marker == "1";
    }
    if (!(s >> r.connectorReady_ >> r.memoryRead_ >> r.bypass_ >> r.mapRead_ >> r.logRead_ >>

r.powerRead_ >> m) ||
        m < 0 || m > 4)
        return false;
    r.mission_ = Mission(m);
    if (modern) {
        if (!(s >> r.robot_.x >> r.robot_.y >> r.direction_ >> r.carrying_) || r.robot_.x < 0 ||
            r.robot_.x > 6 || r.robot_.y < 0 || r.robot_.y > 4 || r.direction_ < 0 ||
            r.direction_ > 3)
            return false;
        if (!r.walkable(r.robot_))
            return false;
    }
    for (auto *p : {&r.outbound_, &r.returning_}) {
        int n;
        if (!(s >> n) || n < 0 || n > 12)
            return false;
        for (int i = 0; i < n; ++i) {
            int op, count, children;
            if (!(s >> op >> count >> children) || op < 0 || op >= OpCount || count < 1 ||
                count > 6 || children < 0 || children > 3 || (children && op != int(Op::For)))
                return false;
            Block b{Op(op), count, {}};
            for (int j = 0; j < children; ++j) {
                int a;
                if (!(s >> a) || a < 0 || a >= int(Op::For))
                    return false;
                b.body.push_back({Op(a)});
            }
            p->push_back(b);
        }
    }
    int n;
    if (!(s >> n) || n < 0 || n > 6)
        return false;
    for (int i = 0; i < n; ++i) {
        int a;
        if (!(s >> a) || a < 0 || a > 3)
            return false;
        r.arm_.push_back(ArmOp(a));
    }
    if (r.mission_ != Mission::Fetch && !r.activated_)
        return false;
    if (modern) {
        r.clearExecution();
        r.trail_ = {r.robot_};
    } else
        r.reset();
    r.resetArm();
    *this = std::move(r);
    return true;
}
} 
