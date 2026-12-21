#include "Particles.hpp"
#include <array>
#include <cmath>
#include <cstdio>

namespace yfad {
namespace {
    struct Recipe {
        AirLook look;
        int sprite;      // particle_XX_001.png
        int count;       // most of them at the same time
        float life, lifeVar;
        int angle, angleVar, speed, speedVar, wide, high, pullX, pullY;
        int size, sizeVar, endSize, spin;  // degrees that it turns in its life
        float alpha;
        bool additive, along = false;      // along: points the way it flies
    };
    constexpr std::array<Recipe, static_cast<size_t>(Air::Count)> kRecipes {{
        {},
        {{Role::Sun, 40, 210}, 28, 18, 4, 1.2f, 90, 22, 42, 16, 110, 45, 5, 6, 9, 5, 2, 0, 0.9f, true},          // Embers
        {{Role::Line, 290, 200}, 14, 16, 8, 1.5f, 262, 14, 34, 9, 120, 20, 0, 0, 8, 4, 8, 180, 0.85f, false},     // Snow
        {{Role::Detail, 285, 220}, 96, 12, 8, 1.5f, 235, 18, 38, 10, 130, 30, 0, 0, 8, 3, 7, 420, 0.9f, false},   // Petals
        {{Role::Detail, 285, 240}, 146, 10, 8, 1.5f, 242, 20, 36, 10, 130, 30, 0, 0, 10, 4, 9, 360, 0.9f, false}, // Leaves
        {{Role::Line, 20, 210}, 165, 12, 6, 1.5f, 90, 10, 42, 14, 110, 25, 0, 4, 10, 7, 14, 0, 0.55f, false},      // Bubbles
        {{Role::Line, 345, 180}, 31, 26, 1, 0.15f, 252, 2, 360, 40, 110, 15, 0, 0, 15, 5, 15, 0, 0.35f, false, true},  // Rain
        {{Role::Light, 150, 240}, 25, 14, 6, 2, 90, 180, 9, 6, 120, 130, 0, 0, 7, 4, 4, 0, 0.8f, true},           // Dust
        {{Role::Sun, 170, 220}, 27, 12, 2.2f, 0.8f, 90, 180, 4, 4, 110, 120, 0, 0, 17, 9, 3, 60, 0.9f, true},      // Twinkle
        {{Role::Sun, 310, 190}, 0, 16, 7, 1.2f, 265, 22, 46, 14, 110, 20, 0, 0, 5, 2, 5, 700, 0.95f, false},      // Confetti
        {{Role::Accent, 30, 230}, 5, 12, 5, 1.5f, 90, 3, 38, 14, 120, 45, 0, 0, 8, 5, 4, 0, 0.7f, false},          // Squares
        {{Role::Detail, 30, 230}, 21, 10, 6, 1.5f, 90, 16, 34, 10, 120, 40, 0, 0, 10, 5, 12, 0, 0.8f, false},      // Hearts
        {{Role::Sun, 60, 260}, 209, 14, 1.1f, 0.4f, 90, 34, 130, 40, 12, 5, 0, -210, 8, 4, 2, 0, 0.9f, true, true},  // Sparks
        {{Role::Cloud, 25, 240}, 184, 10, 6, 1.5f, 92, 10, 34, 9, 60, 15, 4, 0, 24, 10, 62, 60, 0.3f, false},       // Steam
        {{Role::Detail, 55, 200}, 25, 18, 4, 1, 180, 6, 62, 22, 120, 60, 0, 0, 5, 3, 4, 0, 0.6f, false},            // Sand
        {{Role::Line, 45, 200}, 96, 18, 2.2f, 0.6f, 70, 30, 105, 30, 100, 15, 0, -95, 6, 4, 3, 0, 0.85f, false},    // Spray
        {{Role::Accent, 30, 260}, 19, 7, 6, 1.5f, 90, 14, 32, 10, 120, 40, 0, 0, 11, 4, 11, 30, 0.8f, false},       // Notes
    }};
}

