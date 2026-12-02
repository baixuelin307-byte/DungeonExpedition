#ifdef DUNGEON_GUI
#include "Gui.h"

#include <algorithm>
#include <cmath>
#include <deque>
#include <map>
#include <optional>
#include <sstream>
#include <stdexcept>

#include <SFML/Graphics.hpp>

#include "Context.h"

namespace {

constexpr float kW = 1180.f;
constexpr float kH = 720.f;
constexpr float kPanelTop = 580.f;
constexpr float kLogLeft = 848.f;

using sf::Color;
using sf::Vector2f;

const Color kGold(240, 200, 90);
const Color kText(225, 228, 240);
const Color kDim(140, 145, 165);

enum class Align { Left, Center, Right };

struct Button {
    sf::FloatRect rect;
    std::string label;
    bool enabled = true;
};

struct MenuView {
    std::string title;
    std::vector<Button> buttons;
    int hover = -1;
};

struct EndView {
    std::string headline;
    bool victory = false;
};

}

struct GuiInput::Impl {
    sf::RenderWindow win;
    sf::Font font;
    bool fontOk = false;
    const GameContext* ctx = nullptr;

    std::deque<std::string> log;

    struct Fx {
        int lastHp = 0;
        float shown = 0.f;
        float shake = 0.f;
        float lunge = 0.f;
    };
    std::map<const Character*, Fx> fx;
    struct Floater {
        std::string text;
        Vector2f pos;
        Color color;
        float age = 0.f;
    };
    std::vector<Floater> floaters;
    std::map<const Character*, Vector2f> where;
    int generation = -1;

    sf::Clock clock;
    float dt = 0.f;
    float time = 0.f;

    Vector2f org{0, 0};
    float sc = 1.f;
    bool ghost = false;

    Impl()
        : win(sf::VideoMode({static_cast<unsigned>(kW), static_cast<unsigned>(kH)}), "Dungeon Expedition",
              sf::Style::Titlebar | sf::Style::Close) {
        win.setFramerateLimit(60);
        const char* candidates[] = {
#ifdef DUNGEON_ASSET_DIR
            DUNGEON_ASSET_DIR "/DejaVuSans.ttf",
#endif
            "assets/DejaVuSans.ttf",
            "../assets/DejaVuSans.ttf",
            "../../assets/DejaVuSans.ttf",
            "../../../assets/DejaVuSans.ttf",
            "C:/Windows/Fonts/segoeui.ttf",
            "C:/Windows/Fonts/arial.ttf",
            "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
        };
        for (const char* path : candidates) {
            if (font.openFromFile(path)) {
                fontOk = true;
                break;
            }
        }
    }

    Color tint(Color c) const {
        if (!ghost) return c;
        auto g = static_cast<std::uint8_t>((c.r + c.g + c.b) / 3 * 0.55);
        return Color(g, g, g, static_cast<std::uint8_t>(c.a * 0.45));
    }

    void fillRect(float x, float y, float w, float h, Color c, Color outline = Color::Transparent,
                  float ot = 0.f) {
        sf::RectangleShape r({w, h});
        r.setPosition({x, y});
        r.setFillColor(c);
        if (ot > 0.f) {
            r.setOutlineColor(outline);
            r.setOutlineThickness(ot);
        }
        win.draw(r);
    }

    void fillEllipse(float cx, float cy, float rx, float ry, Color c) {
        sf::CircleShape s(1.f, 40);
        s.setOrigin({1.f, 1.f});
        s.setScale({rx, ry});
        s.setPosition({cx, cy});
        s.setFillColor(c);
        win.draw(s);
    }

    void fillPoly(const std::vector<Vector2f>& pts, Color c) {
        sf::ConvexShape p(pts.size());
        for (std::size_t i = 0; i < pts.size(); ++i) p.setPoint(i, pts[i]);
        p.setFillColor(c);
        win.draw(p);
    }

