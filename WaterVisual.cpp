// Рисование комнат второй главы: фильтрация, ремонтный отсек, насосная и эффекты воды.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <SFML/OpenGL.hpp>
#include <cmath>
namespace ooc {
namespace {
constexpr float pi = 3.14159265359f;
const sf::Color paper(237, 232, 218), dim(151, 164, 163), teal(102, 193, 177), red(204, 64, 55),
    gold(220, 169, 100);
void bind(const sf::Texture &t) {
    sf::Texture::bind(&t);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
}
void quad(Point3 a, Point3 b, Point3 c, Point3 d) {
    glBegin(GL_QUADS);
    glTexCoord2f(0, 1);
    glVertex3f(a.x, a.y, a.z);
    glTexCoord2f(1, 1);
    glVertex3f(b.x, b.y, b.z);
    glTexCoord2f(1, 0);
    glVertex3f(c.x, c.y, c.z);
    glTexCoord2f(0, 0);
    glVertex3f(d.x, d.y, d.z);
    glEnd();
}
void block(Point3 a, Point3 b, sf::Color c) {
    glColor3f(c.r / 255.f, c.g / 255.f, c.b / 255.f);
    quad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
    glColor3f(c.r / 300.f, c.g / 300.f, c.b / 300.f);
    quad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
    quad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
    quad({a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z});
}
} 
// Собираем изображение комнаты по текущему состоянию оборудования и положению камеры.
void Game::waterScene() {
    if (water.state.room < 2) {
        televisionScreen.clear(sf::Color(6, 20, 20));
        auto label = [&](const std::string &str, float x, float y, unsigned size, sf::Color col) {
            sf::Text t(safeText(str), font, size);
            t.setPosition(x, y);
            t.setFillColor(col);
            televisionScreen.draw(t);
        };
        auto bar = [&](float x, float y, float ww, sf::Color col) {
            sf::RectangleShape r({ww, 4});
            r.setPosition(x, y);
            r.setFillColor(col);
            televisionScreen.draw(r);
        };
        bool filter = water.state.room == 0;
        label(filter ? "ФИЛЬТРАЦИЯ / СЕКТОР 02" : "ГЛАВНЫЙ КЛАПАН / СЕКТОР 02", 30, 25, 22, teal);
        bar(30, 72, 580, sf::Color(70, 106, 97));
        label(filter ? (water.state.filterReady() ? "ФИЛЬТР: В НОРМЕ" : "ФИЛЬТР: ОБСЛУЖИВАНИЕ")
                     : (water.state.installed ? "КАРТРИДЖ: НА СВЯЗИ" : "КАРТРИДЖ: НЕТ ОТВЕТА"),
              30, 105, 25, paper);
        label(filter ? "РЕЗЕРВУАР: ЗАПОЛНЕН" : "ПРИВОД: АВАРИЙНАЯ БЛОКИРОВКА", 30, 170, 21, dim);
        label(filter ? "КЛАПАН: НЕТ ОТВЕТА" : "СЕРВИСНЫЙ ДОСТУП", 30, 225, 24, gold);
        for (int i = 0; i < 5; ++i)
            bar(30, 300 + i * 12.f, 300 + float((i * 67) % 280), sf::Color(26, 77, 66));
        for (int y = 0; y < 400; y += 4) {
            sf::RectangleShape line({640, 1});
            line.setPosition(0, float(y));
            line.setFillColor(sf::Color(0, 0, 0, 60));
            televisionScreen.draw(line);
        }
        televisionScreen.display();
    }
    canvas.setActive(true);
    glViewport(0, 0, 1280, 800);
    glClearColor(.025f, .04f, .045f, 1);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LEQUAL);
    glDisable(GL_CULL_FACE);
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    double nearClip = .08, top = nearClip * std::tan(54. * pi / 360.);
    glFrustum(-top * 1.6, top * 1.6, -top, top, nearClip, 40);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glRotatef(-camera.pitch * 180 / pi, 1, 0, 0);
    glRotatef(camera.yaw * 180 / pi, 0, 1, 0);
    float bob = walking ? std::sin(walkPhase * 2) * .018f : 0;
    glTranslatef(-camera.x, -camera.y - bob, -camera.z);
    roomExposure = .88f;
    roomArchitecture();
    bind(water.rooms[water.state.room]);
    glColor3f(.94f, .97f, .97f);
    quad({-6, 0, 0}, {6, 0, 0}, {6, 4.5f, 0}, {-6, 4.5f, 0});
    glDisable(GL_TEXTURE_2D);
    // Привязываем световой индикатор к точке в комнате, чтобы при повороте камеры он оставался на приборе.
    auto led = [&](Point3 p, float rr, float gg, float bb, float strength) {
        glColor4f(rr, gg, bb, strength);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(p.x, p.y, p.z);
        for (int i = 0; i <= 24; ++i) {
            float a = i * pi / 12;
            glVertex3f(p.x + std::cos(a) * .065f, p.y + std::sin(a) * .065f, p.z);
        }
        glEnd();
    };
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    float pulse = .22f + .78f * std::pow(.5f + .5f * std::sin(water.clock * 2.9f), 2.f);
    auto &w = water.state;
    if (w.room == 0) {
        block({-.75f, 2.27f, .025f}, {.2f, 2.99f, .14f}, sf::Color(54, 64, 65));
        glEnable(GL_TEXTURE_2D);
        bind(televisionBezel);
        glColor4f(.77f, .8f, .8f, 1);
        quad({-.75f, 2.27f, .15f}, {.2f, 2.27f, .15f}, {.2f, 2.99f, .15f}, {-.75f, 2.99f, .15f});
        bind(televisionScreen.getTexture());
        glColor4f(.82f, .95f, .89f, 1);
        quad({-.67f, 2.38f, .17f}, {.02f, 2.38f, .17f}, {.02f, 2.89f, .17f}, {-.67f, 2.89f, .17f});
        glDisable(GL_TEXTURE_2D);
        if (w.note && w.archive)
            led({-4.8f, 3.05f, .08f}, .65f, .9f, .76f, pulse);
        if (w.filterReady() && !w.diagnosed)
            led({-.3f, 2.65f, .08f}, .2f, .9f, .7f, pulse);
        if (!w.filterReady()) {
            glColor4f(.18f, .30f, .21f, .09f);
            quad({-1.93f, 1.2f, .04f}, {-1.f, 1.2f, .04f}, {-1.f, 2.7f, .04f},
                 {-1.93f, 2.7f, .04f});
        } else {
            glColor4f(.23f, .64f, .64f, .12f);
            quad({-1.93f, 1.2f, .04f}, {-1.f, 1.2f, .04f}, {-1.f, 2.7f, .04f},
                 {-1.93f, 2.7f, .04f});
        }
    }
    if (w.room == 1) {
        block({-.73f, 1.3f, .025f}, {.23f, 2.08f, .14f}, sf::Color(61, 71, 70));
        glEnable(GL_TEXTURE_2D);
        bind(televisionBezel);
        glColor4f(.77f, .8f, .8f, 1);
        quad({-.73f, 1.3f, .15f}, {.23f, 1.3f, .15f}, {.23f, 2.08f, .15f}, {-.73f, 2.08f, .15f});
        bind(televisionScreen.getTexture());
        glColor4f(.85f, .9f, .85f, 1);
        quad({-.65f, 1.42f, .17f}, {.05f, 1.42f, .17f}, {.05f, 1.97f, .17f}, {-.65f, 1.97f, .17f});
        glDisable(GL_TEXTURE_2D);
        if (!w.attempted)
            led({-4.25f, 1.3f, .1f}, .34f, .9f, .66f, pulse);
        if (w.discovered) {
            led({1.2f, 1.65f, .1f}, .28f, .94f, .71f, pulse);
            if (w.robot.activated())
                led({3.15f, 1.65f, .09f}, .25f, .91f, .72f, pulse);
        }
        if (w.robot.mission() == water::Mission::Return && !w.robot.bypassOn()) {
            float phase = std::fmod(water.clock, 1.4f);
            glBegin(GL_LINES);
            for (int i = 0; i < 10; ++i) {
                float age = phase - i * .018f;
                if (age < 0 || age > .4f)
                    continue;
                float a = i * 2.4f;
                glColor4f(1, .7f, .25f, 1 - age / .4f);
                glVertex3f(-1.4f + std::cos(a) * age * .3f,
                           1.6f + std::sin(a) * age * .3f - age * age, .12f);
                glVertex3f(-1.4f + std::cos(a) * age * .3f + .02f,
                           1.6f + std::sin(a) * age * .3f - age * age + .02f, .12f);
            }
            glEnd();
        }
    }
    if (w.room == 2) {
        block({-3.75f, .75f, .22f}, {-2.85f, 1.03f, .95f}, sf::Color(42, 53, 56));
        glEnable(GL_TEXTURE_2D);
        bind(water.noteSurface.getTexture());
        glColor4f(.92f, .90f, .83f, 1);
        glBegin(GL_QUADS);
        glTexCoord2f(0, 0);
        glVertex3f(-3.82f, 1.04f, .97f);
        glTexCoord2f(1, 0);
        glVertex3f(-2.71f, 1.04f, .97f);
        glTexCoord2f(1, 1);
        glVertex3f(-2.71f, 1.64f, .22f);
        glTexCoord2f(0, 1);
        glVertex3f(-3.82f, 1.64f, .22f);
        glEnd();
        glDisable(GL_TEXTURE_2D);
        if (w.routed() && !w.waterOn)
            led({2.8f, 2.1f, .08f}, .25f, .92f, .72f, pulse);
        int pumps = w.waterOn ? 3 : 0;
        if (water.pumpRunning && water.pumpApply && water.pumpStep > 0) {
            pumps = 0;
            for (bool on : water.pumpResult.steps[water.pumpStep - 1].pumps)
                if (on)
                    ++pumps;
        }
        for (int i = 0; i < 3; ++i)
            if (i < pumps) {
                led({-5.19f + i * 1.43f, 1.53f, .08f}, .25f, .9f, .7f, 1);
                glColor4f(.35f, .76f, .7f, .2f);

}
        if (w.waterOn) {
            for (int i = 0; i < 24; ++i) {
                float yy = 1.1f + std::fmod(i * .07f + water.clock * .2f, 1.9f);
                glColor4f(.40f, .79f, .8f, .16f);
                quad({-.7f, yy, .06f}, {.5f, yy, .06f}, {.5f, yy + .015f, .06f},
                     {-.7f, yy + .015f, .06f});
            }
            led({4.95f, 2.6f, .08f}, .3f, .94f, .68f, pulse);
        }
    }
    glDisable(GL_BLEND);
    if (w.room == 1 && !w.following &&
        (water.chatting || water.departure > 0 || (!w.toolRemoved && w.discovered) ||
         w.robot.mission() == water::Mission::AtDock ||
         w.robot.mission() == water::Mission::Delivered)) {
        glEnable(GL_TEXTURE_2D);
        bind(water.robot);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        float progress = water.departure > 0 ? 1 - water.departure / 4.f : 0;
        float px = 1.2f - progress * 5.4f;
        float opacity = water.departure > 0 ? std::min(1.f, water.departure / .5f) : 1.f;
        glColor4f(1, 1, 1, opacity);
        quad({px - .78f, .07f, .78f}, {px + .78f, .07f, .78f}, {px + .78f, 1.16f, .78f},
             {px - .78f, 1.16f, .78f});
        glDisable(GL_BLEND);
    }
    // Пока робот под коробкой, небольшое смещение выдаёт его присутствие. После освобождения меняем положение коробки.
    if (w.room == 1 && (!w.toolRemoved || water.boxLift > 0)) {
        glEnable(GL_TEXTURE_2D);
        bind(water.crate);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        float progress = w.toolRemoved ? 1 - water.boxLift / 1.2f : 0;
        float idle = (!w.toolRemoved && w.discovered) ? std::sin(water.clock * 8.5f) * .035f : 0.f;
        float px = 1.2f + progress * 2.2f + idle,
              yy = .09f + std::sin(progress * 3.14159f) * .35f + std::abs(idle) * .38f;
        glColor4f(1, 1, 1, 1 - progress);
        quad({px - 1.03f, yy, .95f}, {px + 1.03f, yy, .95f}, {px + 1.03f, yy + 1.4f, .95f},
             {px - 1.03f, yy + 1.4f, .95f});
        glDisable(GL_BLEND);
    }
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    int hint = waterHintTarget();
    if (hint >= 0) {
        auto p = waterPoint(hint);
        p.z = hint == 16 || hint == 27 || hint == 35 ? p.z - .08f : p.z + .13f;
        if (hint == 21) {
            p.x = 1.9f;
            p.y = .44f;
            p.z = 1.04f;
        }
        float brightness = .3f + .7f * std::pow(.5f + .5f * std::sin(water.clock * 3.2f), 2.f);
        float radius = hint == 10 ? .23f : .19f;
        led({p.x + .14f, p.y + .10f, p.z}, 1.f, .67f, .27f, brightness);
        for (int ring = 0; ring < 9; ++ring) {
            float r = radius + ring * .032f;
            glColor4f(1, .65f, .28f, brightness * .075f);
            quad({p.x - r, p.y - r, p.z - .008f}, {p.x + r, p.y - r, p.z - .008f},
                 {p.x + r, p.y + r, p.z - .008f}, {p.x - r, p.y + r, p.z - .008f});
        }
        if (hint == 10) {
            glColor4f(1, .81f, .51f, .32f * brightness);
            quad({-5.1f, 1.22f, .23f}, {-4.5f, 1.22f, .23f}, {-4.5f, 1.27f, .23f},
                 {-5.1f, 1.27f, .23f});
        }
    }
    if (w.room == 1 && !w.installed) {
        float phase = std::fmod(water.clock, 1.05f);
        glLineWidth(2.4f);
        glBegin(GL_LINES);
        for (int i = 0; i < 54; ++i) {
            float age = phase - i * .009f;
            if (age < 0 || age > .72f)
                continue;
            float a = i * 2.39996f, speed = .65f + (i % 7) * .11f;
            glColor4f(1, .58f + (i % 3) * .1f, .12f, 1 - age / .72f);
            float x = -.23f + std::cos(a) * age * speed,
                  y = 1.72f + std::sin(a) * age * speed - age * age * .8f;
            glVertex3f(x, y, .28f + age * .14f);
            glVertex3f(x - std::cos(a) * .095f, y - std::sin(a) * .095f, .28f + age * .14f);
        }
        glEnd();
        glLineWidth(1);
    }
    bool steam = w.room == 0 && !w.filterReady() && !w.isolated,
         smoke = w.room == 1 && !w.installed;
    // Смещаем частицы относительно источника пара или дыма по мере движения воздуха.
    if (steam || smoke) {
        float baseX = steam ? -.72f : -.23f, baseY = steam ? 2.12f : 1.75f;
        for (int cloud = 0; cloud < 13; ++cloud) {
            float age = std::fmod(water.clock * .72f + cloud * .23f, 2.8f),
                  cx = baseX + std::sin(age * 1.7f + cloud) * (.05f + age * .10f),
                  cy = baseY + age * .58f, r = .08f + age * .095f,
                  alpha = (1 - age / 2.8f) * (steam ? .19f : .28f);
            for (int lobe = 0; lobe < 3; ++lobe) {
                float xx = cx + std::sin(lobe * 2.1f + age) * r * .5f, yy = cy + lobe * r * .22f;
                glBegin(GL_TRIANGLE_FAN);
                glColor4f(steam ? .84f : .48f, steam ? .94f : .51f, steam ? .93f : .56f, alpha);
                glVertex3f(xx, yy, .38f + age * .05f);
                glColor4f(.7f, .75f, .77f, 0);
                for (int k = 0; k <= 20; ++k) {
                    float a = k * 6.2831853f / 20;
                    glVertex3f(xx + std::cos(a) * r, yy + std::sin(a) * r, .38f + age * .05f);
                }
                glEnd();
            }
        }
    }
    glDisable(GL_BLEND);
    // После ремонта координаты спутника обновляются относительно героя.
    if (w.following) {
        glEnable(GL_TEXTURE_2D);
        bind(water.robot);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(1, 1, 1, 1);
        Point3 p = water.follower;
        float sx = std::cos(camera.yaw) * .64f, sz = std::sin(camera.yaw) * .64f;
        quad({p.x - sx, .03f, p.z - sz}, {p.x + sx, .03f, p.z + sz}, {p.x + sx, .95f, p.z + sz},
             {p.x - sx, .95f, p.z - sz});
        glDisable(GL_BLEND);
    }
    glDisable(GL_DEPTH_TEST);
    sf::Texture::bind(nullptr);
    canvas.resetGLStates();
    gradient(0, 0, 1280, 135, sf::Color(0, 0, 0, 85), sf::Color::Transparent);
    gradient(0, 660, 1280, 140, sf::Color::Transparent, sf::Color(0, 0, 0, 95));
    if (water.moveFade > 0)
        box(0, 0, 1280, 800,
            sf::Color(0, 0, 0, sf::Uint8(std::min(1.f, water.moveFade / 1.2f) * 220)));
}
// По времени от начала финала выбираем стадию анимации и момент появления итогового экрана.
void Game::waterFinale() {
    float t = water.ending;
    auto ease = [](float v) {
        v = std::clamp(v, 0.f, 1.f);
        return v * v * (3 - 2 * v);
    };
    int phase = waterFinalePhase();
    // Начало финала отведено подходу к лифту. Камера плавно переходит из положения игрока в кабину.
    if (phase == 0) {
        float approach = ease(t / 2.5f);
        camera.x = water.liftFrom.x + (4.95f - water.liftFrom.x) * approach;
        camera.z = water.liftFrom.z + (1.25f - water.liftFrom.z) * approach;
        camera.y = 1.75f;
        camera.aimAt({4.95f, 1.8f, 0});
        water.follower = {camera.x - .78f, .1f, std::max(.35f, camera.z - .9f)};
        waterScene();
        rounded(35, 36, 508, 50, 4, sf::Color(0, 0, 0, 150));
        text("ЛИФТ / R-02 ВХОДИТ СЛЕДОМ", 53, 52, 15, paper);
        if (t > 2.25f)
            box(0, 0, 1280, 800, sf::Color(0, 0, 0, sf::Uint8(ease((t - 2.25f) / .75f) * 255)));
    } else if (phase == 1) {
        imageAsset(water.liftOpen, 0, 0, 1280, 800);
        float closing = ease((t - 3.7f) / 1.9f);
        auto dims = water.liftClosed.getSize();
        float seam = .414f;
        auto section = [&](float a, float b) {
            if (b <= a)
                return;
            sf::IntRect source(int(a * dims.x), 0, int((b - a) * dims.x), int(dims.y));
            sf::Sprite sprite(water.liftClosed, source);
            sprite.setPosition(a * 1280, 0);
            sprite.setScale(1280.f / dims.x, 800.f / dims.y);
            canvas.draw(sprite);
        };
        section(0, seam * closing);
        section(1 - (1 - seam) * closing, 1);
        imageAsset(water.robot, 889, 530, 268, 181);
        rounded(35, 36, 550, 50, 4, sf::Color(0, 0, 0, 155));
        text(closing < .98f ? "ДВЕРИ ЛИФТА ЗАКРЫВАЮТСЯ" : "R-02 РЯДОМ / ДВЕРИ ЗАКРЫТЫ", 53, 52, 15,
             paper);
        if (t < 3.3f)
            box(0, 0, 1280, 800, sf::Color(0, 0, 0, sf::Uint8((1 - ease((t - 3) / .3f)) * 255)));
        if (t > 5.7f)
            box(0, 0, 1280, 800, sf::Color(0, 0, 0, sf::Uint8(ease((t - 5.7f) / .3f) * 255)));
    } else if (phase == 2) {
        imageAsset(water.pipeDry, 0, 0, 1280, 800);
        float flow = ease((t - 6.6f) / 5.5f);
        auto dims = water.pipeFull.getSize();
        int pixels = int(dims.x * flow);
        if (pixels > 0) {
            sf::Sprite filled(water.pipeFull, sf::IntRect(0, 0, pixels, int(dims.y)));
            filled.setScale(1280.f / dims.x, 800.f / dims.y);
            canvas.draw(filled);
        }
        const float glass[][4] = {{200, 292, 255, 168}, {610, 304, 192, 145}, {997, 321, 172, 139}};
        for (const auto &g : glass)
            for (int i = 0; i < 12; ++i) {
                float x = g[0] + std::fmod((t - 6) * 65 + i * 29.f, g[2]),
                      y = g[1] + g[3] * .5f + std::sin(t * 2.6f + i * 1.9f) * g[3] * .20f;
                if (x < 1280 * flow)
                    circle(x, y, 1.3f + float(i % 3) * .6f, sf::Color(169, 229, 233, 100));
            }
        gradient(0, 0, 1280, 180, sf::Color(0, 0, 0, 155), sf::Color::Transparent);
        text("ГОРОДСКАЯ МАГИСТРАЛЬ / ЧИСТАЯ ВОДА", 38, 39, 14, paper);
        text(flow < .97f ? "ПОТОК ДОХОДИТ ДО ЖИЛЫХ КВАРТАЛОВ" : "ПОДАЧА ВОДЫ ВОССТАНОВЛЕНА", 38, 75,
             19, teal);
        if (t < 6.35f)
            box(0, 0, 1280, 800, sf::Color(0, 0, 0, sf::Uint8((1 - ease((t - 6) / .35f)) * 255)));
        if (t > 12.4f)
            box(0, 0, 1280, 800, sf::Color(0, 0, 0, sf::Uint8(ease((t - 12.4f) / .6f) * 255)));

} else {
        box(0, 0, 1280, 800, sf::Color(3, 3, 5));
        centered("ГЛАВА 02 ПРОЙДЕНА", 170, 18, red);
        centered("ЧИСТЫЙ ПОТОК", 230, 64, paper);
        centered("В городе снова есть вода.", 323, 21, teal);
        line({500, 394}, {780, 394}, sf::Color(101, 54, 47), 1);
        centered("ДАЛЕЕ — ГЛАВА 03", 445, 15, red);
        centered("БИОСФЕРА", 484, 43, paper);
        centered("За закрытыми дверями лифта ждёт сектор «Биосфера».", 552, 18, dim);
        if (button(80, 702, 410, 44, "Повторить вторую главу"))
            startWater();
        if (button(715, 702, 485, 44, "Дальше · Глава 3")) {
            saveWater();
            startBio();
        }
    }
    // До итогового экрана показываем движение воды по участкам трубопровода.
    if (phase < 3) {
        box(0, 760, 1280, 40, sf::Color(0, 0, 0, 170));
        text("ПРОБЕЛ — ПРОПУСТИТЬ АНИМАЦИЮ", 953, 773, 10, dim);
    }
}

} 
