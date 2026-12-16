// Отображение и управление от первого лица в первой главе: камера, предметы комнаты, подсветки и панели.
#if defined(_MSC_VER)
#pragma execution_character_set("utf-8")
#endif
#include "Game.hpp"
#include <SFML/OpenGL.hpp>
#include <cmath>
#include <sstream>
namespace ooc {
namespace {
constexpr float pi = 3.14159265359f;
const sf::Color white(235, 230, 219), muted(156, 161, 157), red(194, 49, 43), green(100, 194, 162);
void bindArt(const sf::Texture &t) {
    sf::Texture::bind(&t);
    glMatrixMode(GL_TEXTURE);
    glLoadIdentity();
    glMatrixMode(GL_MODELVIEW);
}
void quad(Point3 a, Point3 b, Point3 c, Point3 d, float u0 = 0, float v0 = 0, float u1 = 1,
          float v1 = 1) {
    glBegin(GL_QUADS);
    glTexCoord2f(u0, v1);
    glVertex3f(a.x, a.y, a.z);
    glTexCoord2f(u1, v1);
    glVertex3f(b.x, b.y, b.z);
    glTexCoord2f(u1, v0);
    glVertex3f(c.x, c.y, c.z);
    glTexCoord2f(u0, v0);
    glVertex3f(d.x, d.y, d.z);
    glEnd();
}
void solidBox(Point3 a, Point3 b, sf::Color color) {
    auto shade = [&](float light) {
        glColor3f(color.r / 255.f * light, color.g / 255.f * light, color.b / 255.f * light);
    };
    shade(.85f);
    quad({a.x, a.y, b.z}, {b.x, a.y, b.z}, {b.x, b.y, b.z}, {a.x, b.y, b.z});
    shade(.65f);
    quad({b.x, a.y, a.z}, {a.x, a.y, a.z}, {a.x, b.y, a.z}, {b.x, b.y, a.z});
    shade(.72f);
    quad({a.x, a.y, a.z}, {a.x, a.y, b.z}, {a.x, b.y, b.z}, {a.x, b.y, a.z});
    shade(.9f);
    quad({b.x, a.y, b.z}, {b.x, a.y, a.z}, {b.x, b.y, a.z}, {b.x, b.y, b.z});
    shade(1.f);
    quad({a.x, b.y, b.z}, {b.x, b.y, b.z}, {b.x, b.y, a.z}, {a.x, b.y, a.z});
    shade(.5f);
    quad({a.x, a.y, a.z}, {b.x, a.y, a.z}, {b.x, a.y, b.z}, {a.x, a.y, b.z});
}
void conduit(float x, float y, float z1, float z2, float radius, sf::Color color) {
    for (int i = 0; i < 16; ++i) {
        float a = i * 2 * pi / 16, b = (i + 1) * 2 * pi / 16;
        float shade = .55f + .35f * std::max(0.f, std::sin(a));
        glColor3f(color.r / 255.f * shade, color.g / 255.f * shade, color.b / 255.f * shade);
        quad({x + std::cos(a) * radius, y + std::sin(a) * radius, z1},
             {x + std::cos(a) * radius, y + std::sin(a) * radius, z2},
             {x + std::cos(b) * radius, y + std::sin(b) * radius, z2},
             {x + std::cos(b) * radius, y + std::sin(b) * radius, z1});
    }
}

} 
void Device::draw(Game &) const {
}
void Collectible::draw(Game &) const {
}
// Для каждого типа объекта выбираем точку, на которую нужно навести прицел в трёхмерной комнате.
Point3 Game::targetPoint(const Interactable &o) const {
    if (dynamic_cast<const Readable *>(&o))
        return {-3.6f, 1.1f, .35f};
    if (const auto *d = dynamic_cast<const Device *>(&o)) {
        if (d->kind == 7)
            return {-3.6f, 3.05f, .4f};
        if (d->kind == 3)
            return {4.95f, 1.65f, .1f};
        if (d->kind == 1)
            return {.62f, 1.72f, .08f};
        if (d->kind == 0)
            return {-1.85f, 1.82f, .08f};
        if (d->kind == 2)
            return {state.room == 0 ? 2.15f : state.room == 1 ? 2.82f : 3.72f, 1.48f, .1f};
        if (d->kind == 4)
            return {.08f, 1.9f, .1f};
        if (d->kind == 5)
            return {-4.9f, 1.25f, .1f};
        if (d->kind == 6)
            return {-3.6f, 1.1f, .35f};
    }
    if (const auto *c = dynamic_cast<const Collectible *>(&o); c && c->secret)
        return {-.15f, .22f, .35f};
    return {-4.15f, 1.23f, .15f};
}
Interactable *Game::aimedObject() const {
    Interactable *hit = nullptr;
    float best = 100;
    for (const auto &o : objects) {
        if (const auto *item = dynamic_cast<const Collectible *>(o.get());

item && item->secret && state.hidden)
            continue;
        auto p = targetPoint(*o);
        const auto *d = dynamic_cast<const Device *>(o.get());
        float range = d && d->kind == 7 ? 7.f : 3.5f;
        if (camera.targets(p, range)) {
            float distance = camera.distance(p);
            if (distance < best) {
                best = distance;
                hit = o.get();
            }
        }
    }
    return hit;
}

// Пока применяется программа или меняется комната, повторное взаимодействие могло бы запустить действие дважды.
void Game::useTarget() {
    if (state.stability <= 0 || state.won || transitionTarget >= 0 || applying)
        return;
    if (auto *object = aimedObject())
        object->interact(*this);
}

// Готовим изображение телевизора отдельно от комнаты. Помехи и строки развёртки накладываются на кадр ведущей.
void Game::renderBroadcast() {
    newsPicture.clear(sf::Color(23, 23, 23));
    sf::Sprite presenter(newsAnchor);
    auto size = newsAnchor.getSize();
    float jitter = std::sin(elapsed * 23.f) * .48f;
    presenter.setPosition(-2 + jitter, -1);
    presenter.setScale(260.f / size.x, 163.f / size.y);
    sf::Uint8 brightness = static_cast<sf::Uint8>(225 + 13 * std::sin(elapsed * 5.3f));
    presenter.setColor(sf::Color(brightness, brightness, brightness));
    newsPicture.draw(presenter);
    sf::VertexArray noise(sf::Quads);
    unsigned frame = static_cast<unsigned>(elapsed * 13);
    for (unsigned i = 0; i < 380; ++i) {
        unsigned n = (i * 1664525u + frame * 1013904223u);
        float x = static_cast<float>(n % 256), y = static_cast<float>((n / 257) % 160);
        sf::Uint8 light = static_cast<sf::Uint8>((n >> 12) % 2 ? 230 : 15);
        sf::Color c(light, light, light, static_cast<sf::Uint8>(3 + n % 7));
        noise.append({{x, y}, c});
        noise.append({{x + 1 + n % 3, y}, c});
        noise.append({{x + 1 + n % 3, y + 1}, c});
        noise.append({{x, y + 1}, c});
    }
    newsPicture.draw(noise);
    newsPicture.display();
    televisionScreen.clear(sf::Color(12, 12, 12));
    sf::Sprite feed(newsPicture.getTexture());
    feed.setScale(2.5f, 2.5f);
    televisionScreen.draw(feed);
    auto rect = [&](float x, float y, float w, float h, sf::Color c) {
        sf::RectangleShape r({w, h});
        r.setPosition(x, y);
        r.setFillColor(c);
        televisionScreen.draw(r);
    };
    auto words = [&](const std::string &str, float x, float y, unsigned pointSize, sf::Color c) {
        sf::Text t(safeText(str), font, pointSize);
        t.setPosition(x, y);
        t.setFillColor(c);
        televisionScreen.draw(t);
    };
    rect(0, 354, 640, 46, sf::Color(16, 16, 16, 223));
    words("ЭКСТРЕННЫЙ ВЫПУСК  /  ГОРОДСКАЯ СЛУЖБА", 23, 366, 18, sf::Color(209, 209, 209));
    words("ПРЯМОЙ ЭФИР", 465, 15, 13, sf::Color(215, 215, 215));
    words("РЕЗЕРВ", 23, 17, 11, sf::Color(158, 158, 158));
    for (int y = 0; y < 400; y += 3)
        rect(0, float(y), 640, 1, sf::Color(0, 0, 0, 14));
    float scan = std::fmod(elapsed * 37.f, 440.f) - 30;
    rect(0, scan, 640, 7, sf::Color(225, 225, 225, 15));
    televisionScreen.display();
}
// Во время осмотра предмета скрываем субтитры, чтобы они не перекрывали окно взаимодействия.
void Game::drawNewsSubtitles() {
    if (!subtitlesEnabled || !broadcast.active || !panel.empty())
        return;
    auto subtitle = broadcast.subtitle();
    if (subtitle.empty())
        return;
    rounded(166, 620, 948, 82, 5, sf::Color(0, 0, 0, 120));
    text("ВЕДУЩАЯ · ГОРОДСКИЕ НОВОСТИ", 186, 630, 10, sf::Color(170, 170, 170));
    wrapped(subtitle, 186, 650, 906, 19, sf::Color(244, 244, 239));
    text("E — СМОТРЕТЬ СНАЧАЛА    M — ЗВУК    ESC — ЗАКОНЧИТЬ", 466, 708, 9,
         sf::Color(172, 172, 164));
}
void Game::captureArchitecture(const std::filesystem::path &dir) {
    auto snapshot = [&](const std::string &name) {
        clicked = false;
        scene();
        hud();
        modal();
        canvas.display();
        if (!canvas.getTexture().copyToImage().saveToFile((dir / name).string()))
            throw std::runtime_error("Architecture capture failed");
    };
    for (int room = 0; room < 3; ++room) {
        state = {};
        state.room = room;
        if (room > 0) {
            state.world.opened = true;
            state.world.module = true;
            state.faultyModule = true;
        }
        if (room == 2) {
            state.world.repaired = true;
            state.world.cooling = true;
            state.world.lights = false;
        }
        makeRoom();
        intro = 4;
        panel.clear();
        thoughtTime = 0;
        notificationTime = 0;
        roomExposure = .88f;
        camera.x = -.2f;
        camera.z = 7.1f;
        camera.aimAt({0, 2.f, 0});
        snapshot("modern-room" + std::to_string(room + 1) + "-overview.png");
        camera.x = .8f;
        camera.z = 5.7f;
        camera.aimAt({-6, 2.25f, 3.8f});
        snapshot("modern-room" + std::to_string(room + 1) + "-side.png");
        camera.x = -2.4f;
        camera.z = 2.5f;
        camera.aimAt({1, 2.2f, 8});
        snapshot("modern-room" + std::to_string(room + 1) + "-rear.png");
    }
    state = {};
    makeRoom();
    panel.clear();
    thoughtTime = 0;
    notificationTime = 0;
    roomExposure = .88f;
    camera.x = 4.f;
    camera.z = 6.9f;
    camera.aimAt({-2.4f, 2.f, 0});
    snapshot("modern-room1-corner.png");
    camera.x = -1.8f;
    camera.z = 2.3f;
    camera.aimAt({-3.6f, 3.05f, .4f});
    snapshot("modern-television-depth.png");
    state = {};
    state.room = 1;
    state.faultyModule = true;
    state.world.module = true;
    state.world.opened = true;
    makeRoom();
    panel.clear();
    thoughtTime = 0;
    notificationTime = 0;
    elapsed = .20f;
    camera.x = -.1f;
    camera.z = 5.8f;
    camera.aimAt({.6f, 1.95f, 0});
    snapshot("subtle-room2-sparks.png");
    state.world.repaired = true;
    elapsed = .58f;
    camera.x = 2.82f;
    camera.z = 3.6f;
    camera.aimAt({2.82f, 1.65f, .1f});
    snapshot("subtle-room2-terminal.png");
    state.room = 2;
    state.world.cooling = true;
    state.world.lights = false;
    makeRoom();
    panel.clear();
    thoughtTime = 0;
    notificationTime = 0;
    regulationViewed = true;
    elapsed = .58f;
    camera.x = 3.5f;
    camera.z = 3.8f;
    camera.aimAt({3.5f, 1.65f, .1f});
    snapshot("subtle-room3-terminal.png");
}
// Стыкуем поверхности комнаты с полом и потолком. Накладные детали подчёркивают границы панелей.
void Game::roomArchitecture() {
    glEnable(GL_TEXTURE_2D);
    bindArt(floorTexture);
    glColor3f(.28f, .30f, .33f);
    quad({-6, 0, 8}, {6, 0, 8}, {6, 0, 0}, {-6, 0, 0}, 0, 0, 3, 2);
    bindArt(architecturalWalls[0]);
    glColor3f(roomExposure, roomExposure, roomExposure);
    quad({-6, 0, 8}, {-6, 0, 0}, {-6, 4.5f, 0}, {-6, 4.5f, 8});
    bindArt(architecturalWalls[1]);
    quad({6, 0, 0}, {6, 0, 8}, {6, 4.5f, 8}, {6, 4.5f, 0});
    bindArt(architecturalWalls[2]);
    quad({6, 0, 8}, {-6, 0, 8}, {-6, 4.5f, 8}, {6, 4.5f, 8});
    bindArt(wallTexture);
    glColor3f(.12f, .14f, .16f);
    quad({-6, 4.5f, 0}, {6, 4.5f, 0}, {6, 4.5f, 8}, {-6, 4.5f, 8}, 0, 0, 3, 2);
    glDisable(GL_TEXTURE_2D);
    const bool powered = state.world.module || chapter > 1;
    const sf::Color darkTrim(38, 46, 48), steel(58, 68, 72), redPipe(59, 27, 28);
    const sf::Color base = powered ? sf::Color(42, 75, 77) : sf::Color(69, 55, 43);
    const sf::Color light = powered ? sf::Color(92, 210, 188) : sf::Color(224, 130, 70);
    solidBox({-5.98f, .02f, 7.77f}, {5.98f, .30f, 7.88f}, base);
    for (float x = -4.f; x < 5.f; x += 2.f) {
        solidBox({x, .30f, 7.85f}, {x + .045f, 4.25f, 7.96f}, steel);
        solidBox({x + .08f, 3.91f, 7.84f}, {x + 1.32f, 3.98f, 7.97f}, light);
    }
    for (float z : {1.28f, 3.92f, 6.56f}) {
        solidBox({-4.85f, 4.32f, z}, {4.85f, 4.39f, z + .10f}, steel);
        solidBox({-3.95f, 4.28f, z + .015f}, {-1.25f, 4.31f, z + .085f}, light);
        solidBox({1.25f, 4.28f, z + .015f}, {3.95f, 4.31f, z + .085f}, light);
    }
    for (int side : {-1, 1}) {
        float lo = side < 0 ? -6.f : 5.88f, hi = side < 0 ? -5.88f : 6.f;
        solidBox({lo, 4.30f, 0}, {hi, 4.5f, 8}, darkTrim);
        solidBox({lo, 0, 7.86f}, {hi, 4.4f, 8}, darkTrim);
        for (int pipe = 0; pipe < 2; ++pipe)
            conduit(side * (5.45f + pipe * .20f), 4.29f, .02f, 7.96f, pipe == 0 ? .055f : .035f,
                    pipe == 0 ? steel : redPipe);
    }
    for (float z : {2.6f, 5.25f})
        solidBox({-5.96f, 4.40f, z - .045f}, {5.96f, 4.49f, z + .045f}, darkTrim);
    glEnable(GL_TEXTURE_2D);
}
// Собираем изображение комнаты по текущему состоянию оборудования и положению камеры.
void Game::finalScene() {
    if (finalState.city) {
        finalOverlayScene();
        return;
    }
    canvas.setActive(true);
    glViewport(0, 0, 1280, 800);
    glClearColor(.02f, .025f, .03f, 1);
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
    const float bob = walking ? std::sin(walkPhase * 2) * .018f : 0;
    glTranslatef(-camera.x, -camera.y - bob, -camera.z);
    const float blend = std::clamp(finalState.roomBlend, 0.f, 3.f);
    const int lower = std::min(2, static_cast<int>(blend));
    const float mix = blend - lower;
    auto drawRoom = [&](int index, float alpha) {
        bindArt(finalRooms[index]);
        glColor4f(1, 1, 1, alpha);
        auto surface = [&](int col, int row, Point3 a, Point3 b, Point3 c, Point3 d) {
            quad(a, b, c, d, col * .5f + .001f, row / 3.f + .001f, (col + 1) * .5f - .001f,
                 (row + 1) / 3.f - .001f);
        };
        surface(0, 0, {-6, 0, 0}, {6, 0, 0}, {6, 4.5f, 0}, {-6, 4.5f, 0});
        surface(1, 0, {-6, 0, 8}, {-6, 0, 0}, {-6, 4.5f, 0}, {-6, 4.5f, 8});
        surface(0, 1, {6, 0, 0}, {6, 0, 8}, {6, 4.5f, 8}, {6, 4.5f, 0});
        surface(1, 1, {6, 0, 8}, {-6, 0, 8}, {-6, 4.5f, 8}, {6, 4.5f, 8});
        for (int ix = 0; ix < 3; ++ix)
            for (int iz = 0; iz < 3; ++iz) {
                float x = -6 + ix * 4.f, z = iz * (8.f / 3);
                surface(0, 2, {x, 0, z + 8.f / 3}, {x + 4, 0, z + 8.f / 3}, {x + 4, 0, z},

{x, 0, z});
            }
        for (int ix = 0; ix < 2; ++ix)
            for (int iz = 0; iz < 2; ++iz) {
                float x = -6 + ix * 6.f, z = iz * 4.f;
                surface(1, 2, {x, 4.5f, z}, {x + 6, 4.5f, z}, {x + 6, 4.5f, z + 4},
                        {x, 4.5f, z + 4});
            }
    };
    drawRoom(lower, 1.f);
    if (mix > 0) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        drawRoom(lower + 1, mix);
        glDisable(GL_BLEND);
    }
    glDisable(GL_TEXTURE_2D);
    glShadeModel(GL_SMOOTH);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    const Point3 points[] = {

{-4.5f, 1.5f, .12f}, {-2.6f, 1.5f, .12f}, {2.8f, 1.5f, .12f}, {4.6f, 1.5f, .12f}};
    const sf::Color colors[] = {{245, 205, 65}, {65, 190, 245}, {90, 225, 140}, {185, 110, 245}};
    auto halo = [](Point3 p, float r, sf::Color c, float alpha) {
        glBegin(GL_TRIANGLE_FAN);
        glColor4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, alpha);
        glVertex3f(p.x, p.y, p.z);
        glColor4f(c.r / 255.f, c.g / 255.f, c.b / 255.f, 0);
        for (int n = 0; n <= 40; ++n) {
            float a = n * 2 * pi / 40;
            glVertex3f(p.x + std::cos(a) * r, p.y + std::sin(a) * r * .6f, p.z);
        }
        glEnd();
    };
    for (int i = 0; i < 4; ++i) {
        auto p = points[i];
        auto c = colors[i];
        float q = finalState.charge[i];
        halo(p, .42f, c, .10f + q * .5f + .04f * std::sin(elapsed * 3 + i));
        for (int n = 0; n < 40; ++n) {
            float t = n / 39.f;
            if (t > q)
                break;
            halo({p.x * (1 - t), .15f, .14f}, .075f, c, .3f);
        }
        halo({0, 1.1f + i * .6f, .18f}, .65f, c, q * .25f);
    }
    if (finalState.running)
        halo({0, 2.25f, .2f}, 1.8f, sf::Color(140, 245, 225),
             std::min(.5f, finalState.sequence * .09f));
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    sf::Texture::bind(nullptr);
    canvas.resetGLStates();

}
// Выбираем отрисовку активной главы. Для первой главы отдельно готовим камеру и поверхности помещения.
void Game::scene() {
    if (mainMenu) {
        menuScene();
        return;
    }
    if (chapter == 5) {
        finalScene();
        return;
    }
    if (chapter == 4) {
        networkScene();
        return;
    }
    if (chapter == 3) {
        bioScene();
        return;
    }
    if (chapter == 2) {
        waterScene();
        return;
    }
    const auto &machinery = equipmentWorld();
    if (state.room == 0)
        renderBroadcast();
    canvas.setActive(true);
    glViewport(0, 0, 1280, 800);
    glClearColor(.035f, .04f, .035f, 1);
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
    roomArchitecture();
    const auto &room = backgrounds[state.room];
    bindArt(room);
    glColor3f(roomExposure, roomExposure, roomExposure);
    quad({-6, 0, 0}, {6, 0, 0}, {6, 4.5f, 0}, {-6, 4.5f, 0}, 0, .008f, 1, .735f);
    if (state.room < 2 && doorReveal > 0) {
        float opening = doorReveal * doorReveal * (3 - 2 * doorReveal);
        const float left = 4.05f, right = 5.85f, middle = 4.95f, height = 3.45f;
        auto section = [&](float a, float b, float displacement, float z) {
            quad({a + displacement, .02f, z}, {b + displacement, .02f, z},
                 {b + displacement, height, z}, {a + displacement, height, z}, (a + 6) / 12,
                 .008f + (4.5f - height) / 4.5f * .727f, (b + 6) / 12, .008f + .727f);
        };
        bindArt(openBackgrounds[state.room]);
        glColor3f(1, 1, 1);
        section(left, right, 0, .016f);
        if (opening < .999f) {
            bindArt(backgrounds[state.room]);
            section(left, middle, -opening * .94f, .035f);
            section(middle, right, opening * .94f, .036f);
        }
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDisable(GL_TEXTURE_2D);
        glColor4f(.7f, .17f, .08f, opening * .08f);
        quad({4.1f, .018f, .1f}, {5.8f, .018f, .1f}, {6, .018f, 3.2f}, {2.9f, .018f, 3.2f});
        glEnable(GL_TEXTURE_2D);
        glDisable(GL_BLEND);
    }
    if (state.room == 0) {
        glDisable(GL_TEXTURE_2D);
        solidBox({-4.85f, 2.25f, .035f}, {-2.35f, 3.94f, .375f}, sf::Color(94, 101, 103));
        solidBox({-3.97f, 2.08f, .035f}, {-3.23f, 2.27f, .34f}, sf::Color(40, 52, 58));
        for (int vent = 0; vent < 8; ++vent)
            solidBox({-4.861f, 2.55f + vent * .11f, .11f}, {-4.848f, 2.58f + vent * .11f, .30f},
                     sf::Color(18, 26, 29));
        glEnable(GL_TEXTURE_2D);
        bindArt(televisionBezel);
        glColor3f(.62f, .59f, .58f);
        quad({-4.85f, 2.25f, .38f}, {-2.35f, 2.25f, .38f}, {-2.35f, 3.94f, .38f},
             {-4.85f, 3.94f, .38f});
        sf::Texture::bind(&televisionScreen.getTexture());
        glColor3f(.94f, .96f, 1.f);
        auto screenPoint = [](float u, float v) {
            float nx = 2 * u - 1, ny = 2 * v - 1;
            float inset = .028f * std::pow(std::abs(ny), 8.f);
            return Point3{-4.66f + 1.86f * (inset + u * (1 - 2 * inset)), 2.49f + 1.23f * v,
                          .425f + .085f * (1 - nx * nx) * (1 - ny * ny)};
        };
        for (int row = 0; row < 14; ++row)
            for (int col = 0; col < 22; ++col) {
                float u = float(col) / 22, v = float(row) / 14, u1 = float(col + 1) / 22,
                      v1 = float(row + 1) / 14;
                quad(screenPoint(u, v), screenPoint(u1, v), screenPoint(u1, v1), screenPoint(u, v1),
                     u, 1 - v1, u1, 1 - v);
            }
        glDisable(GL_TEXTURE_2D);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(.73f, .85f, 1.f, .065f);
        quad({-4.43f, 3.18f, .53f}, {-4.28f, 3.18f, .53f}, {-3.64f, 3.64f, .53f},
             {-3.89f, 3.64f, .53f});
        glDisable(GL_BLEND);
        glEnable(GL_TEXTURE_2D);
        bindArt(equipmentAtlas);
        float panelLight = state.world.module ? .66f : .48f;
        glColor3f(panelLight, panelLight * .96f, panelLight * .94f);
        float stateIndex = state.world.module ? 2.f : state.faultyModule ? 1.f : 0.f;
        quad({.03f, 1.05f, .035f}, {1.21f, 1.05f, .035f}, {1.21f, 2.6f, .035f}, {.03f, 2.6f, .035f},

stateIndex / 3.f, 0, (stateIndex + 1) / 3.f, 1);
    }
    if (state.room == 0 && !state.panelCoverRemoved) {
        bindArt(panelCover);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor3f(.72f, .72f, .72f);
        quad({.03f, 1.05f, .055f}, {1.21f, 1.05f, .055f}, {1.21f, 2.6f, .055f},

             {.03f, 2.6f, .055f});
        glDisable(GL_BLEND);
    }
    glDisable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    auto lamp = [&](float x, float y, bool on) {
        if (!on)
            return;
        glColor4f(.34f, .85f, .56f, .8f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(x, y, .083f);
        for (int j = 0; j <= 16; ++j) {
            float a = j * 2 * pi / 16;
            glVertex3f(x + std::cos(a) * .016f, y + std::sin(a) * .016f, .083f);
        }
        glEnd();
    };
    if (state.room == 0) {
        lamp(1.06f, 2.28f, machinery.module);
        lamp(.88f, 2.28f, machinery.sealed);
        lamp(.70f, 2.28f, machinery.pressure == 0 && machinery.module);
    }
    if (state.room == 1) {
        for (int i = 0; i < 4; ++i)
            lamp(-3.05f + i * 1.57f, 2.8f, machinery.active[i]);
    }
    bool sparks = state.room == 0 ? !state.faultyModule && !machinery.module

: state.room == 1 && !machinery.repaired;
    if (sparks) {
        float phase = std::fmod(elapsed, state.room == 1 ? 1.35f : 2.3f);
        float x = state.room == 0 ? .64f : .08f, y = 1.96f;
        glLineWidth(1.6f);
        glBegin(GL_LINES);
        for (int i = 0; i < 18; ++i) {
            float age = phase - i * .012f;
            if (age < 0 || age > .48f)
                continue;
            float angle = i * 2.39996f;
            float speed = .28f + float(i % 5) * .09f;
            float dx = std::cos(angle) * speed * age,
                  dy = std::sin(angle) * speed * age - 1.25f * age * age;
            glColor4f(1, .56f + float(i % 3) * .1f, .16f, (1 - age / .48f) * .95f);
            glVertex3f(x + dx, y + dy, .135f + age * .06f);
            glVertex3f(x + dx - std::cos(angle) * .026f, y + dy + .018f, .135f + age * .06f);
        }
        glEnd();
        glLineWidth(1.f);
    }
    if (terminalHintActive()) {
        for (const auto &object : objects) {
            auto *device = dynamic_cast<Device *>(object.get());
            if (!device || device->kind != 2)
                continue;
            auto p = targetPoint(*object);
            float pulse = std::pow(.5f + .5f * std::sin(elapsed * 2.7f), 3.f);
            float centerX = p.x - (state.room == 2 ? .05f : 0.f),
                  centerY = p.y + (state.room == 1 ? .27f : .01f);
            glColor4f(.35f, .65f, .52f, .025f + pulse * .07f);
            for (int row = 0; row < 3; ++row) {
                float y = centerY + row * .018f;
                quad({centerX - .17f, y, .043f}, {centerX + .17f, y, .043f},
                     {centerX + .17f, y + .003f, .043f}, {centerX - .17f, y + .003f, .043f});
            }
            float ledX = p.x + (state.room == 1 ? .51f : .30f),
                  ledY = p.y + (state.room == 1 ? .24f : -.08f);
            glColor4f(.42f, .78f, .59f, .12f + pulse * .70f);
            glBegin(GL_TRIANGLE_FAN);
            glVertex3f(ledX, ledY, .047f);
            for (int j = 0; j <= 16; ++j) {
                float a = j * 2 * pi / 16;
                glVertex3f(ledX + std::cos(a) * .012f, ledY + std::sin(a) * .012f, .047f);
            }
            glEnd();
        }
    }
    if (state.room == 0 && !state.notebook) {
        const float pulse = .35f + .65f * (.5f + .5f * std::sin(elapsed * 2.4f));
        const Point3 note{-4.15f, 1.23f, .15f};
        glColor4f(.35f, .85f, .72f, .10f + pulse * .34f);
        glBegin(GL_TRIANGLE_FAN);
        glVertex3f(note.x, note.y, .13f);
        for (int j = 0; j <= 24; ++j) {
            float a = j * 2 * pi / 24;
            glVertex3f(note.x + std::cos(a) * .18f, note.y + std::sin(a) * .11f, .13f);
        }
        glEnd();
        glColor4f(.78f, 1.f, .89f, .78f);
        glBegin(GL_LINE_LOOP);
        for (int j = 0; j < 24; ++j) {
            float a = j * 2 * pi / 24;
            glVertex3f(note.x + std::cos(a) * .11f, note.y + std::sin(a) * .07f, .14f);
        }
        glEnd();
    }
    if (state.room == 2) {
        for (int i = 0; i < 3; ++i) {
            const float centers[] = {-3.70f, -.08f, 3.20f};
            float x = centers[i], y = 2.08f;
            lamp(x, 2.78f, machinery.spin[i]);
            if (rotorSpeed[i] > .01f) {
                glColor4f(.24f, .29f, .28f, .46f);
                for (int blade = 0; blade < 6; ++blade) {
                    float a = rotorAngle[i] + blade * 6.2831853f / 6;
                    glBegin(GL_TRIANGLES);
                    glVertex3f(x, y, .04f);
                    glVertex3f(x + std::cos(a) * .53f, y + std::sin(a) * .53f, .04f);
                    glVertex3f(x + std::cos(a + .34f) * .51f, y + std::sin(a + .34f) * .51f, .04f);
                    glEnd();
                }
            }
        }
    }
    glDisable(GL_BLEND);
    glEnable(GL_TEXTURE_2D);
    glDisable(GL_DEPTH_TEST);
    sf::Texture::bind(nullptr);
    canvas.resetGLStates();
    gradient(0, 0, 1280, 135, sf::Color(0, 0, 0, 95), sf::Color::Transparent);
    gradient(0, 660, 1280, 140, sf::Color::Transparent, sf::Color(0, 0, 0, 95));
}
// Рисуем значок в локальных координатах кнопки, чтобы один рисунок можно было масштабировать.
void Game::drawIcon(int type, float x, float y, float size, sf::Color c) {
    auto seg = [&](float a, float b, float d, float e) {
        line({x + a * size, y + b * size}, {x + d * size, y + e * size}, c, 1.8f);
    };
    if (type == 0) {
        rounded(x + size * .17f, y + size * .25f, size * .66f, size * .63f, 3,
                sf::Color::Transparent, c);
        seg(.35f, .25f, .35f, .12f);
        seg(.35f, .12f, .65f, .12f);
        seg(.65f, .12f, .65f, .25f);
        seg(.17f, .52f, .83f, .52f);
        seg(.4f, .65f, .6f, .65f);
    }
    if (type == 1) {
        seg(.5f, .2f, .5f, .87f);
        seg(.5f, .2f, .12f, .12f);
        seg(.12f, .12f, .12f, .78f);
        seg(.12f, .78f, .5f, .87f);
        seg(.5f, .2f, .88f, .12f);
        seg(.88f, .12f, .88f, .78f);
        seg(.88f, .78f, .5f, .87f);
    }
    if (type == 2) {
        // Контур планшета и короткая полоска под экраном.
        rounded(x+2,y,21,26,4,sf::Color::Transparent,c);
        rounded(x+5,y+3,15,16,2,sf::Color::Transparent,c);
        seg(.4f,.9f,.6f,.9f);
    }
    if (type == 3) {
        rounded(x + size * .13f, y + size * .11f, size * .74f, size * .78f, 2,
                sf::Color::Transparent, c);
        seg(.3f, .11f, .3f, .42f);
        seg(.3f, .42f, .69f, .42f);
        seg(.69f, .42f, .69f, .11f);
        seg(.32f, .89f, .32f, .62f);
        seg(.32f, .62f, .69f, .62f);
        seg(.69f, .62f, .69f, .89f);
    }
    if (type == 4) {
        rounded(x + size * .16f, y + size * .17f, size * .68f, size * .66f, 4,

sf::Color::Transparent, c);
        for (int i = 0; i < 4; ++i) {
            float a = .25f + i * .16f;
            seg(a, .05f, a, .17f);
            seg(a, .83f, a, .96f);
            seg(.05f, a, .16f, a);
            seg(.84f, a, .96f, a);
        }
        seg(.38f, .35f, .61f, .35f);
        seg(.61f, .35f, .61f, .62f);
        seg(.61f, .62f, .38f, .62f);
        seg(.38f, .62f, .38f, .35f);
    }
    if (type == 5) {
        seg(.5f, .08f, .08f, .86f);
        seg(.08f, .86f, .92f, .86f);
        seg(.92f, .86f, .5f, .08f);
        seg(.5f, .34f, .5f, .58f);
        circle(x + size * .5f, y + size * .73f, size * .025f, c);
    }
}
// Используем одну область для подсветки и щелчка. Когда мышь управляет камерой, кнопка не реагирует.
bool Game::iconButton(int type, float x, float y, const std::string &key, const std::string &help) {
    bool hover = sf::FloatRect(x, y, 51, 54).contains(mouse) && !mouseCaptured;
    if (hover)
        glow(x + 25, y + 25, 34, sf::Color(92, 204, 190, 36));
    rounded(x, y + 2, 51, 54, 10, sf::Color(0, 0, 0, 115));
    rounded(x, y, 51, 54, 10, hover ? sf::Color(27, 66, 69, 238) : sf::Color(10, 25, 30, 228),
            hover ? sf::Color(143, 233, 218) : sf::Color(75, 132, 130));
    drawIcon(type, x + 13, y + 7, 25, hover ? sf::Color(225, 249, 242) : white);
    text(key, x + 19, y + 37, 9, hover ? white : muted);
    if (hover)
        tooltip = help;
    return hover && clicked;
}
bool Game::terminalHintActive() const {
    if (state.won || state.stability <= 0 || applying)
        return false;
    if (state.room == 1)
        return state.world.repaired && !state.world.cooling;
    if (state.room == 2)
        return regulationViewed && !state.world.connected;
    return false;
}
// Выбираем интерфейс текущей главы. Общие элементы доступны до перехода к отрисовке конкретной комнаты.
void Game::hud() {
    if (mainMenu) {
        menuHud();
        return;
    }
    drawGuidance();
    if (!chapterPause && intro > 3.4f) {
        if (panel.empty() && atlasReady() && iconButton(2,1131,718,"T","Атлас"))
            toggleAtlas();
        // Анимацию подключения рисуем поверх катсцены в конце кадра.
    }
    if (chapter == 5) {
        finalHud();
        return;
    }
    if (chapter == 4) {
        networkHud();
        return;
    }
    if (chapter == 3) {
        bioHud();
        return;
    }
    if (chapter == 2) {
        waterHud();
        return;
    }
    if (state.won)
        return;
    text("ГЛАВА 01", 33, 25, 10, sf::Color(195, 69, 58));
    text("ПЕРВЫЙ ИМПУЛЬС", 32, 43, 19, white);

const char *place[] = {"ВХОДНОЙ ШЛЮЗ", "РАСПРЕДЕЛИТЕЛЬНЫЙ УЗЕЛ", "ГЕНЕРАТОРНЫЙ ЗАЛ"};
    text(place[state.room], 34, 72, 10, muted);
    rounded(1041, 25, 206, 58, 5, sf::Color(13, 19, 20, 210), sf::Color(104, 98, 78));
    text("СТАБИЛЬНОСТЬ", 1056, 37, 10, white);
    text(std::to_string(state.stability) + "%", 1183, 34, 16, state.stability > 40 ? white : red);
    box(1057, 65, 174, 2, sf::Color(74, 70, 56));
    box(1057, 65, 1.74f * state.stability, 2, state.stability > 40 ? green : red);
    if (panel.empty()) {
        for (const auto &object : objects) {
            const auto *item = dynamic_cast<const Collectible *>(object.get());
            if (item && !(item->secret && state.hidden)) drawItemGlow(targetPoint(*object));
        }
        if (false ) {
            std::string goal = !state.notebook        ? "На столе лежат записи техника"
                               : !state.faultyModule  ? "Осмотреть искрящийся щиток и снять крышку"
                               : !state.cabinet       ? "Открыть шкаф резерва по коду из блокнота"
                               : !state.panelClosed() ? "Завершить замену модуля и закрыть щиток"

: !state.world.opened
                                   ? "Запустить программу открытия шлюза на терминале"
                                   : "Пройти в распределительный узел";
            rounded(23, 102, 650, 54, 10, sf::Color(5, 12, 14, 205), sf::Color(194, 49, 43, 185));
            text("ЗАДАЧА", 34, 111, 9, red);
            text(goal, 34, 130, 14, white);
        }
        if (applying) {
            rounded(23, 228, 650, 91, 4, sf::Color(0, 0, 0, 130));
            text("ПРОГРАММА ВЫПОЛНЯЕТСЯ / TAB — ВЕРНУТЬСЯ К КОДУ", 37, 239, 11, green);
            if (step > 0 && step <= simulation.steps.size())
                wrapped(simulation.steps[step - 1].text, 37, 263, 612, 16, white);
            box(37, 305, 612, 2, sf::Color(48, 58, 54));
            box(37, 305,
                simulation.steps.empty() ? 0 : 612.f * float(step) / float(simulation.steps.size()),
                2, green);
        }
        auto *hit = aimedObject();
        circle(640, 400, 2, hit ? white : sf::Color(225, 227, 217, 160));
        if (hit) {
            rounded(458, 447, 364, 48, 5, sf::Color(0, 0, 0, 125));
            rounded(469, 457, 26, 26, 3, white);
            text("E", 478, 460, 15, sf::Color(12, 17, 17));
            text(broadcast.active && dynamic_cast<Device *>(hit) &&
                         dynamic_cast<Device *>(hit)->kind == 7

                     ? "Посмотреть новости ещё раз"
                     : hit->name,
                 510, 460, 16, white);
        }
        drawHeroThought();
        if ((thoughtTime <= 0 || !panel.empty()) && !speechActive() && notificationTime > 0 && !broadcast.active) {
            rounded(840, 102, 407, 82, 12, sf::Color(5, 12, 14, 155), sf::Color(76, 117, 112, 120));
            text("СИСТЕМА", 858, 113, 9, green);
            wrapped(notification, 858, 133, 370, 15, white);
        }
        if (cursorFree) {
            text("КУРСОР СВОБОДЕН · TAB — ВЕРНУТЬСЯ К ОСМОТРУ", 438, 600, 11, white);
        }
    }
    drawNewsSubtitles();
    if (!applying && transitionTarget < 0 &&
        iconButton(0, 1007, 718, "I", "Инвентарь — предметы, их состояние и назначение")) {
        panel = panel == "inventory" ? "" : "inventory";
        selectedItem = 0;
        simulating = false;
    }
    if (!applying && transitionTarget < 0 &&
        iconButton(1, 1069, 718, "J", "Журнал — текущая задача и найденные сведения"))
        panel = panel == "journal" ? "" : "journal";
    if (!applying && transitionTarget < 0 &&
        false )
        panel = panel == "controls" ? "" : "controls";
    if (!applying && transitionTarget < 0 &&
        iconButton(3, 1193, 718, "F5", "Сохранить прогресс главы")) {
        autosave(true);
        saveToast = 3;
    }
    text("WASD  ДВИЖЕНИЕ     МЫШЬ  ОСМОТР     E  ДЕЙСТВИЕ     TAB  КУРСОР", 33, 758, 10, muted);
    if (saveToast > 0)
        text("ПРОГРЕСС СОХРАНЁН", 1021, 692, 11, green);
}
void Game::repairKitArt(float x, float y, float w, float h) {
    imageAsset(repairKitTexture, x, y, w, h);
}
// Состояние инвентаря определяет содержимое полок и доступные для щелчка области.
void Game::cabinetContents() {
    frame("ШКАФ РЕЗЕРВА / ОТКРЫТ",
          "Наведите курсор на предмет на полке и нажмите: отдельные кнопки не нужны.");
    imageAsset(cabinetTexture, 73, 175, 1132, 430);
    hgradient(613, 175, 592, 430, sf::Color(10, 16, 17, 35), sf::Color(10, 16, 17, 245));
    // На правой полке стоит планшет в металлическом корпусе с погашенным экраном.
    rounded(787,483,385,16,5,sf::Color(50,53,53),sf::Color(126,122,109));
    if (!state.tabletTaken) {
        const bool over=sf::FloatRect(825,282,308,201).contains(mouse);
        glow(980,392,169,sf::Color(255,191,100,over?85:35));
        rounded(821,286,316,201,15,sf::Color(0,0,0,165));
        rounded(825,282,308,201,14,sf::Color(54,58,60),over?green:sf::Color(183,167,137));
        rounded(832,289,294,186,11,sf::Color(13,17,20));
        rounded(843,301,272,148,6,sf::Color(25,34,40),sf::Color(74,83,86));
        hgradient(844,305,270,140,sf::Color(151,186,195,32),sf::Color::Transparent);
        line({853,306},{1100,306},sf::Color(184,213,225,65));
        for (float x:{837.f,1121.f}) for(float y:{294.f,470.f}) circle(x,y,2,muted);
        text("А Т Л А С",945,453,12,white);
        circle(1095,461,3,sf::Color(247,153,69));
        if (over && clicked) {
            state.tabletTaken=true;
            checkpoint();
            panel.clear();
            clicked=false;
            think("Планшет техника? Здесь должны отображаться все системы комплекса. Но пока он не реагирует…");
            return;
        }
    }
    bool spare = !state.carrying && !state.world.module;
    if (!spare)
        rounded(242, 280, 417, 206, 6, sf::Color(9, 14, 15, 125));
    if (!state.cabinetRepairTaken)
        repairKitArt(526, 427, 238, 161);
    sf::FloatRect spareBounds(242, 280, 417, 206);
    if (spare && spareBounds.contains(mouse)) {
        rounded(spareBounds.left, spareBounds.top, spareBounds.width, spareBounds.height, 8,
                sf::Color(87, 206, 185, 35), green);
        tooltip = "Запасной модуль. Нажмите, чтобы взять.";
        if (clicked)
            takeCabinetItem(false);
    }
    sf::FloatRect repairBounds(526, 427, 238, 161);
    if (!state.cabinetRepairTaken && repairBounds.contains(mouse)) {
        rounded(repairBounds.left, repairBounds.top, repairBounds.width, repairBounds.height, 8,
                sf::Color(87, 206, 185, 35), green);
        tooltip = "Ремонтный модуль: +20% стабильности. Нажмите, чтобы взять.";
        if (clicked)
            takeCabinetItem(true);
    }

}
// Заново собираем список из имеющихся предметов, чтобы после использования детали не осталась лишняя карточка.
void Game::inventoryPanel() {
    frame("ИНВЕНТАРЬ", "Выберите предмет. Ремонтный модуль восстанавливает 20% стабильности.");
    struct Item {
        std::string name, tag, description;
        int type;
    };
    std::vector<Item> items;
    if (state.faultyModule)
        items.push_back(
            {"Неисправный модуль", "ИЗВЛЕЧЁН ИЗ ЩИТКА",
             "Сгоревший блок питания. Контакты щитка целы; повторная установка этого блока невозможна.",

0});
    if (state.carrying)
        items.push_back(
            {"Запасной модуль", "ИСПРАВЕН / ГОТОВ К УСТАНОВКЕ",

"Исправный резервный блок. Подойдите к щитку, выньте старый модуль и поставьте этот в освободившийся разъём.",
             1});
    if (state.hasRepairKit)
        items.push_back(
            {"Ремонтный модуль", "ВОССТАНОВЛЕНИЕ СТАБИЛЬНОСТИ +20%",
             "Ремонтный комплект из шкафа техника. Восстанавливает 20% стабильности, максимум до 100%. Используется один раз. При полной стабильности не расходуется.",
             2});
    if (items.empty()) {
        drawIcon(0, 208, 292, 104, muted);
        text("ПОКА ПУСТО", 377, 309, 28, white);
        wrapped("В шкафу резерва хранятся запасной модуль питания и ремонтный модуль.", 379, 368,
                618, 20, muted);
        return;
    }
    selectedItem = std::clamp(selectedItem, 0, static_cast<int>(items.size()) - 1);
    for (int i = 0; i < static_cast<int>(items.size()); ++i) {
        float y = 206 + i * 130.f;
        bool hover = sf::FloatRect(79, y, 413, 111).contains(mouse);
        const auto &item = items[i];
        rounded(79, y, 413, 111, 7,
                i == selectedItem ? sf::Color(48, 53, 46) : sf::Color(22, 31, 33),
                i == selectedItem ? white : sf::Color(61, 75, 73));
        if (item.type == 2)
            repairKitArt(91, y + 11, 77, 82);
        else
            moduleArt(item.type == 0 ? 0 : 2, 94, y + 10, 66, 90);
        text(item.name, 175, y + 22, 18, white);
        text("×1", 442, y + 22, 16, white);
        text(item.type == 0   ? "Не работает"
             : item.type == 2 ? "+20% стабильности"
                              : "Исправен",
             175, y + 61, 13, item.type == 0 ? red : green);
        if (hover && clicked)
            selectedItem = i;
    }
    const auto item = items[selectedItem];
    rounded(518, 192, 674, 415, 7, sf::Color(9, 18, 20), sf::Color(52, 70, 69));
    if (item.type == 2)
        repairKitArt(540, 217, 122, 112);
    else
        moduleArt(item.type == 0 ? 0 : 2, 551, 209, 105, 126);
    text(item.tag, 675, 237, 10, item.type == 0 ? sf::Color(226, 123, 99) : green);
    text(item.name, 674, 263, 23, white);
    line({550, 346}, {1162, 346}, sf::Color(63, 78, 75));
    wrapped(item.description, 553, 378, 604, 20, white);
    if (item.type == 2) {
        text("Стабильность: " + std::to_string(state.stability) + "%", 553, 556, 14, green);
        if (state.stability < 100 && state.stability > 0) {
            if (button(553, 615, 604, 40, "Использовать ремонтный модуль (+20%)")) {
                if (state.useRepairKit()) {
                    notify("Ремонтный модуль использован. Стабильность +20%.");
                    checkpoint();
                }
            }

        } else
            text("Стабильность полная — модуль сохранён.", 553, 621, 16, muted);
    } else
        text("КОЛИЧЕСТВО: 1", 553, 558, 11, muted);
}
void Game::journalPanel() {
    frame("ЖУРНАЛ ГЛАВЫ", "ПЕРВЫЙ ИМПУЛЬС / восстановление энергоснабжения");
    const char *tasks[] = {"Заменить модуль питания и открыть шлюз",
                           "Восстановить распределение и охлаждение",

"Безопасно запустить турбины и подключить город"};
    for (int i = 0; i < 3; ++i) {
        float y = 202 + i * 71.f;
        circle(108, y + 14, 15,
               i < state.room    ? green
               : i == state.room ? red
                                 : sf::Color(65, 72, 65));
        text(std::to_string(i + 1), 103, y + 4, 14, white);
        text(tasks[i], 144, y, 19, i <= state.room ? white : muted);
    }
    line({90, 425}, {1180, 425}, sf::Color(73, 85, 79));
    text("НАЙДЕННЫЕ СВЕДЕНИЯ", 92, 453, 12, muted);
    wrapped(
        state.tvHeard
            ? "Телевизор: в городе введён режим ЧС. Жителей просят сохранять спокойствие и беречь электричество."
            : "Телевизор в шлюзе передаёт экстренное сообщение. Можно подойти и посмотреть выпуск.",
        92, 486, 1060, 18, white);
    wrapped(
        state.notebook
            ? "Записи техника найдены. В них указаны код шкафа и порядок продувки. Блокнот остаётся на столе — его можно перечитать."

            : "На рабочем столе остались записи техника. Возможно, в них есть сведения о резервном питании.",
        92, 560, 1060, 18, white);
    if (hasSave && button(92, 640, 380, 36, "Загрузить сохранение [F9]"))
        resumeSaved();
}
// Вкладка Атласа с найденными документами. Она только читает состояние игры
// и не меняет прогресс, поэтому записи можно просматривать в любое время.
void Game::atlasRecords() {
    frame("НАЙДЕННЫЕ ЗАПИСИ", "АТЛАС / архив материалов экспедиции");
    float y=205.f;
    auto record = [&](const std::string& title, const std::string& body, bool found) {
        rounded(82,y,1110,92,8,found?sf::Color(24,38,43):sf::Color(16,23,27),
                found?sf::Color(92,184,174):sf::Color(55,67,71));
        text(found?"НАЙДЕНО":"НЕТ ДАННЫХ",105,y+16,11,found?green:muted);
        text(title,250,y+14,19,found?white:muted);
        wrapped(found?body:"Запись ещё не обнаружена в комплексе.",250,y+45,850,15,found?white:muted);
        y+=111;
    };
    record("Записи техника", "Код доступа к шкафу и порядок восстановления первого контура.", state.notebook);
    record("Экстренный выпуск", "Городская служба просит сохранять спокойствие и беречь электричество.", state.tvHeard);
    record("Архив водного сектора", "Автоматический клапан периодически закрывается без команды оператора.", chapter>=2 && water.state.archive);
    if (chapter == 2) record("Записка инженера", "Проверить привод главного клапана.", water.state.note);
    if (chapter == 3) record("Биосфера", "Заметки о восстановлении системы очистки воздуха.", bio.state.note);
    if (chapter >= 4) record("Записи связиста", "Материалы приёмной станции.", net.state.note);
    text("Esc — вернуться к карте",92,690,14,muted);
}
void Game::controlsPanel() {
    frame("УПРАВЛЕНИЕ", "ОСМОТР ОТ ПЕРВОГО ЛИЦА / F11 ИЛИ ALT + ENTER — ПОЛНЫЙ ЭКРАН");
    const char *keys[] = {"W A S D", "МЫШЬ", "E / ЛКМ", "I", "J", "TAB / ESC", "F5", "F9"};
    const char *help[] = {"Двигаться по комнате",

                          "Поворачивать взгляд; стрелки — альтернативный осмотр",
                          "Взаимодействовать с предметом под прицелом",
                          "Открыть инвентарь и выбрать предмет",
                          "Открыть журнал задач и найденных сведений",

"TAB — курсор; при пуске — код / оборудование; ESC — закрыть",
                          "Сохранить прогресс главы",
                          "Загрузить последнее сохранение"};
    for (int i = 0; i < 8; ++i) {
        float y = 196 + i * 56.f;
        rounded(94, y, 172, 39, 4, sf::Color(38, 49, 50), sf::Color(80, 93, 85));
        text(keys[i], 109, y + 10, 15, white);
        text(help[i], 301, y + 8, 18, white);
    }
}
void Game::moduleArt(int stateIndex, float x, float y, float w, float h) {
    auto size = equipmentAtlas.getSize();
    int part = static_cast<int>(size.x) / 3;
    sf::Sprite s(equipmentAtlas, sf::IntRect(part * stateIndex, 0, part, static_cast<int>(size.y)));
    s.setPosition(x, y);
    s.setScale(w / part, h / size.y);
    canvas.draw(s);
}
// Стадия разборки определяет доступные детали. Удержание мыши на винте меняет его состояние после задержки.
void Game::fusePanel() {
    frame("ЭЛЕКТРОЩИТОК / РЕЗЕРВНОЕ ПИТАНИЕ",
          state.panelClosed()       ? "ЩИТОК ЗАКРЫТ / РЕЗЕРВНЫЙ КОНТУР В НОРМЕ"
          : state.panelCoverRemoved ? "КРЫШКА СНЯТА / ДОСТУП К МОДУЛЮ ОТКРЫТ"
                                    : "КРЫШКА ДЕРЖИТСЯ НА ЧЕТЫРЁХ ВИНТАХ");
    moduleArt(state.world.module ? 2 : state.faultyModule ? 1 : 0, 103, 190, 470, 458);
    if (coverLift < .999f) {
        sf::Sprite cover(panelCover);
        cover.setPosition(112 + coverLift * 50, 190 + coverLift * 28);
        cover.setScale(452.f / panelCover.getSize().x, 440.f / panelCover.getSize().y);
        cover.setColor(sf::Color(255, 255, 255, static_cast<sf::Uint8>(255 * (1 - coverLift))));
        canvas.draw(cover);
    }
    if (state.panelCoverRemoved) {
        sf::Sprite cover(panelCover);
        cover.setPosition(648, 500);
        cover.setScale(132.f / panelCover.getSize().x, 132.f / panelCover.getSize().y);
        canvas.draw(cover);
        text("СНЯТАЯ КРЫШКА", 795, 514, 13, white);
        wrapped(state.world.module ? "Нажмите на крышку, чтобы вернуть её на щиток."
                                   : "Крышка снята. Сначала замените модуль.",

795, 543, 330, 15, muted);
    }
    text(state.panelClosed()  ? "ПИТАНИЕ ВОССТАНОВЛЕНО"
         : state.faultyModule ? "ТРЕБУЕТСЯ ЗАМЕНА"
                              : "МОДУЛЬ НЕИСПРАВЕН",
         648, 223, 24, state.panelClosed() ? green : white);
    wrapped(
        state.panelClosed()

? "Крышка возвращена и закреплена. Терминал получил питание: можно выполнить программу открытия шлюза из блокнота техника."
        : state.world.module && !state.panelCoverRemoved
            ? "Крышка на месте. Закрутите винты: " +
                  std::to_string(int(std::count(state.panelScrews.begin(), state.panelScrews.end(), true))) + "/4. Нажимайте на каждый винт."
        : !state.allPanelScrewsRemoved()
            ? "Крышка держится на болтах. Нажимайте на каждый винт, чтобы открутить его."
        : !state.panelCoverRemoved

            ? "Все винты сняты. Нажмите на крышку, чтобы снять её и открыть доступ к модулю."
        : !state.faultyModule ? "Крышка снята. Нажмите на неисправный модуль, чтобы извлечь его."
        : !state.world.module
            ? "Разъём свободен. Нажмите на исправный модуль, чтобы поставить его в щиток."
            : "Новый модуль стоит на месте. Верните крышку и закрутите четыре винта.",
        648, 293, 495, 21, white);
    text("РЕЗЕРВНЫЙ КОНТУР", 648, 452, 12, muted);
    text(state.world.module ? "ВКЛЮЧЁН" : "ОТКЛЮЧЁН", 1000, 448, 17,

state.world.module ? green : red);

const std::array<sf::Vector2f, 4> screws{{{145, 223}, {530, 223}, {145, 598}, {530, 598}}};
    for (int i = 0; i < 4; ++i) {
        const bool needsInstallation =
            state.world.module && !state.panelCoverRemoved && !state.panelScrews[i];
        if (!state.panelScrews[i] && !needsInstallation)
            continue;
        auto p = screws[i];
        bool hover = sf::FloatRect(p.x - 18, p.y - 18, 36, 36).contains(mouse);
        screw(p.x, p.y);
        if (hover) {
            circle(p.x, p.y, 19, sf::Color(87, 206, 185, 55));
            tooltip = needsInstallation ? "Нажмите на винт, чтобы закрепить крышку."
                                        : "Нажмите на винт, чтобы открутить его.";
            if (clicked && !state.panelCoverRemoved) {
                state.panelScrews[i] = needsInstallation;
                notify(needsInstallation ? "Винт закреплён." : "Винт снят.");
                checkpoint();
            }
        }
    }
    sf::FloatRect coverBounds(112, 180, 475, 450);
    if (!state.panelCoverRemoved && state.allPanelScrewsRemoved() && coverBounds.contains(mouse)) {
        rounded(112, 180, 475, 450, 12, sf::Color(87, 206, 185, 28), green);
        tooltip = "Снять крышку щитка.";
        if (clicked) {
            state.panelCoverRemoved = true;
            notify("Крышка снята. Теперь можно извлечь модуль.");
            checkpoint();
        }
    }
    if (state.panelCoverRemoved) {
        sf::FloatRect moduleBounds(195, 300, 280, 230);
        if (moduleBounds.contains(mouse)) {
            rounded(moduleBounds.left, moduleBounds.top, moduleBounds.width, moduleBounds.height,
                    10, sf::Color(87, 206, 185, 34), green);
            tooltip = !state.faultyModule   ? "Извлечь неисправный модуль."
                      : !state.world.module ? "Установить запасной модуль."
                                            : "Новый модуль установлен. Верните крышку.";
            if (clicked) {
                if (!state.faultyModule)
                    interact(8);
                else if (!state.world.module)
                    interact(9);
            }
        }
    }
    if (state.world.module && state.panelCoverRemoved) {
        const sf::FloatRect returnCover(648, 500, 250, 132);
        if (returnCover.contains(mouse)) {
            tooltip = "Вернуть крышку на щиток.";
            if (clicked) {
                state.panelCoverRemoved = false;
                notify("Крышка на месте. Закрутите четыре винта.");
                checkpoint();
            }
        }
    }
}

} 
