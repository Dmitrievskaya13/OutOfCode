// Небольшая учебная головоломка про пузырьковую сортировку. В ней показано, как числа меняются местами шаг за шагом.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include <array>
#include <algorithm>
#include <string>
#include <vector>
namespace ooc::network {
enum class SortOp { Outer, Inner, Compare, Swap };
// Копия массива фиксирует порядок элементов до следующего обмена. Индекс указывает на сравниваемую пару.
struct SortFrame {
    std::array<int, 5> values{};
    int j = -1, pass = 0, fixed = 0;
    bool swap = false;
    std::string message;
};
struct SortResult {
    bool ok = false;
    std::string message;
    std::vector<SortFrame> frames;
};
// Сначала сверяем порядок собранных блоков. Только после этого строим кадры сортировки.
inline SortResult bubble(const std::vector<SortOp> &program) {
    SortResult r;
    if (program !=
        std::vector<SortOp>{SortOp::Outer, SortOp::Inner, SortOp::Compare, SortOp::Swap}) {
        r.message =
            "Порядок: внешний проход → соседние элементы → сравнение → обмен внутри if. Посмотрите подсказку.";
        return r;
    }
    std::array<int, 5> a{{5, 1, 4, 2, 3}};
    // После прохода наибольший элемент остаётся справа. Следующий проход пропускает уже упорядоченный конец.
    for (int pass = 0; pass < 4; ++pass) {
        for (int j = 0; j < 4 - pass; ++j) {
            r.frames.push_back({a, j, pass, pass, false,
                                "Сравниваем a[" + std::to_string(j) + "] и a[" +
                                    std::to_string(j + 1) + "]: " + std::to_string(a[j]) + " > " +
                                    std::to_string(a[j + 1]) + "?"});
            // Соседей меняем только при нарушении порядка. Отдельный кадр позволяет увидеть сам обмен.
            if (a[j] > a[j + 1]) {
                std::swap(a[j], a[j + 1]);
                r.frames.push_back(
                    {a, j, pass, pass, true, "Левое значение больше: меняем соседей местами."});
            } else
                r.frames.push_back(
                    {a, j, pass, pass, false, "Пара уже по возрастанию. Обмен не нужен."});
        }
        r.frames.push_back({a, -1, pass, pass + 1, false,
                            "Проход " + std::to_string(pass + 1) +
                                " завершён. Справа закреплён ещё один элемент."});
    }
    r.ok = std::is_sorted(a.begin(), a.end());
    r.message = "Массив отсортирован. Порядок фиксаторов восстановлен.";
    r.frames.push_back({a, -1, 4, 5, false, r.message});
    return r;
}

} 