    float text(const std::string& str, float x, float y, unsigned size, Color color = kText,
               Align align = Align::Left, bool bold = false) {
        if (!fontOk || str.empty()) return 0.f;
        sf::Text t(font, str, size);
        t.setFillColor(color);
        if (bold) t.setStyle(sf::Text::Bold);
        float w = t.getLocalBounds().size.x;
        float left = x;
        if (align == Align::Center) left = x - w / 2.f;
        else if (align == Align::Right) left = x - w;
        t.setPosition({left, y});
        win.draw(t);
        return w;
    }

    float textWidth(const std::string& str, unsigned size) {
        if (!fontOk || str.empty()) return 0.f;
        sf::Text t(font, str, size);
        return t.getLocalBounds().size.x;
    }

    std::string fit(std::string str, float maxW, unsigned& size) {
        while (size > 11 && textWidth(str, size) > maxW) --size;
        if (textWidth(str, size) <= maxW) return str;
        while (str.size() > 3 && textWidth(str + "..", size) > maxW) str.pop_back();
        return str + "..";
    }

    std::vector<std::string> wrap(const std::string& str, unsigned size, float maxW) {
        std::vector<std::string> lines;
        std::istringstream words(str);
        std::string word, cur;
        while (words >> word) {
            std::string trial = cur.empty() ? word : cur + " " + word;
            if (textWidth(trial, size) > maxW && !cur.empty()) {
                lines.push_back(cur);
                cur = word;
            } else {
                cur = trial;
            }
        }
        if (!cur.empty()) lines.push_back(cur);
        if (lines.empty()) lines.push_back("");
        return lines;
    }

    Vector2f P(float x, float y) const { return {org.x + x * sc, org.y + y * sc}; }
    void lr(float x, float y, float w, float h, Color c) { fillRect(P(x, y).x, P(x, y).y, w * sc, h * sc, tint(c)); }

    struct Look {
        float w, h;
        Color color;
        const char* letter;
    };

    static Look lookOf(const std::string& kind, bool enraged) {
        if (kind == "Warrior") return {70, 92, Color(62, 105, 200), "W"};
        if (kind == "Mage") return {60, 96, Color(125, 75, 205), "M"};
        if (kind == "Healer") return {60, 92, Color(90, 185, 120), "H"};
        if (kind == "Goblin") return {60, 70, Color(95, 170, 80), "G"};
        if (kind == "Skeleton") return {52, 96, Color(215, 212, 195), "S"};
        if (kind == "Dark Priest") return {70, 100, Color(78, 42, 120), "P"};
        if (kind == "Dragon") return {150, 150, enraged ? Color(225, 70, 35) : Color(180, 45, 50), "D"};
        return {60, 80, Color(150, 150, 150), "?"};
    }

    void drawFigure(const std::string& kind, Vector2f feet, float scale, bool alive, bool enraged, float phase) {
        (void)phase;
        org = feet;
        sc = scale;
        ghost = !alive;
        const Look look = lookOf(kind, enraged);
        fillEllipse(feet.x, feet.y + 2, look.w * 0.65f * scale, 8 * scale, Color(0, 0, 0, alive ? 90 : 50));
        if (enraged && alive) {
            const float pulse = 0.5f + 0.5f * std::sin(time * 6.f);
            fillRect(feet.x - look.w / 2 * scale - 8, feet.y - look.h * scale - 8, look.w * scale + 16,
                     look.h * scale + 16, Color(255, 140, 30, static_cast<std::uint8_t>(60 + 80 * pulse)));
        }
        lr(-look.w / 2, -look.h, look.w, look.h, look.color);

        const float ey = -look.h + look.h * 0.2f;
        const float es = std::max(6.f, look.w * 0.12f);
        lr(-look.w * 0.25f - es / 2, ey, es, es, Color(250, 250, 250));
        lr(look.w * 0.25f - es / 2, ey, es, es, Color(250, 250, 250));
        lr(-look.w * 0.25f, ey + es * 0.3f, es * 0.5f, es * 0.5f, Color(20, 20, 20));
        lr(look.w * 0.25f, ey + es * 0.3f, es * 0.5f, es * 0.5f, Color(20, 20, 20));

        if (alive)
            text(look.letter, feet.x, feet.y - look.h * 0.62f * scale - 14 * scale,
                 static_cast<unsigned>(36 * scale), Color(255, 255, 255, 220), Align::Center, true);
        ghost = false;
    }

