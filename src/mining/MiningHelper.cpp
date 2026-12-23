// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi

#include "mining/MiningHelper.h"

#include "mining/MiningSession.h"
#include "plugin/LHolo.h"

#include "ll/api/memory/Hook.h"
#include "ll/api/mod/NativeMod.h"

#include "mc/deps/core/math/Vec3.h"
#include "mc/world/gamemode/GameMode.h"
#include "mc/world/level/BlockPos.h"

#include <chrono>

namespace lholo::mining {
namespace {

auto& session() {
    return detail::MiningSession::getInstance();
}

auto& logger() {
    return LHolo::getInstance().getSelf().getLogger();
}

// Setting mNoDestroyUntil to the steady-clock epoch makes Bedrock's
// "now < mNoDestroyUntil" cooldown gate always false, so the next block can
// start immediately. Break progress (mDestroyProgress) is left untouched.
void clearBreakDelay(GameMode& gm) {
    if (!session().noBreakDelay()) return;
    gm.mNoDestroyUntil = std::chrono::steady_clock::time_point{};
}

struct MiningHookStatus {
    bool start{};
    bool cont{};
};
MiningHookStatus gHookStatus;

LL_TYPE_INSTANCE_HOOK(
    GameModeStartDestroyHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::$startDestroyBlock,
    bool,
    ::BlockPos const& pos,
    uchar             face,
    bool&             hasDestroyedBlock
) {
    clearBreakDelay(*this);
    return origin(pos, face, hasDestroyedBlock);
}

LL_TYPE_INSTANCE_HOOK(
    GameModeContinueDestroyHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::$continueDestroyBlock,
    bool,
    ::BlockPos const& pos,
    uchar             face,
    ::Vec3 const&     playerPos,
    bool&             hasDestroyedBlock
) {
    clearBreakDelay(*this);
    bool result = origin(pos, face, playerPos, hasDestroyedBlock);
    // Mining clock: advance the same break target several times per game tick,
    // the way the standalone Speed4x plugin did. This hook only runs on the
    // client's own GameMode, so just the local player's break flow is affected.
    int const speed = session().miningSpeed();
    for (int tick = 1; tick < speed; ++tick) {
        clearBreakDelay(*this);
        result = origin(pos, face, playerPos, hasDestroyedBlock);
    }
    return result;
}

} // namespace

void setNoBreakDelay(bool enabled) {
    session().setNoBreakDelay(enabled);
    logger().info("No-break-delay {}", enabled ? "enabled" : "disabled");
}

bool isNoBreakDelay() {
    return session().noBreakDelay();
}

void setMiningSpeed(int multiplier) {
    session().setMiningSpeed(multiplier);
    logger().info("Mining speed set to {}x", session().miningSpeed());
}

int getMiningSpeed() {
    return session().miningSpeed();
}

bool installHook() {
    gHookStatus.start = GameModeStartDestroyHook::hook() == 0;
    if (!gHookStatus.start) {
        logger().error("Failed to install mining start-destroy hook");
        return false;
    }
    gHookStatus.cont = GameModeContinueDestroyHook::hook() == 0;
    if (!gHookStatus.cont) {
        logger().warn("Failed to install mining continue-destroy hook; mining speed may not apply");
    }
    return true;
}

void uninstallHook() {
    if (gHookStatus.cont) GameModeContinueDestroyHook::unhook();
    if (gHookStatus.start) GameModeStartDestroyHook::unhook();
    gHookStatus = {};
}

} // namespace lholo::mining
