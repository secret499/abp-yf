#include "LevelBuilder.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <map>
#include <vector>
using namespace yfad;

// ship.exe [seeds] : orbs in levels of only a ship, with the firework switched off
int main(int argc, char** argv) {
    int seeds = argc > 1 ? std::atoi(argv[1]) : 5;
    for (int d = 0; d < kDifficultyCount; ++d) {
        std::map<int, int> orbs;
        int total = 0, failed = 0, again = 0;
        auto t = std::chrono::steady_clock::now();
        for (int seed = 1; seed <= seeds; ++seed) {
            BuildConfig c;
            c.everything = true, c.firework = false, c.seed = seed * 101, c.difficulty = static_cast<Difficulty>(d), c.seconds = 60;
            c.modes.fill(false), c.modes[1] = true, c.startMode = Mode::Ship;
            c.beat.period = 60.0 / (110 + seed * 37 % 90);
            auto l = LevelBuilder::build(c);
            failed += !l.verified;
            for (auto const& o : l.objects) for (int id : {36, 141, 1333, 84, 1022, 1330, 1704, 1751, 3004, 35, 140, 1332, 67, 3005}) if (o.id == id) ++orbs[id], ++total;
            std::vector<BuildObject> row;
            for (auto const& o : l.objects) for (int id : {36, 141, 1333, 84, 1022, 1330, 1704, 1751, 3004}) if (o.id == id) row.push_back(o);
            std::sort(row.begin(), row.end(), [](auto const& a, auto const& b) { return a.x < b.x; });
            for (size_t i = 1; i < row.size(); ++i) again += row[i].id == row[i - 1].id;  // the same one twice in a row
        }
        std::printf("%-14s %.1f a minute, failed %d, %.1fs each: ", kDifficultyNames[d], total / double(seeds), failed, std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count() / seeds);
        for (auto [id, n] : orbs) std::printf("%d:%d ", id, n);
        std::printf(" same again: %d\n", again);
        std::fflush(stdout);
    }
}