    void drawBackground() {
        win.clear(Color(14, 14, 22));
        const float horizon = 262.f;

        fillRect(0, 40, kW, horizon - 40, Color(36, 34, 50));
        for (float y = 40; y < horizon; y += 26.f) {
            fillRect(0, y, kW, 2, Color(24, 22, 36));
            const int row = static_cast<int>((y - 40) / 26.f);
            for (float x = (row % 2 ? 0.f : 40.f); x < kW; x += 80.f) fillRect(x, y, 2, 26, Color(24, 22, 36));
        }

        fillRect(0, horizon, kW, kPanelTop - horizon, Color(58, 46, 40));
        sf::VertexArray lines(sf::PrimitiveType::Lines);
        const Color lc1(40, 31, 28);
        for (int i = -12; i <= 12; ++i) {
            lines.append(sf::Vertex{{kW / 2 + i * 14.f, horizon}, lc1});
            lines.append(sf::Vertex{{kW / 2 + i * 130.f, kPanelTop}, lc1});
        }
        float y = horizon, step = 12.f;
        while (y < kPanelTop) {
            lines.append(sf::Vertex{{0, y}, lc1});
            lines.append(sf::Vertex{{kW, y}, lc1});
            y += step;
            step *= 1.25f;
        }
        win.draw(lines);
        fillRect(0, horizon - 2, kW, 4, Color(20, 18, 28));

        for (float tx : {90.f, 415.f, 750.f, 1090.f}) {
            fillRect(tx - 3, 118, 6, 34, Color(80, 55, 35));
            const float f = std::sin(time * 9.f + tx);
            fillEllipse(tx, 108, 34, 34, Color(255, 150, 40, 28));
            fillEllipse(tx, 108, 20, 20, Color(255, 150, 40, 36));
            fillPoly({{tx - 8, 118}, {tx + 8, 118}, {tx + f * 3, 88.f + f * 2}}, Color(255, 150, 30));
            fillPoly({{tx - 4, 118}, {tx + 4, 118}, {tx, 100}}, Color(255, 225, 120));
        }
    }

    void drawCampfire(Vector2f at) {
        fillEllipse(at.x, at.y + 4, 56, 12, Color(0, 0, 0, 90));
        sc = 1.f;
        for (int i = 0; i < 2; ++i) {
            sf::RectangleShape log({70, 10});
            log.setOrigin({35, 5});
            log.setPosition({at.x, at.y - 4});
            log.setRotation(sf::degrees(i ? 20.f : -20.f));
            log.setFillColor(Color(100, 66, 36));
            win.draw(log);
        }
        const float f = std::sin(time * 11.f);
        fillEllipse(at.x, at.y - 34, 70, 60, Color(255, 140, 30, 30));
        fillPoly({{at.x - 24, at.y - 6}, {at.x + 24, at.y - 6}, {at.x + 6 + f * 5, at.y - 64 - f * 6}, {at.x - 8, at.y - 44}},
                 Color(255, 130, 30));
        fillPoly({{at.x - 12, at.y - 6}, {at.x + 12, at.y - 6}, {at.x, at.y - 42 - f * 4}}, Color(255, 220, 110));
    }

    void drawChest(Vector2f at) {
        fillEllipse(at.x, at.y + 4, 64, 10, Color(0, 0, 0, 90));
        fillRect(at.x - 46, at.y - 40, 92, 40, Color(130, 85, 45), Color(60, 38, 20), 3);
        fillRect(at.x - 46, at.y - 26, 92, 6, Color(235, 190, 70));
        fillPoly({{at.x - 46, at.y - 40}, {at.x + 46, at.y - 40}, {at.x + 38, at.y - 70}, {at.x - 38, at.y - 70}},
                 Color(150, 98, 52));
        fillRect(at.x - 8, at.y - 36, 16, 16, Color(240, 200, 80), Color(90, 60, 20), 2);
        const float s = 0.5f + 0.5f * std::sin(time * 4.f);
        fillEllipse(at.x, at.y - 40, 70, 40, Color(255, 235, 140, static_cast<std::uint8_t>(20 + 25 * s)));
    }

