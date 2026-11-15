// НАЗНАЧЕНИЕ ФАЙЛА: SafeText.hpp
// Переход от обычной строки C++ к строке SFML через безопасное декодирование UTF-8. Нужен, чтобы русские надписи не повреждались на экране.
// Как читать: сначала смотрите имя функции, затем её входные данные и условия.
// Слова state/world/runtime — состояние/оборудование/временные ресурсы. Рисунок и логика связаны, но это разные операции.

#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "TextEncoding.hpp"
#include <SFML/System/String.hpp>
namespace ooc {
inline sf::String safeText(const std::string &text) {
    const auto decoded = decodeText(text);
    return sf::String::fromUtf32(decoded.begin(), decoded.end());
}
// Продолжаем описание текущей операции. Имена и аргументы связывают этот участок с окружающей функцией; результат используется следующими шагами, поэтому порядок строк сохраняется.
} // namespace ooc
