// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi

#include "place/PlacementState.h"

#include <iterator>
#include <utility>

namespace lholo::place::detail {

PlacementState& PlacementState::getInstance() {
    static PlacementState instance;
    return instance;
}

bool PlacementState::enabled() const { return mEnabled.load(std::memory_order_acquire); }
void PlacementState::setEnabled(bool enabled) { mEnabled.store(enabled, std::memory_order_release); }

bool PlacementState::rangeEnabled() const { return mRangeEnabled.load(std::memory_order_acquire); }
void PlacementState::setRangeEnabled(bool enabled) { mRangeEnabled.store(enabled, std::memory_order_release); }

bool PlacementState::rangeDestroyEnabled() const { return mRangeDestroy.load(std::memory_order_acquire); }
void PlacementState::setRangeDestroyEnabled(bool enabled) {
    mRangeDestroy.store(enabled, std::memory_order_release);
}

int PlacementState::rangeDestroyStepMultiplier() const {
    return mRangeDestroyStepMultiplier.load(std::memory_order_acquire);
}
void PlacementState::setRangeDestroyStepMultiplier(int multiplier) {
    if (multiplier != 1 && multiplier != 2 && multiplier != 4 && multiplier != 8 && multiplier != 16
        && multiplier != 32)
        multiplier = 2;
    mRangeDestroyStepMultiplier.store(multiplier, std::memory_order_release);
}

int PlacementState::liquidFillMode() const {
    return mLiquidFillMode.load(std::memory_order_acquire);
}
void PlacementState::setLiquidFillMode(int mode) {
    if (mode != 1 && mode != 2) mode = 0;
    mLiquidFillMode.store(mode, std::memory_order_release);
}
bool PlacementState::fillLockBlock() const {
    return mFillLockBlock.load(std::memory_order_acquire);
}
void PlacementState::setFillLockBlock(bool lock) {
    mFillLockBlock.store(lock, std::memory_order_release);
}
bool PlacementState::fillWithDestroy() const {
    return mFillWithDestroy.load(std::memory_order_acquire);
}
void PlacementState::setFillWithDestroy(bool enabled) {
    mFillWithDestroy.store(enabled, std::memory_order_release);
}
bool PlacementState::fillBacklog() const {
    return mFillBacklog.load(std::memory_order_acquire);
}
void PlacementState::setFillBacklog(bool pending) {
    mFillBacklog.store(pending, std::memory_order_release);
}
bool PlacementState::rangePrecisePlace() const {
    return mRangePrecisePlace.load(std::memory_order_acquire);
}
void PlacementState::setRangePrecisePlace(bool precise) {
    mRangePrecisePlace.store(precise, std::memory_order_release);
}
bool PlacementState::rangeSilentMaterial() const {
    return mRangeSilentMaterial.load(std::memory_order_acquire);
}
void PlacementState::setRangeSilentMaterial(bool silent) {
    mRangeSilentMaterial.store(silent, std::memory_order_release);
}
std::string PlacementState::rangeTargetBlock() const {
    std::lock_guard lock{mRangeTargetBlockMutex};
    return mRangeTargetBlock;
}
void PlacementState::setRangeTargetBlock(std::string name) {
    std::lock_guard lock{mRangeTargetBlockMutex};
    mRangeTargetBlock = std::move(name);
}
std::string PlacementState::fillLockedBlockName() const {
    std::lock_guard lock{mFillLockedBlockMutex};
    return mFillLockedBlockName;
}
void PlacementState::setFillLockedBlockName(std::string name) {
    std::lock_guard lock{mFillLockedBlockMutex};
    mFillLockedBlockName = std::move(name);
}

bool PlacementState::manualMode() const { return mManualMode.load(std::memory_order_acquire); }
void PlacementState::setManualMode(bool manual) { mManualMode.store(manual, std::memory_order_release); }

int PlacementState::radius() const { return mRadius.load(std::memory_order_relaxed); }
void PlacementState::setRadius(int radius) { mRadius.store(radius, std::memory_order_release); }

int PlacementState::autoPlacementBreakCooldownSeconds() const {
    return mAutoPlacementBreakCooldownSeconds.load(std::memory_order_relaxed);
}
void PlacementState::setAutoPlacementBreakCooldownSeconds(int seconds) {
    mAutoPlacementBreakCooldownSeconds.store(seconds, std::memory_order_release);
}

bool PlacementState::beginManualPress(std::uint64_t time) {
    std::lock_guard lock(mManualInputMutex);
    if (mManualHeld) return false;
    mManualHeld = true;
    mManualPressAt = time;
    mManualPlaceRequested = true;
    ++mManualPressId;
    return true;
}

void PlacementState::releaseManualPress() {
    std::lock_guard lock(mManualInputMutex);
    mManualHeld = false;
}

void PlacementState::cancelManualPress() {
    std::lock_guard lock(mManualInputMutex);
    mManualHeld = false;
    mManualPlaceRequested = false;
}

void PlacementState::resetManualInput() {
    std::lock_guard lock(mManualInputMutex);
    mManualHeld = false;
    mManualPlaceRequested = false;
    mManualPressAt = 0;
    mLastManualAttemptAt = 0;
    ++mManualPressId;
}

std::optional<std::uint64_t> PlacementState::dueManualPress(std::uint64_t now) {
    constexpr std::uint64_t initialDelayMs = 150;
    constexpr std::uint64_t repeatIntervalMs = 120;
    constexpr std::uint64_t requestTimeoutMs = 400;
    std::lock_guard lock(mManualInputMutex);
    if (now < mManualPressAt) return std::nullopt;
    auto const heldFor = now - mManualPressAt;
    if (mManualPlaceRequested && heldFor <= requestTimeoutMs) return mManualPressId;
    mManualPlaceRequested = false;
    if (mManualHeld && heldFor >= initialDelayMs && now >= mLastManualAttemptAt
        && now - mLastManualAttemptAt >= repeatIntervalMs) return mManualPressId;
    return std::nullopt;
}

void PlacementState::recordManualAttempt(std::uint64_t pressId, std::uint64_t now) {
    std::lock_guard lock(mManualInputMutex);
    if (pressId != mManualPressId) return;
    mLastManualAttemptAt = now;
    mManualPlaceRequested = false;
}

std::uint64_t PlacementState::nextPlaceAt() const {
    return mNextPlaceAt.load(std::memory_order_acquire);
}
void PlacementState::setNextPlaceAt(std::uint64_t time) {
    mNextPlaceAt.store(time, std::memory_order_release);
}

std::uint64_t PlacementState::nextSwapAt() const {
    return mNextSwapAt.load(std::memory_order_acquire);
}
void PlacementState::setNextSwapAt(std::uint64_t time) {
    mNextSwapAt.store(time, std::memory_order_release);
}

bool PlacementState::recentPlacementActive(std::int64_t cell, std::uint64_t now) const {
    std::lock_guard lock(mSessionCacheMutex);
    auto const found = mRecentPlacements.find(cell);
    return found != mRecentPlacements.end() && now < found->second;
}

void PlacementState::recordRecentPlacement(
    std::int64_t  cell,
    std::uint64_t now,
    std::uint64_t expiresAt
) {
    std::lock_guard lock(mSessionCacheMutex);
    if (mRecentPlacements.size() > 256) {
        for (auto it = mRecentPlacements.begin(); it != mRecentPlacements.end();) {
            it = now >= it->second ? mRecentPlacements.erase(it) : std::next(it);
        }
    }
    mRecentPlacements[cell] = expiresAt;
}

bool PlacementState::autoPlacementSuppressionsActive(std::uint64_t now) {
    auto const nextExpiry = mNextAutoPlacementSuppressionExpiry.load(std::memory_order_acquire);
    if (nextExpiry == 0) return false;
    // The earliest active expiry provides the empty/common fast path and avoids
    // scanning the sparse map every tick while every entry is still active.
    if (now < nextExpiry) return true;

    std::lock_guard lock(mSessionCacheMutex);
    std::uint64_t earliest{};
    for (auto it = mAutoPlacementSuppressions.begin(); it != mAutoPlacementSuppressions.end();) {
        if (now >= it->second) {
            it = mAutoPlacementSuppressions.erase(it);
            continue;
        }
        if (earliest == 0 || it->second < earliest) earliest = it->second;
        ++it;
    }
    mNextAutoPlacementSuppressionExpiry.store(earliest, std::memory_order_release);
    return earliest != 0;
}

bool PlacementState::autoPlacementSuppressed(std::int64_t cell, std::uint64_t now) const {
    std::lock_guard lock(mSessionCacheMutex);
    auto const found = mAutoPlacementSuppressions.find(cell);
    return found != mAutoPlacementSuppressions.end() && now < found->second;
}

void PlacementState::suppressAutoPlacement(std::int64_t cell, std::uint64_t expiresAt) {
    std::lock_guard lock(mSessionCacheMutex);
    mAutoPlacementSuppressions[cell] = expiresAt;
    auto const nextExpiry = mNextAutoPlacementSuppressionExpiry.load(std::memory_order_relaxed);
    if (nextExpiry == 0 || expiresAt < nextExpiry) {
        mNextAutoPlacementSuppressionExpiry.store(expiresAt, std::memory_order_release);
    }
}

bool PlacementState::failedPlanCached(FailedPlanKey const& key, std::uint64_t now) const {
    std::lock_guard lock(mSessionCacheMutex);
    auto const found = mFailedRangePlans.find(key);
    return found != mFailedRangePlans.end() && now < found->second;
}

void PlacementState::cacheFailedPlan(
    FailedPlanKey const& key,
    std::uint64_t        now,
    std::uint64_t        expiresAt
) {
    std::lock_guard lock(mSessionCacheMutex);
    if (mFailedRangePlans.size() > 256) {
        for (auto it = mFailedRangePlans.begin(); it != mFailedRangePlans.end();) {
            it = now >= it->second ? mFailedRangePlans.erase(it) : std::next(it);
        }
    }
    mFailedRangePlans[key] = expiresAt;
}

std::string PlacementState::aimedProjectedBlock() const {
    std::lock_guard lock(mAimedProjectedBlockMutex);
    return mAimedProjectedBlock;
}

void PlacementState::setAimedProjectedBlock(std::string value) {
    std::lock_guard lock(mAimedProjectedBlockMutex);
    mAimedProjectedBlock = std::move(value);
}

void PlacementState::resetDimensionSession() {
    resetManualInput();
    mNextPlaceAt.store(0, std::memory_order_release);
    mNextSwapAt.store(0, std::memory_order_release);
    mNextAutoPlacementSuppressionExpiry.store(0, std::memory_order_release);
    mFillBacklog.store(false, std::memory_order_release);
    setRangeTargetBlock({});
    {
        std::lock_guard lock(mSessionCacheMutex);
        mRecentPlacements.clear();
        mAutoPlacementSuppressions.clear();
        mFailedRangePlans.clear();
    }
    setAimedProjectedBlock({});
}

void PlacementState::resetWorldSession() {
    mEnabled.store(false, std::memory_order_release);
    mRangeEnabled.store(false, std::memory_order_release);
    mRangeDestroy.store(false, std::memory_order_release);
    mManualMode.store(false, std::memory_order_release);
    mLiquidFillMode.store(0, std::memory_order_release);
    mFillBacklog.store(false, std::memory_order_release);
    setFillLockedBlockName({});
    resetDimensionSession();
}

} // namespace lholo::place::detail
