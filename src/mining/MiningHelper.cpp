// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi

#include "mining/MiningHelper.h"

#include "mining/MiningSession.h"
#include "plugin/LHolo.h"

#include "ll/api/memory/Hook.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/service/Bedrock.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/deps/core/math/Vec3.h"
#include "mc/world/actor/player/Inventory.h"
#include "mc/world/gamemode/GameMode.h"
#include "mc/world/item/ItemStack.h"
#include "mc/world/level/BlockPos.h"
#include "mc/world/level/BlockSource.h"
#include "mc/world/level/block/Block.h"

#include <array>
#include <chrono>

namespace lholo::mining {
namespace {

auto& session() {
    return detail::MiningSession::getInstance();
}

auto& logger() {
    return LHolo::getInstance().getSelf().getLogger();
}

LocalPlayer* localPlayer() {
    auto client = ll::service::getClientInstance();
    return client ? client->getLocalPlayer() : nullptr;
}

// Setting mNoDestroyUntil to the steady-clock epoch makes Bedrock's
// "now < mNoDestroyUntil" cooldown gate always false, so the next block can
// start immediately. Break progress (mDestroyProgress) is left untouched.
void clearBreakDelay(GameMode& gm) {
    if (!session().noBreakDelay()) return;
    gm.mNoDestroyUntil = std::chrono::steady_clock::time_point{};
}

void applyAutoToolStart(BlockPos const& pos) {
    if (!session().autoTool()) return;
    auto* player = localPlayer();
    if (!player) return;
    Block const& block = player->getDimensionBlockSource().getBlock(pos);

    std::array<float, detail::kHotbarSlots> speeds{};
    auto& inventory = player->getInventory();
    for (int slot = 0; slot < detail::kHotbarSlots; ++slot) {
        // Block::getDestroySpeed is the real MCAPI import; ItemStack's overload
        // is MCNAPI and is not exported by bedrock_runtime_api.lib.
        speeds[slot] = block.getDestroySpeed(inventory.getItem(slot));
    }
    int const current = player->getSelectedItemSlot();
    int const best    = detail::pickBestToolSlot(speeds, current);
    if (auto switchTo = session().onBreakStart(current, best)) {
        player->setSelectedSlot(*switchTo);
    }
}

// Restores the slot captured by Auto Tool (if any) and clears live session
// state. Safe when no local player exists: state is still dropped so it cannot
// leak across a world/dimension teardown.
void restoreCapturedSlot() {
    auto restore = session().resetSession();
    if (!restore) return;
    if (auto* player = localPlayer()) {
        player->setSelectedSlot(*restore);
    }
}

struct MiningHookStatus {
    bool start{};
    bool cont{};
    bool stop{};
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
    applyAutoToolStart(pos);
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
    // the way the standalone Speed4x plugin did. This runs on the client's own
    // GameMode, so only the local player's break flow is multiplied.
    int const speed = session().miningSpeed();
    for (int tick = 1; tick < speed; ++tick) {
        clearBreakDelay(*this);
        result = origin(pos, face, playerPos, hasDestroyedBlock);
    }
    return result;
}

LL_TYPE_INSTANCE_HOOK(
    GameModeStopDestroyHook,
    ll::memory::HookPriority::Normal,
    GameMode,
    &GameMode::$stopDestroyBlock,
    void,
    ::BlockPos const& pos
) {
    if (session().autoTool()) {
        if (auto restore = session().onBreakStop()) {
            if (auto* player = localPlayer()) player->setSelectedSlot(*restore);
        }
    }
    origin(pos);
}

} // namespace

void setNoBreakDelay(bool enabled) {
    session().setNoBreakDelay(enabled);
    logger().info("No-break-delay {}", enabled ? "enabled" : "disabled");
}

bool isNoBreakDelay() {
    return session().noBreakDelay();
}

void setAutoTool(bool enabled) {
    session().setAutoTool(enabled);
    if (!enabled) {
        // Turning Auto Tool off mid-mining must immediately return the hotbar
        // to whatever the player was holding before we switched it.
        restoreCapturedSlot();
    }
    logger().info("Auto-tool {}", enabled ? "enabled" : "disabled");
}

bool isAutoTool() {
    return session().autoTool();
}

void setMiningSpeed(int multiplier) {
    session().setMiningSpeed(multiplier);
    logger().info("Mining speed set to {}x", session().miningSpeed());
}

int getMiningSpeed() {
    return session().miningSpeed();
}

void resetWorldSession() {
    restoreCapturedSlot();
}

void resetDimensionSession() {
    restoreCapturedSlot();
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
    gHookStatus.stop = GameModeStopDestroyHook::hook() == 0;
    if (!gHookStatus.stop) {
        logger().warn("Failed to install mining stop-destroy hook; auto-tool may not restore the hotbar");
    }
    return true;
}

void uninstallHook() {
    if (gHookStatus.stop) GameModeStopDestroyHook::unhook();
    if (gHookStatus.cont) GameModeContinueDestroyHook::unhook();
    if (gHookStatus.start) GameModeStartDestroyHook::unhook();
    gHookStatus = {};
}

} // namespace lholo::mining
