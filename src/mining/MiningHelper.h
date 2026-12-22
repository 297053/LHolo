// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// Mining assists: No Break Delay (cancel the inter-block destroy cooldown while
// keeping normal break progress), Auto Tool (auto-select the fastest hotbar
// tool for the block being mined, restoring the previous slot afterwards) and
// the mining clock multiplier used by multi-speed mining.

#pragma once

namespace lholo::mining {

// No Break Delay: clears the destroy cooldown gate before each break starts, so
// the next block can begin immediately. Break progress is unchanged.
void setNoBreakDelay(bool enabled);
bool isNoBreakDelay();

// Auto Tool: when a block starts breaking, switch to the hotbar slot whose item
// is fastest on that block; restore the previously selected slot when mining
// stops or the session resets.
void setAutoTool(bool enabled);
bool isAutoTool();

// Mining clock: advances the vanilla break flow `multiplier` times per game
// tick (1 = vanilla). This is the Speed4x clock merged into the mod; without it
// the multi-block mining speed settings cannot exceed the vanilla tick rate.
void setMiningSpeed(int multiplier);
int  getMiningSpeed();

// Clears live mining state (captured tool slot / target) for a new world. Safe
// to call when no player is available.
void resetWorldSession();

// Clears live mining state on dimension change.
void resetDimensionSession();

bool installHook();
void uninstallHook();

} // namespace lholo::mining
