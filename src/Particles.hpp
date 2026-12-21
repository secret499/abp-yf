#pragma once
#include "StylePresets.hpp"
#include <string>

namespace yfad {
    /// The game's own object for custom particles
    constexpr int kParticles = 2065;

    /// What flies through the air. Placement::particles holds one of these.
    enum class Air : uint8_t {
        None, Embers, Snow, Petals, Leaves, Bubbles, Rain, Dust, Twinkle, Confetti, Squares, Hearts, Sparks, Steam, Sand, Spray, Notes, Count
    };

    struct AirLook {
        Role role;       // the colour, so a palette of the player works too
        float y;         // where the middle of it is, above the ground
        float apart;     // distance to the next one
    };
    AirLook const& airLook(Air air);
    /// What belongs in this scenery. Circus and Candy have more than one.
    Air airOf(Backdrop scene, Rng& rng);
    /// Property 145 of the object: 72 numbers separated by "a", in the order of the game's ParticleStruct.
    /// Measured in 2.2091 with YFAD_DEV=particles.
    std::string particleString(Air air);
}