    Color hpColor(float ratio) const {
        if (ratio > 0.55f) return Color(70, 190, 90);
        if (ratio > 0.25f) return Color(225, 180, 50);
        return Color(210, 60, 55);
    }

    void bar(float x, float y, float w, float h, float ratio, Color fill, const std::string& label) {
        ratio = std::clamp(ratio, 0.f, 1.f);
        fillRect(x, y, w, h, Color(12, 12, 18), Color(70, 72, 90), 1);
        if (ratio > 0.f) fillRect(x, y, w * ratio, h, fill);
        text(label, x + w / 2, y - 1, static_cast<unsigned>(h - 2), Color(245, 245, 250), Align::Center);
    }

    void drawPlate(const Character* c, float cx, float y, float w, bool hero) {
        const bool active = ctx && ctx->active == c;
        const float h = hero ? 80.f : 62.f;
        fillRect(cx - w / 2, y, w, h, Color(16, 16, 26, 215),
                 active ? (hero ? kGold : Color(255, 90, 70)) : Color(80, 84, 110), active ? 2.f : 1.f);
        unsigned size = 16;
        std::string name = fit(c->name(), w - 16, size);
        text(name, cx - w / 2 + 8, y + 2, size, c->alive() ? (hero ? Color(150, 200, 255) : Color(255, 170, 150)) : kDim, Align::Left, true);
        if (!c->alive()) text("DOWN", cx + w / 2 - 8, y + 4, 13, Color(220, 80, 80), Align::Right, true);

        const auto it = fx.find(c);
        const float shown = it != fx.end() ? it->second.shown : static_cast<float>(c->hp());
        const float ratio = c->maxHp() > 0 ? shown / c->maxHp() : 0.f;
        bar(cx - w / 2 + 8, y + 24, w - 16, 14, ratio, hpColor(ratio),
            "HP " + std::to_string(c->hp()) + "/" + std::to_string(c->maxHp()));
        float line = y + 42;
        if (hero) {
            bar(cx - w / 2 + 8, line, w - 16, 12, c->maxMp() ? static_cast<float>(c->mp()) / c->maxMp() : 0.f,
                Color(60, 120, 225), "MP " + std::to_string(c->mp()) + "/" + std::to_string(c->maxMp()));
            line += 15;
        }

        float x = cx - w / 2 + 8;
        for (const auto& e : c->effectNames()) {
            const bool poison = e.rfind("Poison", 0) == 0;
            const float tw = textWidth(e, 12) + 10;
            fillRect(x, line + 1, tw, 15, poison ? Color(60, 130, 50) : Color(50, 120, 170));
            text(e, x + 5, line, 12, Color(245, 250, 245));
            x += tw + 4;
        }
        if (hero && c->equipment() && c->effectNames().empty()) {
            unsigned s = 12;
            text(fit(c->equipment()->describe(), w - 16, s), x, line, s, Color(230, 200, 120));
        }
    }

