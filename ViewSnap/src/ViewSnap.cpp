// ViewSnap - Stepped camera rotation for Minecraft Bedrock Windows
// 独立客户端模组：不依赖 LHolo 投影模组。

#include "ll/api/memory/Hook.h"
#include "ll/api/mod/NativeMod.h"
#include "ll/api/mod/RegisterHelper.h"
#include "ll/api/service/Bedrock.h"
#include "mc/client/game/ClientInstance.h"
#include "mc/client/game/ClientInstanceState.h"
#include "mc/client/player/LocalPlayer.h"
#include "mc/deps/core/math/Vec2.h"

#include <Windows.h>

#include <atomic>
#include <cmath>

namespace viewsnap {
namespace {

std::atomic_bool enabled{};
std::atomic_int  stepDegrees{90};

// 镜头实际写入值与内部累计的原始朝向分开保存：画面停在刻度上，输入仍然累计，
// 跨过半个刻度后才跳到下一档，避免被吸回导致转不动。
bool  tracking{};
float virtualYaw{};
float writtenYaw{};

bool toggleHeld{};
bool stepHeld{};

float wrapYaw(float yaw) {
    while (yaw >= 180.0f) yaw -= 360.0f;
    while (yaw < -180.0f) yaw += 360.0f;
    return yaw;
}

float snapYaw(float yaw, int step) {
    return wrapYaw(static_cast<float>(std::lround(yaw / static_cast<float>(step)) * step));
}

void logState() {
    if (auto* mod = ll::mod::NativeMod::current()) {
        mod->getLogger().info(
            "ViewSnap {}, step {} degrees", enabled.load() ? "enabled" : "disabled", stepDegrees.load()
        );
    }
}

void tick() {
    // F8 开关；F9 在 90°/45° 之间切换档位。
    bool const toggleDown = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
    if (toggleDown && !toggleHeld) {
        enabled = !enabled.load();
        tracking = false;
        logState();
    }
    toggleHeld = toggleDown;

    bool const stepDown = (GetAsyncKeyState(VK_F9) & 0x8000) != 0;
    if (stepDown && !stepHeld) {
        stepDegrees = stepDegrees.load() == 90 ? 45 : 90;
        tracking = false;
        logState();
    }
    stepHeld = stepDown;

    if (!enabled.load(std::memory_order_acquire)) {
        tracking = false;
        return;
    }
    auto client = ll::service::getClientInstance();
    if (!client || client->$getClientInstanceState() != ClientInstanceState::Playing) {
        tracking = false;
        return;
    }
    auto* player = client->getLocalPlayer();
    if (!player) {
        tracking = false;
        return;
    }

    auto const rotation = player->getRotation();
    float const currentYaw = rotation.y;
    if (!tracking) {
        virtualYaw = writtenYaw = currentYaw;
        tracking = true;
    }

    virtualYaw = wrapYaw(virtualYaw + wrapYaw(currentYaw - writtenYaw));
    float const snapped = snapYaw(virtualYaw, stepDegrees.load(std::memory_order_relaxed));
    if (std::fabs(wrapYaw(currentYaw - snapped)) > 0.001f) {
        // 只量化水平朝向，保留当前俯仰角，低头/抬头不受影响。
        player->setRot(Vec2{rotation.x, snapped});
    }
    writtenYaw = snapped;
}

LL_TYPE_INSTANCE_HOOK(
    ViewSnapClientUpdate,
    ll::memory::HookPriority::Normal,
    ClientInstance,
    &ClientInstance::$update,
    bool,
    bool isInitFinished,
    bool allowGameUpdate
) {
    auto const result = origin(isInitFinished, allowGameUpdate);
    auto client = ll::service::getClientInstance();
    if (client && &client.get() == this) tick();
    return result;
}

} // namespace

class ViewSnapMod {
public:
    static ViewSnapMod& getInstance();

    ViewSnapMod(ViewSnapMod const&)            = delete;
    ViewSnapMod(ViewSnapMod&&)                 = delete;
    ViewSnapMod& operator=(ViewSnapMod const&) = delete;
    ViewSnapMod& operator=(ViewSnapMod&&)      = delete;

    bool load();
    bool enable();
    bool disable();
    bool unload();

private:
    ViewSnapMod();

    ll::mod::NativeMod& mSelf;
};

ViewSnapMod& ViewSnapMod::getInstance() {
    static ViewSnapMod instance;
    return instance;
}

ViewSnapMod::ViewSnapMod() : mSelf(*ll::mod::NativeMod::current()) {}

bool ViewSnapMod::load() { return true; }

bool ViewSnapMod::enable() {
    if (ViewSnapClientUpdate::hook() != 0) {
        mSelf.getLogger().error("Failed to hook ClientInstance::update");
        return false;
    }
    mSelf.getLogger().info("ViewSnap loaded. F8 toggles snapping, F9 switches 90/45 degree steps.");
    return true;
}

bool ViewSnapMod::disable() {
    ViewSnapClientUpdate::unhook();
    tracking = false;
    return true;
}

bool ViewSnapMod::unload() { return true; }

} // namespace viewsnap

LL_REGISTER_MOD(viewsnap::ViewSnapMod, viewsnap::ViewSnapMod::getInstance());
