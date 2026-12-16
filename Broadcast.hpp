// Текстовая дорожка новостей и объявлений. Она хранит реплики и синхронизирует субтитры со временем звука.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include <algorithm>
#include <fstream>
#include <string>
#include <vector>
namespace ooc {
// Реплика привязана к интервалу времени, поэтому после перемотки можно сразу определить нужный текст.
struct NewsCue {
    float start = 0, end = 0;
    std::string text;
};
class BroadcastPlayback {
  public:
    std::vector<NewsCue> cues;
    float elapsed = 0;
    bool active = false;
    unsigned starts = 0;
    // Открываем запись и проверяем её содержимое до использования в игре.
    bool load(const std::string &path) {
        std::ifstream f(path);
        std::vector<NewsCue> parsed;
        std::string line;
        try {
            while (std::getline(f, line)) {
                if (line.empty())
                    continue;
                auto a = line.find('|'), b = line.find('|', a == std::string::npos ? 0 : a + 1);
                if (a == std::string::npos || b == std::string::npos)
                    return false;
                NewsCue cue{std::stof(line.substr(0, a)), std::stof(line.substr(a + 1, b - a - 1)),
                            line.substr(b + 1)};
                if (cue.start < 0 || cue.end <= cue.start || cue.text.empty() ||
                    (!parsed.empty() && cue.start < parsed.back().end))
                    return false;
                parsed.push_back(cue);
            }
        } catch (...) {
            return false;
        }
        if (parsed.empty())
            return false;
        cues = std::move(parsed);
        return true;
    }
    float duration() const {
        return cues.empty() ? 0.f : cues.back().end;
    }
    // Возвращаем запись к началу, чтобы повторное включение начиналось с первой реплики.
    void restart() {
        elapsed = 0;
        active = !cues.empty();
        ++starts;
    }
    void stop() {
        active = false;
    }
    // Переводим воспроизведение к нужному моменту в пределах длительности записи.
    void seek(float time) {
        elapsed = std::max(0.f, time);
        if (elapsed >= duration())
            active = false;
    }
    // Сдвигаем время на длительность кадра. Достигнув конца записи, прекращаем показ реплик.
    void advance(float dt) {
        if (active)
            seek(elapsed + std::max(0.f, dt));
    }
    // По текущему времени выбираем реплику. В паузах между репликами текст не выводится.
    std::string subtitle() const {
        if (!active)
            return {};
        for (const auto &cue : cues)
            if (elapsed >= cue.start && elapsed < cue.end)
                return cue.text;
        return {};
    }
};

} 
