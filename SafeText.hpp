// Безопасное создание текста SFML. Вспомогательные функции уменьшают повторение одинакового кода при выводе надписей.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include "TextEncoding.hpp"
#include <SFML/System/String.hpp>
namespace ooc {
// Сначала получаем целые символы Юникода. Так SFML не примет байты русских букв за отдельные знаки.
inline sf::String safeText(const std::string &text) {
    const auto decoded = decodeText(text);
    return sf::String::fromUtf32(decoded.begin(), decoded.end());
}

} 
