// Камера от первого лица, передвижение по комнате и проверка наведения на предметы.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#pragma once
#include <algorithm>
#include <SFML/Window/Keyboard.hpp>
#include <cmath>
namespace ooc {
struct Point3 {
    float x = 0, y = 0, z = 0;
};
// Положение камеры задаётся в координатах комнаты. Углы отвечают за поворот и наклон взгляда.
class FirstPersonCamera {
  public:
    float x = -2.9f, z = 5.2f, y = 1.75f, yaw = 0, pitch = 0;
    float sensitivity = 1.f;
    bool invertVertical = false;
    // Горизонтальный поворот свободный. Наклон ограничен, чтобы камера не переворачивалась при движении мыши.
    void look(float dx, float dy) {
        yaw += dx * .0025f * sensitivity;
        const float vertical = (invertVertical ? -dy : dy) * .0025f * sensitivity;
        pitch = std::clamp(pitch - vertical, -.78f, .78f);
    }
    // Поворот стрелками зависит от времени кадра. Направление движения рассчитываем относительно взгляда игрока.
    void move(float forward, float side, float dt) {
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Left))
            yaw -= dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Right))
            yaw += dt;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Up))
            pitch = std::min(.78f, pitch + dt);
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Down))
            pitch = std::max(-.78f, pitch - dt);
        // Нормируем диагональное движение, чтобы одновременное нажатие двух клавиш не ускоряло героя.
        float length = std::sqrt(forward * forward + side * side);
        if (length > 1) {
            forward /= length;
            side /= length;
        }
        x = std::clamp(x + (std::sin(yaw) * forward + std::cos(yaw) * side) * 2.4f * dt, -5.35f,
                       5.35f);
        z = std::clamp(z + (-std::cos(yaw) * forward + std::sin(yaw) * side) * 2.4f * dt, 1.3f,
                       7.2f);
    }
    // Переводим два угла камеры в пространственный вектор взгляда.
    Point3 direction() const {
        return {std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)};
    }
    float distance(Point3 p) const {
        return std::sqrt((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) + (p.z - z) * (p.z - z));
    }
    // Сравниваем направление взгляда с направлением на предмет и учитываем дальность взаимодействия.
    bool targets(Point3 p, float range) const {
        float d = distance(p);
        if (d < .001f || d > range)
            return false;
        auto f = direction();
        return ((p.x - x) * f.x + (p.y - y) * f.y + (p.z - z) * f.z) / d > .977f;
    }
    // По координатам цели вычисляем углы камеры, чтобы направить взгляд в заданную точку.
    void aimAt(Point3 p) {
        float dx = p.x - x, dz = p.z - z;
        float flat = std::sqrt(dx * dx + dz * dz);
        yaw = std::atan2(dx, -dz);
        pitch = std::atan2(p.y - y, flat);
    }
};
} 