    void syncFx() {
        if (!ctx) return;
        if (ctx->generation != generation) {
            generation = ctx->generation;
            fx.clear();
            floaters.clear();
        }
        where.clear();
        const auto& heroes = ctx->party.members();
        for (std::size_t i = 0; i < heroes.size(); ++i)
            where[heroes[i].get()] = {150.f + 270.f * i, 482.f};
        if (ctx->enemies) {
            const std::size_t n = ctx->enemies->size();
            for (std::size_t i = 0; i < n; ++i)
                where[(*ctx->enemies)[i].get()] = {415.f + (static_cast<float>(i) - (n - 1) / 2.f) * 270.f, 262.f};
        }
        for (const auto& [c, pos] : where) {
            auto it = fx.find(c);
            if (it == fx.end()) {
                fx[c] = {c->hp(), static_cast<float>(c->hp()), 0.f};
                continue;
            }
            Fx& f = it->second;
            if (c->hp() != f.lastHp) {
                const int d = c->hp() - f.lastHp;
                const bool hero = pos.y > 400;
                floaters.push_back({(d > 0 ? "+" : "") + std::to_string(d),
                                    {pos.x + (hero ? 0.f : 10.f), pos.y - (hero ? 130.f : 120.f)},
                                    d > 0 ? Color(110, 255, 140) : Color(255, 90, 80), 0.f});
                if (d < 0) f.shake = 0.35f;
                f.lastHp = c->hp();
            }
            f.shown += (c->hp() - f.shown) * std::min(1.f, dt * 6.f);
            if (std::fabs(c->hp() - f.shown) < 0.2f) f.shown = static_cast<float>(c->hp());
            f.shake = std::max(0.f, f.shake - dt);
            const float want = ctx->active == c ? 1.f : 0.f;
            f.lunge += (want - f.lunge) * std::min(1.f, dt * 12.f);
        }
        for (auto& fl : floaters) fl.age += dt;
        floaters.erase(std::remove_if(floaters.begin(), floaters.end(), [](const Floater& f) { return f.age > 1.1f; }),
                       floaters.end());
    }

    void drawLogPanel() {
        const float x = kLogLeft, y = 48, w = kW - kLogLeft - 8, h = kPanelTop - 48 - 8;
        fillRect(x, y, w, h, Color(14, 14, 24, 225), Color(80, 84, 110), 1);
        text("Battle log", x + 10, y + 4, 16, kGold, Align::Left, true);

        std::vector<std::pair<std::string, int>> rows;
        int age = 0;
        for (auto it = log.rbegin(); it != log.rend(); ++it, ++age) {
            auto lines = wrap(*it, 14, w - 22);
            for (auto l = lines.rbegin(); l != lines.rend(); ++l) rows.push_back({*l, age});
            if (rows.size() > 60) break;
        }
        float ly = y + h - 24;
        for (const auto& [str, a] : rows) {
            if (ly < y + 30) break;
            const auto v = static_cast<std::uint8_t>(std::max(110, 235 - a * 14));
            Color col(v, v, static_cast<std::uint8_t>(std::min(255, v + 12)));
            if (str.find("damage") != std::string::npos || str.find("hits") != std::string::npos) col = Color(v, static_cast<std::uint8_t>(v * 0.8), static_cast<std::uint8_t>(v * 0.7));
            if (str.find("heal") != std::string::npos || str.find("recover") != std::string::npos || str.find("restore") != std::string::npos) col = Color(static_cast<std::uint8_t>(v * 0.7), v, static_cast<std::uint8_t>(v * 0.8));
            text(str, x + 10, ly, 14, col);
            ly -= 18;
        }
    }

    void drawTopBar(bool title) {
        fillRect(0, 0, kW, 40, Color(10, 10, 18));
        fillRect(0, 39, kW, 2, Color(90, 80, 40));
        text("DUNGEON EXPEDITION", 14, 6, 22, kGold, Align::Left, true);
        if (title) return;
        if (ctx && ctx->roomIndex > 0) {
            std::string info = "Room " + std::to_string(ctx->roomIndex) + "/" + std::to_string(ctx->roomCount) + "  -  " + ctx->roomTitle;
            if (ctx->round > 0) info += "   |   Round " + std::to_string(ctx->round);
            text(info, 590, 10, 17, kText, Align::Center);
        }
        if (ctx && !ctx->party.members().empty()) {
            text("Items: " + std::to_string(ctx->inventory.items.size()) + "   Spare gear: " + std::to_string(ctx->inventory.gear.size()),
                 kW - 14, 11, 15, kDim, Align::Right);
        }
    }

