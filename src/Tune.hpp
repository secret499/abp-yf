#pragma once
// Buff and Nerf: makes a built level a bit harder or easier without building another one.
#include "LevelBuilder.hpp"

namespace yfad {
    struct Tuned {
        BuildResult level;         // verified is false when nothing came out of it
        int more = 0, changed = 0; // spikes added or taken away, and spikes that got another size
        float before = 0, after = 0;  // average time a click may be off, in milliseconds
    };
    /// How many of the ways to a coin still end well, each on its own
    int openCoins(BuildResult const& level, BuildConfig const& config);
    /// The way through the level stays the same, so it can always still be finished.
    Tuned retune(BuildResult const& level, BuildConfig const& config, bool harder, uint64_t seed);
}
