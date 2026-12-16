// Общий интерфейс команд оборудования, робота, циклов и условий.
#pragma once
#include <functional>
#include <memory>
#include <utility>
namespace ooc {

    // Общий интерфейс позволяет выполнять разные команды через один метод. Возвращаемое значение сообщает об успехе.
    class ProgramCommand {
public:
    using Action = std::function<bool(int)>;
    virtual ~ProgramCommand() = default;
    virtual bool execute() const = 0;
};

// Команда хранит действие оборудования. Конкретный механизм передаёт свою функцию при создании команды.
class EquipmentCommand final : public ProgramCommand {
    Action action;

public:
    explicit EquipmentCommand(Action a) : action(std::move(a)) {}
    bool execute() const override { return action(0); }
};
// Команда робота использует тот же интерфейс, поэтому вызывающему коду не нужно знать устройство пульта.
class RobotCommand final : public ProgramCommand {
    Action action;
public:
    explicit RobotCommand(Action a) : action(std::move(a)) {}
    bool execute() const override { return action(0); }
};
// Передаём телу цикла номер повторения. Первая ошибка прерывает оставшиеся итерации.
class LoopCommand final : public ProgramCommand {
    int count;
    Action body;
public:
    LoopCommand(int n, Action a) : count(n), body(std::move(a)) {}
    bool execute() const override {
        if (count < 1 || count > 8) return false;
        for (int i = 0; i < count; ++i)
            if (!body(i)) return false;
        return true;
    }
};
// При ложном условии пропуск действия считается успехом. При истинном возвращаем результат тела.
class ConditionCommand final : public ProgramCommand {
    bool condition;
    Action body;
public:
    ConditionCommand(bool value, Action a) : condition(value), body(std::move(a)) {}
    bool execute() const override { return !condition || body(0); }
};
} 