    void drawMenu(const MenuView& menu) {
        fillRect(0, kPanelTop, kW, kH - kPanelTop, Color(18, 18, 30));
        fillRect(0, kPanelTop, kW, 2, Color(90, 80, 40));
        text(menu.title, 20, kPanelTop + 8, 18, kGold, Align::Left, true);
        for (std::size_t i = 0; i < menu.buttons.size(); ++i) {
            const Button& b = menu.buttons[i];
            const bool hot = static_cast<int>(i) == menu.hover && b.enabled;
            const Color fillc = !b.enabled ? Color(30, 30, 38) : hot ? Color(78, 98, 175) : Color(44, 52, 88);
            fillRect(b.rect.position.x, b.rect.position.y, b.rect.size.x, b.rect.size.y, fillc,
                     hot ? kGold : Color(95, 105, 160), hot ? 2.f : 1.f);
            unsigned size = 16;
            std::string label = fit(b.label, b.rect.size.x - 16, size);
            text(label, b.rect.position.x + 10, b.rect.position.y + (b.rect.size.y - size) / 2 - 2, size,
                 b.enabled ? kText : Color(100, 100, 112));
        }
    }

    void drawEnd(const EndView& e) {
        fillRect(0, 0, kW, kH, Color(0, 0, 0, 170));
        const Color c = e.victory ? kGold : Color(220, 70, 60);
        text(e.headline, kW / 2, 250, 72, c, Align::Center, true);
        text(e.victory ? "The Dragon is defeated and the dungeon is cleared." : "The party has fallen in the dungeon.",
             kW / 2, 350, 22, kText, Align::Center);
        const float blink = 0.5f + 0.5f * std::sin(time * 4.f);
        text("Click or press any key to continue", kW / 2, 420, 18,
             Color(200, 200, 215, static_cast<std::uint8_t>(110 + 120 * blink)), Align::Center);
    }

    void drawTitleScene() {
        const float pulse = std::sin(time * 1.6f);
        drawFigure("Dragon", {590.f, 385.f + pulse * 3}, 1.1f, true, false, 0);
        drawFigure("Warrior", {380.f, 545.f}, 1.0f, true, false, 0);
        drawFigure("Mage", {590.f, 560.f}, 1.0f, true, false, 0);
        drawFigure("Healer", {800.f, 545.f}, 1.0f, true, false, 0);
        text("DUNGEON EXPEDITION", kW / 2 + 3, 63, 64, Color(60, 40, 10), Align::Center, true);
        text("DUNGEON EXPEDITION", kW / 2, 60, 64, kGold, Align::Center, true);
        text("A turn-based dungeon RPG  -  Warrior, Mage and Healer against the Dragon", kW / 2, 140, 20, kText, Align::Center);
    }

