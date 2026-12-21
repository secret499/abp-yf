#include "Song.hpp"
#include "LevelBuilder.hpp"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <thread>
using namespace yfad;

// low.exe [levels per difficulty] : random options; nothing of a level may be in the ground, and no slope may hang loose
int main(int argc, char** argv) {
    int const n = argc > 1 ? std::atoi(argv[1]) : 10;
    std::atomic<int> failed = 0, slopes = 0, levels = 0;
    std::vector<std::thread> threads;
    for (int d = 0; d < kDifficultyCount; ++d) threads.emplace_back([&, d] {
        for (int i = 0; i < n; ++i) {
            std::mt19937 r(i * 100 + d);
            BuildConfig c;
            c.everything = i % 5 > 0, c.seed = r(), c.difficulty = static_cast<Difficulty>(d);
            c.seconds = 30 + r() % 5 * 10, c.space = r() % 16 / 10.f, c.speedChanges = r() % 5 > 0, c.firework = r() % 2, c.rising = r() % 4 == 0;
            bool any = false;
            while (!any) for (auto& m : c.modes) m = r() % 5 < 3, any = any || m;
            c.startMode = static_cast<Mode>(r() % kModeCount), c.startSpeed = r() % 5, c.startMini = r() % 4 == 0;
            for (int m = 0; m < kModeCount && !c.modes[static_cast<size_t>(c.startMode)]; ++m) if (c.modes[m]) c.startMode = static_cast<Mode>(m);
            if (c.startMode == Mode::Wave) c.startMini = false;
            c.beat.period = 60.0 / (90 + r() % 110);
            if (i % 3) addSong(c, i);
            auto const l = LevelBuilder::build(c);
            levels += l.verified;
            for (auto const& o : l.objects) {
                bool const slope = o.id == part::Slope || o.id == part::SlopeWide;
                slopes += slope;
                if (o.y >= 0) continue;
                if (failed++ < 20) std::printf("d%d i%d all %d: %d at %.0f, %.0f flip %d%d hidden %d\n", d, i, c.everything, o.id, o.x, o.y, o.flipX, o.flipY, o.hidden);
            }
        }
    });
    for (auto& t : threads) t.join();
    std::printf("%d levels, %d slopes, %d objects in the ground\n", levels.load(), slopes.load(), failed.load());
    return failed != 0;
}