    AirLook const& airLook(Air air) { return kRecipes[static_cast<size_t>(air)].look; }

    Air airOf(Backdrop scene, Rng& rng) {
        bool const other = rng.chance(0.4f);
        switch (scene) {
            case Backdrop::Spires: case Backdrop::Volcano: case Backdrop::Slaughter: case Backdrop::Castle: case Backdrop::Circles: return Air::Embers;
            case Backdrop::Snow: case Backdrop::Village: return Air::Snow;
            case Backdrop::Sakura: return Air::Petals;
            case Backdrop::Forest: case Backdrop::Jungle: return Air::Leaves;
            case Backdrop::Hills: case Backdrop::Mountains: return Air::Dust;
            case Backdrop::Ocean: case Backdrop::Toxic: return Air::Bubbles;
            case Backdrop::Storm: return Air::Rain;
            case Backdrop::Shards: case Backdrop::Cave: case Backdrop::Cosmos: case Backdrop::Heaven: return Air::Twinkle;
            case Backdrop::Candy: return other ? Air::Hearts : Air::Twinkle;
            case Backdrop::Circus: return other ? Air::Notes : Air::Confetti;
            case Backdrop::Arcade: case Backdrop::Circuit: case Backdrop::Panels: case Backdrop::Void: return Air::Squares;
            case Backdrop::Retro: return other ? Air::Notes : Air::Squares;
            case Backdrop::Hearts: return Air::Hearts;
            case Backdrop::Factory: case Backdrop::Clockwork: return other ? Air::Sparks : Air::Steam;
            case Backdrop::Graveyard: case Backdrop::Prison: return Air::Steam;
            case Backdrop::Desert: return Air::Sand;
            case Backdrop::Tide: return Air::Spray;
            case Backdrop::Scuffed: return Air::Confetti;
            case Backdrop::Acheron: return Air::Dust;
            case Backdrop::Acu: return Air::Squares;
            case Backdrop::City: case Backdrop::Rings: case Backdrop::Bokeh: case Backdrop::Liminal: return Air::Dust;
        }
        return Air::Dust;
    }

    std::string particleString(Air air) {
        auto const& r = kRecipes[static_cast<size_t>(air)];
        std::array<float, 72> v {};
        v[0] = static_cast<float>(r.count), v[1] = -1, v[2] = r.life, v[3] = r.lifeVar, v[4] = std::max(1.f, std::round(r.count / r.life));  // -1: never stops
        v[5] = static_cast<float>(r.angle), v[6] = static_cast<float>(r.angleVar), v[7] = static_cast<float>(r.speed), v[8] = static_cast<float>(r.speedVar);
        v[9] = static_cast<float>(r.wide), v[10] = static_cast<float>(r.high), v[11] = static_cast<float>(r.pullX), v[12] = static_cast<float>(r.pullY);
        // At the start
        v[17] = static_cast<float>(r.size), v[18] = static_cast<float>(r.sizeVar), v[20] = r.spin ? 180.f : 0.f;
        v[21] = v[23] = v[25] = 1, v[27] = r.alpha;
        // At the end
        v[29] = static_cast<float>(r.endSize), v[31] = static_cast<float>(r.spin), v[32] = r.spin * 0.4f;
        v[33] = v[35] = v[37] = 1, v[39] = r.alpha;
        v[41] = std::min(0.8f, r.life * 0.2f), v[43] = std::min(1.2f, r.life * 0.3f);  // appears and fades away
        v[52] = 2;  // moves with the level
        v[53] = r.additive, v[55] = r.along, v[57] = static_cast<float>(r.sprite);
        v[58] = 1;  // one colour: that of the object
        std::string out;
        for (size_t i = 0; i < v.size(); ++i) {
            if (i) out += 'a';
            char text[24];
            std::snprintf(text, sizeof text, "%.2f", v[i]);
            std::string n = text;
            n.erase(n.find_last_not_of('0') + 1);  // 4.00 -> 4
            if (n.back() == '.') n.pop_back();
            out += n == "-0" ? "0" : n;
        }
        return out;
    }
}