    void frame(const MenuView* menu, const EndView* end, bool title) {
        dt = std::min(0.1f, clock.restart().asSeconds());
        time += dt;
        if (title) {
            where.clear();
        } else {
            syncFx();
        }
        drawBackground();

        if (title) {
            drawTitleScene();
        } else if (ctx) {
            if (!ctx->enemies && ctx->roomTitle == "Rest Room") drawCampfire({415.f, 262.f});
            if (!ctx->enemies && ctx->roomTitle == "Treasure Room") drawChest({415.f, 262.f});

            if (ctx->enemies) {
                for (const auto& e : *ctx->enemies) {
                    const Vector2f feet = where[e.get()];
                    const auto it = fx.find(e.get());
                    const float shake = it != fx.end() ? it->second.shake : 0.f;
                    const bool big = e->name() == "Dragon";
                    const auto* boss = dynamic_cast<const Boss*>(e.get());
                    Vector2f p = feet;
                    p.x += std::sin(time * 70.f) * shake * 22.f;
                    p.y -= std::fabs(std::sin(time * 2.f + feet.x)) * 3.f;
                    const float lunge = it != fx.end() ? it->second.lunge : 0.f;
                    p.y += lunge * 60.f;
                    drawFigure(e->name(), p, big ? 1.05f : 1.0f, e->alive(), boss && boss->enraged(), 0);
                    if (ctx->active == e.get() && e->alive()) {
                        const float bob = std::sin(time * 8.f) * 4.f;
                        const float top = p.y - (big ? 205.f : 112.f);
                        fillPoly({{p.x - 12, top + bob}, {p.x + 12, top + bob}, {p.x, top + 20 + bob}}, Color(255, 90, 70));
                    }
                    drawPlate(e.get(), feet.x, feet.y + 14, big ? 260.f : 220.f, false);
                }
            }

            for (const auto& h : ctx->party.members()) {
                const Vector2f feet = where[h.get()];
                const auto it = fx.find(h.get());
                const float shake = it != fx.end() ? it->second.shake : 0.f;
                Vector2f p = feet;
                p.x += std::sin(time * 70.f) * shake * 20.f;
                p.y -= std::fabs(std::sin(time * 2.2f + feet.x)) * 3.f;
                p.y -= (it != fx.end() ? it->second.lunge : 0.f) * 50.f;
                drawFigure(h->typeTag(), p, 0.95f, h->alive(), false, 0);
                if (ctx->active == h.get() && h->alive()) {
                    const float bob = std::sin(time * 6.f) * 4.f;
                    fillPoly({{p.x - 11, p.y - 150 + bob}, {p.x + 11, p.y - 150 + bob}, {p.x, p.y - 132 + bob}}, kGold);
                }
                drawPlate(h.get(), feet.x, feet.y + 10, 244.f, true);
            }
            drawLogPanel();
        }

        for (const auto& f : floaters) {
            const float t = f.age / 1.1f;
            Color c = f.color;
            c.a = static_cast<std::uint8_t>(255 * (1.f - t * t));
            const float y = f.pos.y - 44.f * t;
            text(f.text, f.pos.x + 2, y + 2, 30, Color(0, 0, 0, c.a), Align::Center, true);
            text(f.text, f.pos.x, y, 30, c, Align::Center, true);
        }

        drawTopBar(title);
        if (menu) drawMenu(*menu);
        else {
            fillRect(0, kPanelTop, kW, kH - kPanelTop, Color(18, 18, 30));
            fillRect(0, kPanelTop, kW, 2, Color(90, 80, 40));
            if (!title && ctx && ctx->active) {
                const bool enemy = where.count(ctx->active) && where[ctx->active].y < 400.f;
                text(enemy ? "Enemy turn: " + ctx->active->name() + " attacks!" : ctx->active->name() + " acts...",
                     20, kPanelTop + 14, 26, enemy ? Color(255, 120, 100) : kGold, Align::Left, true);
                text("(click or press a key to speed up)", 20, kPanelTop + 56, 15, kDim);
            }
        }
        if (end) drawEnd(*end);
        win.display();
    }

    [[noreturn]] void closed() { throw std::runtime_error("window closed"); }

    void pause(float seconds, bool title = false) {
        sf::Clock c;
        while (c.getElapsedTime().asSeconds() < seconds) {
            while (const std::optional<sf::Event> ev = win.pollEvent()) {
                if (ev->is<sf::Event::Closed>()) closed();
                if (ev->is<sf::Event::MouseButtonPressed>() || ev->is<sf::Event::KeyPressed>()) return;
            }
            frame(nullptr, nullptr, title);
        }
    }

    void say(const std::string& message) {
        std::size_t start = message.find_first_not_of(' ');
        if (start == std::string::npos) return;
        log.push_back(message.substr(start));
        if (log.size() > 300) log.pop_front();
        pause(0.8f);
    }

    int hit(const MenuView& menu, Vector2f p) const {
        for (std::size_t i = 0; i < menu.buttons.size(); ++i)
            if (menu.buttons[i].rect.contains(p)) return static_cast<int>(i);
        return -1;
    }

