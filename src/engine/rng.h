#pragma once

#include <SDL3/SDL_stdinc.h>

#include <cassert>
#include <cstdint>
#include <span>

namespace fleshgolem::engine {

// PCG32 (O'Neill). Seeded, deterministic: same seed -> same sequence, always.
// Sim code must never touch std::random_device after world creation.
class Rng {
   public:
    explicit Rng(Uint64 seed = 0, Uint64 stream = 1)
        : inc_((stream << 1u) | 1u) {
        Next();
        state_ += seed;
        Next();
    }

    Uint32 Next() {
        const Uint64 old = state_;
        state_ = old * 6364136223846793005ULL + inc_;
        const Uint32 xorshifted = static_cast<Uint32>(((old >> 18u) ^ old) >> 27u);
        const Uint32 rot = static_cast<Uint32>(old >> 59u);
        return (xorshifted >> rot) | (xorshifted << ((~rot + 1u) & 31u));
    }

    // Inclusive [lo, hi].
    int Range(int lo, int hi) {
        assert(hi >= lo);
        const Uint32 span = static_cast<Uint32>(hi - lo) + 1u;
        return lo + static_cast<int>(Next() % span);
    }

    bool Chance(float probability) {
        return (Next() % 1000000u) < static_cast<Uint32>(probability * 1000000.0f);
    }

    template <typename T>
    const T& Pick(std::span<const T> items) {
        assert(!items.empty());
        return items[static_cast<size_t>(Range(0, static_cast<int>(items.size()) - 1))];
    }

   private:
    Uint64 state_ = 0;
    Uint64 inc_;
};

#ifndef NDEBUG
// Smallest runnable check that fails if the generator stops being deterministic
// or its range helpers go out of bounds. Call once from main() in debug builds.
inline void RngSelfTest() {
    Rng a(1234);
    Rng b(1234);
    for (int i = 0; i < 100; ++i) {
        assert(a.Next() == b.Next());
    }

    Rng c(42);
    for (int i = 0; i < 1000; ++i) {
        const int v = c.Range(-3, 3);
        assert(v >= -3 && v <= 3);
    }
}
#endif

}  // namespace fleshgolem::engine
