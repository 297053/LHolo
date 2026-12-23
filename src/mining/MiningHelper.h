// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// Mining assists: No Break Delay (cancel the inter-block destroy cooldown while
// keeping normal break progress) and the mining clock multiplier used by
// multi-speed mining.

#pragma once

namespace lholo::mining {

// No Break Delay: clears the destroy cooldown gate before each break starts, so
// the next block can begin immediately. Break progress is unchanged.
void setNoBreakDelay(bool enabled);
bool isNoBreakDelay();

// Mining clock: advances the vanilla break flow `multiplier` times per game
// tick (1 = vanilla). This is the Speed4x clock merged into the mod; without it
// the multi-block mining speed settings cannot exceed the vanilla tick rate.
void setMiningSpeed(int multiplier);
int  getMiningSpeed();

bool installHook();
void uninstallHook();

} // namespace lholo::mining
