#pragma once
// A macro of a built level in the .gdr format (msgpack), for bots such as xdBot and Eclipse.
#include "LevelBuilder.hpp"
#include <Geode/Result.hpp>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace yfad::macro {
    struct Press { uint32_t frame; int button; bool down; double x = 0; };  // x: where the player is then

    /// Clicks by the place of the player. Frames alone are not enough: the game moves a cube that jumps from block
    /// to block a little forward, and after a minute a macro on frames would be several steps late.
    class Clicker {
    public:
        void start(std::vector<Press> presses);
        bool want(double x);          // called every physics step: hold the button?
        void again(double diedAt);    // a new attempt; the clicks just before the place of the crash move a bit
        void again();                 // a new attempt without a crash
    private:
        std::vector<Press> m_presses;
        std::vector<float> m_lead, m_best;  // how many steps early
        double m_last = 0, m_far = -1;
        size_t m_at = 0;
        int m_tries = 0;
        bool m_down = false;
        uint64_t m_dice = 1;
    };

    /// Every change of the button, at 240 frames a second, from the solution of the level
    /// With coins: also every way to a coin that still ends well in the simulator; coins says how many.
    std::vector<Press> pressesOf(BuildResult const& level, BuildConfig const& config, uint32_t& frames, int* coins = nullptr);
    /// The file itself
    std::vector<uint8_t> gdr(std::vector<Press> const& presses, std::string const& levelName, uint32_t frames);
    /// The same in the newer .gdr2 format (Mega Hack v9, newer Eclipse): its frames are physics steps, so half of the ones above
    std::vector<uint8_t> gdr2(std::vector<Press> const& presses, std::string const& levelName, uint32_t frames, int coins);
    /// Saves <level name>.gdr and .gdr2 in the macro folder of the mod, and the .gdr2 also in the replays of Mega Hack when it is there.
    /// The clicks are those of a run that was really played to the end.
    geode::Result<std::filesystem::path> save(std::vector<Press> const& presses, uint32_t frames, std::string const& levelName, int coins);
    std::filesystem::path folder();
    /// The counter of the game (m_currentProgress) goes up by 2 every physics step; bots such as xdBot and Eclipse
    /// use it as the frame. Measured in 2.2091: a click of the simulator in step n is frame 2n + 2.
    constexpr uint32_t frameOf(uint32_t step) { return 2 * step + 2; }
}
