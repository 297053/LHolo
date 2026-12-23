// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// Mining-assist state. This header is a pure C++ leaf: it must not include any
// Minecraft, LeviLamina, or OreUI header, so the values can be unit-tested
// without loading the game.

#pragma once

#include <atomic>

namespace lholo::mining::detail {

// Mining clock multiplier bounds. 1 keeps the vanilla break rate; 4 matches the
// Speed4x clock this mod ships with.
inline constexpr int kMinMiningSpeed = 1;
inline constexpr int kMaxMiningSpeed = 12;

class MiningSession {
public:
    static MiningSession& getInstance();

    MiningSession(MiningSession const&)            = delete;
    MiningSession(MiningSession&&)                 = delete;
    MiningSession& operator=(MiningSession const&) = delete;
    MiningSession& operator=(MiningSession&&)      = delete;

    // Clears the inter-block destroy cooldown so the next block can start
    // immediately. Break progress itself is unchanged.
    bool noBreakDelay() const noexcept;
    void setNoBreakDelay(bool enabled) noexcept;

    // Break ticks advanced per game tick. 1 is vanilla behaviour.
    int miningSpeed() const noexcept;
    void setMiningSpeed(int multiplier) noexcept;

private:
    MiningSession() = default;

    std::atomic_bool mNoBreakDelay{true};
    std::atomic_int  mMiningSpeed{4};
};

} // namespace lholo::mining::detail
