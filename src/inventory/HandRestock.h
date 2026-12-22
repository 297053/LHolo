// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi
//
// Hand restock: keeps the held hotbar stack topped up from the player's own
// inventory, the way Lamium's 手持补货 does, using a server-synced slot
// exchange so the item-stack net manager stays consistent.

#pragma once

namespace lholo::inventory {

void setHandRestock(bool enabled);
bool isHandRestock();

// Refill the held slot once its count drops to this value or below (0 = only
// when the stack is empty).
void setRestockThreshold(int threshold);
int  getRestockThreshold();

// Called from the client control frame. Cheap when the feature is off.
void tickHandRestock();

} // namespace lholo::inventory
