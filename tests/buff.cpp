#include "Tune.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
using namespace yfad;

// buff.exe [seeds] : every difficulty, three times harder and three times easier
int main(int argc, char** argv) {
    int const seeds = argc > 1 ? std::atoi(argv[1]) : 1;
    int failed = 0;
    for (int d = 0; d < kDifficultyCount; ++d) for (int seed = 1; seed <= seeds; ++seed) {
        BuildConfig c;
        c.everything = true, c.smooth = true, c.seed = seed * 77 + d, c.difficulty = static_cast<Difficulty>(d), c.seconds = 40;
        c.modes.fill(true);
        auto const built = LevelBuilder::build(c);
        for (bool harder : {true, false}) {
            auto level = built;
            int const coins = openCoins(level, c);
            std::printf("%-13s %s:", kDifficultyNames[d], harder ? "buff" : "nerf");
            for (int i = 0; i < 3; ++i) {
                auto t = std::chrono::steady_clock::now();
                auto r = retune(level, c, harder, seed * 10 + i);
                std::printf("  %s %d+%d, %.0f -> %.0f ms (%.1fs)", r.level.verified ? "ok" : "FAIL", r.more, r.changed, r.before, r.after, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count());
                if (!r.level.verified) { failed += harder || !i; break; }
                level = r.level;
                if (int const now = openCoins(level, c); now < coins) std::printf(" COINS %d -> %d", coins, now), ++failed;
            }
            std::printf("  %d coins\n", coins), std::fflush(stdout);
        }
    }
    std::printf("%d failed\n", failed);
    return failed != 0;
}
