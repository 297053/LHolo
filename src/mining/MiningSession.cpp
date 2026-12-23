// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi

#include "mining/MiningSession.h"

#include <algorithm>

namespace lholo::mining::detail {

MiningSession& MiningSession::getInstance() {
    static MiningSession instance;
    return instance;
}

bool MiningSession::noBreakDelay() const noexcept {
    return mNoBreakDelay.load(std::memory_order_relaxed);
}

void MiningSession::setNoBreakDelay(bool enabled) noexcept {
    mNoBreakDelay.store(enabled, std::memory_order_relaxed);
}

int MiningSession::miningSpeed() const noexcept {
    return mMiningSpeed.load(std::memory_order_relaxed);
}

void MiningSession::setMiningSpeed(int multiplier) noexcept {
    mMiningSpeed.store(std::clamp(multiplier, kMinMiningSpeed, kMaxMiningSpeed), std::memory_order_relaxed);
}

} // namespace lholo::mining::detail
