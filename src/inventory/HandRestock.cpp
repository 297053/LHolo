// LHolo - Client-side projection renderer for Minecraft Bedrock Windows
// Copyright (C) 2026  MarmieQi

#include "inventory/HandRestock.h"

#include "ll/api/service/Bedrock.h"

#include "mc/client/game/ClientInstance.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/network/PacketSender.h"
#include "mc/network/packet/InventoryTransactionPacket.h"
#include "mc/world/ContainerID.h"
#include "mc/world/actor/player/Inventory.h"
#include "mc/world/inventory/transaction/ComplexInventoryTransaction.h"
#include "mc/world/inventory/transaction/InventoryAction.h"
#include "mc/world/inventory/transaction/InventorySource.h"
#include "mc/world/inventory/transaction/InventorySourceType.h"
#include "mc/world/inventory/transaction/InventoryTransaction.h"
#include "mc/world/inventory/transaction/InventoryTransactionItemGroup.h"
#include "mc/world/item/ItemStack.h"

#include <atomic>
#include <chrono>
#include <cstdint>

namespace lholo::inventory {
namespace {

constexpr int kHotbarSlots   = 9;
constexpr int kInventorySlots = 36;
// One refill per this many milliseconds keeps a stack that is consumed by a
// held right-click from flooding the server with transactions.
constexpr std::uint64_t kRestockIntervalMs = 250;

std::atomic_bool     gEnabled{false};
std::atomic_int      gThreshold{6};
std::atomic_uint64_t gLastRestockAt{0};

LocalPlayer* localPlayer() {
    auto client = ll::service::getClientInstance();
    return client ? client->getLocalPlayer() : nullptr;
}

// Server-synced slot exchange expressed as a legacy NormalTransaction: both
// slots swap their items, so the held slot receives the full stack and the
// remains of the old stack travel back into the inventory slot.
void sendInventorySwap(int fromSlot, int toSlot, ItemStack const& fromItem, ItemStack const& toItem) {
    auto transaction = ComplexInventoryTransaction::fromType(
        ComplexInventoryTransaction::Type::NormalTransaction, InventoryTransaction{}
    );
    if (!transaction) return;
    auto& invTx = transaction->mTransaction.get();
    InventorySource const source{
        InventorySourceType::ContainerInventory,
        ContainerID::Inventory,
        InventorySource::InventorySourceFlags::NoFlag
    };
    invTx.addAction(InventoryAction{source, static_cast<uint>(fromSlot), fromItem, toItem});
    invTx.addAction(InventoryAction{source, static_cast<uint>(toSlot), toItem, fromItem});
    InventoryTransactionPacket packet(InventoryTransactionPacketPayload(std::move(transaction), true));
    auto client = ll::service::getClientInstance();
    if (!client) return;
    client->getPacketSender().sendToServer(packet);
}

} // namespace

void setHandRestock(bool enabled) {
    gEnabled.store(enabled, std::memory_order_relaxed);
    gLastRestockAt.store(0, std::memory_order_relaxed);
}

bool isHandRestock() {
    return gEnabled.load(std::memory_order_relaxed);
}

void setRestockThreshold(int threshold) {
    if (threshold < 0) threshold = 0;
    if (threshold > 63) threshold = 63;
    gThreshold.store(threshold, std::memory_order_relaxed);
}

int getRestockThreshold() {
    return gThreshold.load(std::memory_order_relaxed);
}

void tickHandRestock() {
    if (!gEnabled.load(std::memory_order_relaxed)) return;

    std::uint64_t const now = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
    std::uint64_t const last = gLastRestockAt.load(std::memory_order_relaxed);
    if (last != 0 && now - last < kRestockIntervalMs) return;

    LocalPlayer* player = localPlayer();
    if (!player) return;

    auto& inventory = player->getInventory();
    int const selected = player->getSelectedItemSlot();
    if (selected < 0 || selected >= kHotbarSlots) return;

    ItemStack const held = inventory.getItem(selected);
    if (held.isNull() || held.mCount <= 0) return;
    int const threshold = gThreshold.load(std::memory_order_relaxed);
    if (held.mCount > threshold && held.mCount > 0) return;

    // Tools and other damageable single items must never be duplicated by a
    // slot exchange; only stacked consumables are refilled.
    if (held.mCount > 1 && held.mCount >= 64) return;

    int donor = -1;
    ItemStack donorStack;
    for (int slot = kHotbarSlots; slot < kInventorySlots; ++slot) {
        ItemStack const candidate = inventory.getItem(slot);
        if (candidate.isNull() || candidate.mCount <= 0) continue;
        if (candidate.getIdAux() != held.getIdAux()) continue;
        if (candidate.mCount <= held.mCount) continue;
        if (donor < 0 || candidate.mCount > donorStack.mCount) {
            donor = slot;
            donorStack = candidate;
        }
    }
    if (donor < 0) return;

    sendInventorySwap(donor, selected, donorStack, held);
    gLastRestockAt.store(now, std::memory_order_relaxed);
}

} // namespace lholo::inventory