    int pick(const std::string& title, const std::vector<std::string>& labels, bool back,
             const std::vector<bool>& enabled) {
        MenuView menu;
        menu.title = title;
        const std::size_t total = labels.size() + (back ? 1 : 0);
        const std::size_t cols = std::min<std::size_t>(6, std::max<std::size_t>(3, (total + 2) / 3));
        const std::size_t rows = (total + cols - 1) / cols;
        const float gap = 8.f, left = 16.f, top = kPanelTop + 40.f;
        const float bw = (kW - 2 * left - (cols - 1) * gap) / cols;
        const float bh = std::min(44.f, (kH - top - 8.f - (rows - 1) * gap) / rows);
        for (std::size_t i = 0; i < total; ++i) {
            Button b;
            b.rect = sf::FloatRect({left + (i % cols) * (bw + gap), top + (i / cols) * (bh + gap)}, {bw, bh});
            if (i < labels.size()) {
                b.label = (i < 9 ? std::to_string(i + 1) + "   " : "") + labels[i];
                b.enabled = i >= enabled.size() || enabled[i];
            } else {
                b.label = "Back  (Esc)";
            }
            menu.buttons.push_back(b);
        }
        const bool titleScreen = title == "Dungeon Expedition";

        while (true) {
            const sf::Vector2i mp = sf::Mouse::getPosition(win);
            menu.hover = hit(menu, {static_cast<float>(mp.x), static_cast<float>(mp.y)});
            while (const std::optional<sf::Event> ev = win.pollEvent()) {
                if (ev->is<sf::Event::Closed>()) closed();
                if (const auto* mb = ev->getIf<sf::Event::MouseButtonPressed>()) {
                    if (mb->button != sf::Mouse::Button::Left) continue;
                    const int i = hit(menu, {static_cast<float>(mb->position.x), static_cast<float>(mb->position.y)});
                    if (i >= 0 && menu.buttons[i].enabled) return i < static_cast<int>(labels.size()) ? i + 1 : 0;
                }
                if (const auto* kp = ev->getIf<sf::Event::KeyPressed>()) {
                    int n = -1;
                    if (kp->code >= sf::Keyboard::Key::Num0 && kp->code <= sf::Keyboard::Key::Num9)
                        n = static_cast<int>(kp->code) - static_cast<int>(sf::Keyboard::Key::Num0);
                    else if (kp->code >= sf::Keyboard::Key::Numpad0 && kp->code <= sf::Keyboard::Key::Numpad9)
                        n = static_cast<int>(kp->code) - static_cast<int>(sf::Keyboard::Key::Numpad0);
                    if (kp->code == sf::Keyboard::Key::Escape || n == 0) {
                        if (back) return 0;
                    } else if (n >= 1 && n <= static_cast<int>(labels.size()) && menu.buttons[n - 1].enabled) {
                        return n;
                    }
                }
            }
            frame(&menu, nullptr, titleScreen);
        }
    }

    void showEnd(const std::string& headline, bool victory) {
        EndView end{headline, victory};
        sf::Clock wait;
        while (true) {
            while (const std::optional<sf::Event> ev = win.pollEvent()) {
                if (ev->is<sf::Event::Closed>()) closed();
                if ((ev->is<sf::Event::MouseButtonPressed>() || ev->is<sf::Event::KeyPressed>()) &&
                    wait.getElapsedTime().asSeconds() > 0.6f)
                    return;
            }
            frame(nullptr, &end, false);
        }
    }
};

GuiInput::GuiInput() : impl_(std::make_unique<Impl>()) {
    Impl* self = impl_.get();
    ui::sink() = [self](const std::string& s) { self->say(s); };
}

GuiInput::~GuiInput() { ui::sink() = nullptr; }

void GuiInput::attach(const GameContext* ctx) { impl_->ctx = ctx; }

int GuiInput::pick(const std::string& title, const std::vector<std::string>& labels, bool back,
                   const std::vector<bool>& enabled) {
    return impl_->pick(title, labels, back, enabled);
}

int GuiInput::choose(const std::string& prompt, int lo, int hi) {
    std::vector<std::string> labels;
    for (int i = std::max(lo, 1); i <= hi; ++i) labels.push_back(std::to_string(i));
    const int r = impl_->pick(prompt, labels, lo == 0, {});
    return lo == 0 || lo == 1 ? r : r + lo - 1;
}

void GuiInput::showEnd(const std::string& headline, bool victory) { impl_->showEnd(headline, victory); }
#endif
