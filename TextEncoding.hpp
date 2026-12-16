// Работа с русским текстом и UTF-8. Помогает корректно передавать строки между C++ и SFML.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include <cstdint>
#include <string>
namespace ooc {
// Идём по байтам UTF-8. Если в начале есть служебная метка кодировки, пропускаем её.
inline std::u32string decodeText(const std::string &input) {
    std::u32string out;
    out.reserve(input.size());
    std::size_t i = 0;
    if (input.size() >= 3 && static_cast<unsigned char>(input[0]) == 0xef &&
        static_cast<unsigned char>(input[1]) == 0xbb &&
        static_cast<unsigned char>(input[2]) == 0xbf)
        i = 3;
    while (i < input.size()) {
        auto first = static_cast<unsigned char>(input[i]);
        std::uint32_t code = 0, minimum = 0;
        std::size_t count = 0;
        // Латинские буквы и другие однобайтовые символы не требуют чтения продолжения.
        if (first < 0x80) {
            out.push_back(char32_t(first));
            ++i;
            continue;
        }
        if (first >= 0xc2 && first <= 0xdf) {
            code = first & 31;
            count = 2;
            minimum = 0x80;
        } else if (first >= 0xe0 && first <= 0xef) {
            code = first & 15;
            count = 3;
            minimum = 0x800;
        } else if (first >= 0xf0 && first <= 0xf4) {
            code = first & 7;
            count = 4;
            minimum = 0x10000;
        }
        // Сначала проверяем остаток строки. Оборванный символ не должен приводить к чтению за её концом.
        bool valid = count && count <= input.size() - i;
        for (std::size_t n = 1; valid && n < count; ++n) {
            auto byte = static_cast<unsigned char>(input[i + n]);
            if ((byte & 0xc0) != 0x80)
                valid = false;
            else
                code = (code << 6) | (byte & 63);
        }
        valid = valid && code >= minimum && code <= 0x10ffff && !(code >= 0xd800 && code <= 0xdfff);
        if (valid) {
            out.push_back(char32_t(code));
            i += count;

        } else {
            out.push_back(char32_t(0xfffd));
            ++i;
        }
    }
    return out;
}
} 
