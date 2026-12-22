// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <https://www.gnu.org/licenses/>.

#pragma once

#include <string>
#include "place/LocalPlacementMode.h"

namespace lholo::place {

void setEnabled(bool enabled);
bool isEnabled();
// Range placement: auto-place missing projection cells within a radius of the
// player (still bounded by the player's actual placement reach).
void setRangeEnabled(bool enabled);
bool isRangeEnabled();
// Range destruction: auto-break world blocks within a radius of the player that
// differ from the projection, including extra blocks inside the blueprint box.
void setRangeDestroyEnabled(bool enabled);
bool isRangeDestroyEnabled();
void setRangeDestroyStepMultiplier(int multiplier);
int  getRangeDestroyStepMultiplier();
// Liquid fill: replace projected water/lava cells with the block held in the
// selected hotbar slot, so survival players can drain liquids that cannot be
// mined, then run range destruction on the filled blocks.
enum class LiquidFillMode { Off, Water, Lava };
void setLiquidFillMode(LiquidFillMode mode);
LiquidFillMode getLiquidFillMode();
// When locked, only the block type held at lock time may be used for filling.
void setFillLockBlock(bool lock);
bool getFillLockBlock();
// Range placement accuracy: precise places one block per frame through the
// explicit transaction so oriented blocks keep their exact face; fast places
// several blocks per frame through the vanilla build entry.
void setRangePrecisePlace(bool precise);
bool getRangePrecisePlace();
// Silent material selection: range placement uses the hotbar slot that already
// holds the blueprint block instead of switching the selected slot first, so
// the player's held item is never moved while a range build runs.
void setRangeSilentMaterial(bool silent);
bool getRangeSilentMaterial();
// Optional coexistence with range destruction. When enabled while a fill mode
// is active, range destruction keeps running but pauses itself while a
// reachable liquid target still needs filling, so filler blocks are broken (and
// drained) only after the local liquid backlog is gone.
void setFillWithDestroy(bool enabled);
bool getFillWithDestroy();
// Range destruction is advanced from the ClientInstance control frame, not the
// slower world simulation tick, so its rate stays closer to manual mining when
// MSPT rises.
// Range placement is advanced from the ClientInstance control frame as well, so
// one frame can place several targets instead of one block per world tick.
void tickRangePlaceFrame();
void tickRangeDestroyFrame();
void setLocalPlacementMode(LocalPlacementMode mode);
LocalPlacementMode getLocalPlacementMode();
bool localRangeAvailable();
void setPlacementRadius(int radius);
int  getPlacementRadius();
void setLocalPlacementRadius(int radius);
int getLocalPlacementRadius();
void setLocalPlacementLiquidsDisabled(bool disabled);
bool getLocalPlacementLiquidsDisabled();
void setLocalShulkerRestock(bool enabled);
bool getLocalShulkerRestock();
void setLocalCreativeRestock(bool enabled);
bool getLocalCreativeRestock();
void setLocalCreativeRestockOverwrite(bool enabled);
bool getLocalCreativeRestockOverwrite();
void setAutoPlacementBreakCooldownSeconds(int seconds);
int  getAutoPlacementBreakCooldownSeconds();
// Manual mode: only place while the right mouse button is held, instead of
// placing automatically. Applies to both easy-place and range placement.
void setManualMode(bool manual);
bool isManualMode();
// Display name of the projected blueprint block currently under the crosshair.
std::string getAimedProjectedBlock();

// Clears actions and coordinate-keyed caches owned by the previous dimension
// while preserving the user's active assisted-placement modes and settings.
void resetDimensionSession();

// Clears state that belongs to the current world while preserving user
// configuration such as placement radius and cooldown.
void resetWorldSession();

bool installHook();
void uninstallHook();

} // namespace lholo::place
