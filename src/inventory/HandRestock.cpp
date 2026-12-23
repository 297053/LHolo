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

constexpr int kHotbarSlots    = 9;
constexpr int kInventorySlots = 36;
// One refill per this many milliseconds so a rejected exchange is not resent
// every frame.
constexpr std::uint64_t kRestockIntervalMs = 250;

std::atomic_bool     gEnabled{false};
std::atomic_uint64_t gLastRestockAt{0};

// Identity of the last item seen in the selected slot. A stack that is fully
// used up leaves an empty slot, so the item id must be remembered to know what
// to refill.
int  gLastSlot{-1};
int  gLastItemIdAux{0};
bool gLastWasEmpty{false};

LocalPlayer* localPlayer() {
    auto client = ll::service::getClientInstance();
    return client ? client->getLocalPlayer() : nullptr;
}

// Server-synced slot exchange expressed as a legacy NormalTransaction: the two
// slots swap their contents, so an empty hand slot receives the full inventory
// stack and the inventory slot is left empty.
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
    gLastSlot = -1;
    gLastItemIdAux = 0;
    gLastWasEmpty = false;
}

bool isHandRestock() {
    return gEnabled.load(std::memory_order_relaxed);
}

void tickHandRestock() {
    if (!gEnabled.load(std::memory_order_relaxed)) return;

    LocalPlayer* player = localPlayer();
    if (!player) return;

    auto& inventory = player->getInventory();
    int const selected = player->getSelectedItemSlot();
    if (selected < 0 || selected >= kHotbarSlots) return;

    ItemStack const held = inventory.getItem(selected);
    if (!held.isNull() && held.mCount > 0) {
        // Remember what is held so the moment it runs out we still know which
        // item to refill.
        gLastSlot      = selected;
        gLastItemIdAux = held.getIdAux();
        gLastWasEmpty  = false;
        return;
    }

    // The selected slot is empty now. Only refill when it just ran out of the
    // item we were tracking, not when the player deliberately switched to an
    // empty slot.
    if (gLastWasEmpty || gLastItemIdAux == 0 || selected != gLastSlot) return;

    std::uint64_t const now = static_cast<std::uint64_t>(
        std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()
        ).count()
    );
    std::uint64_t const last = gLastRestockAt.load(std::memory_order_relaxed);
    if (last != 0 && now - last < kRestockIntervalMs) return;
    gLastRestockAt.store(now, std::memory_order_relaxed);

    int donor = -1;
    ItemStack donorStack;
    for (int slot = kHotbarSlots; slot < kInventorySlots; ++slot) {
        ItemStack const candidate = inventory.getItem(slot);
        if (candidate.isNull() || candidate.mCount <= 0) continue;
        if (candidate.getIdAux() != gLastItemIdAux) continue;
        if (donor < 0 || candidate.mCount > donorStack.mCount) {
            donor = slot;
            donorStack = candidate;
        }
    }
    if (donor < 0) {
        // Nothing to refill with; wait until the player picks something else or
        // stores more of the item.
        gLastWasEmpty = true;
        return;
    }

    sendInventorySwap(donor, selected, donorStack, ItemStack{});
    // The hand slot fills on the next tick; until then do not resend.
    gLastWasEmpty = true;
}

} // namespace lholo::inventory
