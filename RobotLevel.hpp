// Описание данных робота R-02 и его программного маршрута. Здесь перечислены клетки, команды и состояние пульта.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include <iosfwd>
#include <string>
#include <vector>
namespace ooc::water {

    inline std::string U(const char *s) {
    return s;
}
#if defined(__cpp_char8_t)

inline std::string U(const char8_t *s) {
    return std::string(reinterpret_cast<const char *>(s));
}
#endif
enum class Op { Move, Left, Right, Take, Install, IfClear, For };
constexpr int OpCount = 7;
std::string opCode(Op op);
std::string opHelp(Op op);
// Дочерние команды принадлежат своему блоку. Так редактор отличает тело цикла от следующей за ним команды.
struct Block {
    Op op = Op::Move;
    int repeat = 3;
    std::vector<Block> body;
};

struct Cell {
    int x = 0, y = 4;
    bool operator==(Cell b) const {
        return x == b.x && y == b.y;
    }
};

// Этап задания сохраняется между запусками отдельных программ движения.
enum class Mission { Fetch, Return, AtDock, Delivered, Finished };
enum class Status { Ready, Running, Error, Checkpoint, Stopped };
enum class ArmOp { Align, Lower, Release, Check };
std::string armCode(ArmOp op);
std::string armHelp(ArmOp op);
// Модель хранит маршрут, положение и груз. Интерфейс запрашивает эти данные после каждого шага.
class RobotLevel {
  public:
    bool activated() const {
        return activated_;
    }
    bool connectorReady() const {
        return connectorReady_;
    }
    bool memoryRead() const {
        return memoryRead_;
    }
    bool aligned() const {
        return aligned_;
    }
    bool lowered() const {
        return lowered_;
    }
    bool released() const {
        return released_;
    }
    int armPC() const {
        return armPC_;
    }
    Cell obstacle() const {
        return obstacle_;
    }
    const std::vector<ArmOp> &armProgram() const {
        return arm_;
    }
    void write(std::ostream &) const;
    bool read(std::istream &);
    void activate();
    bool prepareConnector();
    bool readMemory();
    bool appendArm(ArmOp op);
    bool removeArm(int index);
    void resetArm();
    void clearArm();
    bool beginArm();
    bool stepArm();
    Mission mission() const {
        return mission_;
    }
    Status status() const {
        return status_;
    }

    Cell robot() const {
        return robot_;
    }

    // Переводим два угла камеры в пространственный вектор взгляда.
    int direction() const {
        return direction_;
    }

    bool carrying() const {
        return carrying_;
    }
    bool bypassOn() const {
        return bypass_;
    }

    bool mapRead() const {
        return mapRead_;
    }
    bool logRead() const {
        return logRead_;
    }
    bool powerRead() const {
        return powerRead_;
    }
    const std::string &log() const {
        return log_;
    }
    const std::vector<Cell> &trail() const {
        return trail_;
    }
    const std::vector<Block> &program() const;
    int activeTop() const {
        return activeTop_;
    }
    int activeChild() const {
        return activeChild_;
    }
    int iteration() const {
        return iteration_;
    }
    int iterationCount() const {
        return iterationCount_;
    }
    void readMap() {
        mapRead_ = true;
    }
    void readLog() {
        logRead_ = true;
    }
    void inspectPower() {
        powerRead_ = true;
    }
    void enableBypass();
    bool insert(int top, int child, Block block);
    bool remove(int top, int child = -1);
    bool moveBlock(int fromTop, int fromChild, int toTop, int toChild);
    bool changeRepeat(int top, int delta);
    void clear();
    void reset();
    bool begin();
    bool step();
    bool runToCheckpoint();
    bool finish();
    bool walkable(Cell cell) const;

    std::string goal() const;

private:
    struct Instruction {
        Op op;
        int top, child, iteration, count;
    };

    std::vector<Block> &editProgram();
    void clearExecution();
    bool fail(const std::string &message);
    Cell ahead() const;
    bool activated_ = false, connectorReady_ = false, memoryRead_ = false;
    bool aligned_ = false, lowered_ = false, released_ = false;
    int armPC_ = 0;
    Cell obstacle_{-1, -1};
    std::vector<ArmOp> arm_;
    Mission mission_ = Mission::Fetch;
    Status status_ = Status::Ready;
    Cell robot_;
    int direction_ = 1;

    bool carrying_ = false, bypass_ = false, mapRead_ = false, logRead_ = false, powerRead_ = false;
    std::vector<Block> outbound_, returning_;
    std::vector<Instruction> instructions_;
    std::vector<Cell> trail_{{0, 4}};
    std::size_t pc_ = 0;
    int activeTop_ = -1, activeChild_ = -1, iteration_ = 0, iterationCount_ = 0;
    std::string log_;
};

} 
