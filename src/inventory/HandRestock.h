// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// Hand restock: when the stack in the selected hotbar slot runs out, swap a
// full stack of the same item from the player's own inventory into that slot.
// Refilling only after the stack is empty keeps partial stacks from being
// shuffled into the backpack, where they would leave scattered half stacks
// that never merge.

#pragma once

namespace lholo::inventory {

void setHandRestock(bool enabled);
bool isHandRestock();

// Called from the client control frame. Cheap when the feature is off.
void tickHandRestock();

} // namespace lholo::inventory
