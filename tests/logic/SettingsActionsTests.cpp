#include "app/SettingsActions.h"
#include "oreui/SettingsProtocol.h"
#include "input/HotkeyCapture.h"
#include "structure/StructureSession.h"
#include "structure/StructureUiState.h"
#include "place/PlaceHelper.h"
#include "place/PlacementState.h"
#include "inventory/HandRestock.h"
#include "mining/MiningHelper.h"
#include "mining/MiningSession.h"
#include "i18n/Translator.h"
#include "nlohmann/json.hpp"
#include <Windows.h>
#include <cstdio>

// Keep the real placement state but replace its game Hook facade for this target.
namespace lholo::place {
void setEnabled(bool v) { detail::PlacementState::getInstance().setEnabled(v); }
bool isEnabled() { return detail::PlacementState::getInstance().enabled(); }
void setRangeEnabled(bool v) { detail::PlacementState::getInstance().setRangeEnabled(v); }
bool isRangeEnabled() { return detail::PlacementState::getInstance().rangeEnabled(); }
void setRangeDestroyEnabled(bool v) { detail::PlacementState::getInstance().setRangeDestroyEnabled(v); }
bool isRangeDestroyEnabled() { return detail::PlacementState::getInstance().rangeDestroyEnabled(); }
static LocalPlacementMode localMode{};
static bool localAvailable{};
void setLocalPlacementMode(LocalPlacementMode mode) { localMode = mode; }
LocalPlacementMode getLocalPlacementMode() { return localMode; }
bool localRangeAvailable() { return localAvailable; }
void setManualMode(bool v) { if (!v) detail::PlacementState::getInstance().resetManualInput(); detail::PlacementState::getInstance().setManualMode(v); }
bool isManualMode() { return detail::PlacementState::getInstance().manualMode(); }
void setPlacementRadius(int v) { detail::PlacementState::getInstance().setRadius(v); }
int getPlacementRadius() { return detail::PlacementState::getInstance().radius(); }
void setLiquidFillRadius(int v) { detail::PlacementState::getInstance().setLiquidFillRadius(v); }
int getLiquidFillRadius() { return detail::PlacementState::getInstance().liquidFillRadius(); }
void setLocalPlacementRadius(int v) { detail::PlacementState::getInstance().setLocalRadius(v); }
int getLocalPlacementRadius() { return detail::PlacementState::getInstance().localRadius(); }
void setLocalPlacementLiquidsDisabled(bool v) { detail::PlacementState::getInstance().setLocalLiquidsDisabled(v); }
bool getLocalPlacementLiquidsDisabled() { return detail::PlacementState::getInstance().localLiquidsDisabled(); }
void setLocalShulkerRestock(bool v) { detail::PlacementState::getInstance().setLocalShulkerRestock(v); }
bool getLocalShulkerRestock() { return detail::PlacementState::getInstance().localShulkerRestock(); }
void setLocalCreativeRestock(bool v) { detail::PlacementState::getInstance().setLocalCreativeRestock(v); }
bool getLocalCreativeRestock() { return detail::PlacementState::getInstance().localCreativeRestock(); }
void setLocalCreativeRestockOverwrite(bool v) { detail::PlacementState::getInstance().setLocalCreativeRestockOverwrite(v); }
bool getLocalCreativeRestockOverwrite() { return detail::PlacementState::getInstance().localCreativeRestockOverwrite(); }
void setAutoPlacementBreakCooldownSeconds(int v) { detail::PlacementState::getInstance().setAutoPlacementBreakCooldownSeconds(v); }
int getAutoPlacementBreakCooldownSeconds() { return detail::PlacementState::getInstance().autoPlacementBreakCooldownSeconds(); }
void setRangeDestroyStepMultiplier(int v) { detail::PlacementState::getInstance().setRangeDestroyStepMultiplier(v); }
int getRangeDestroyStepMultiplier() { return detail::PlacementState::getInstance().rangeDestroyStepMultiplier(); }
void setFillLockBlock(bool v) { detail::PlacementState::getInstance().setFillLockBlock(v); }
bool getFillLockBlock() { return detail::PlacementState::getInstance().fillLockBlock(); }
void setFillWithDestroy(bool v) {
    detail::PlacementState::getInstance().setFillWithDestroy(v);
    if (detail::PlacementState::getInstance().liquidFillMode() != 0)
        detail::PlacementState::getInstance().setRangeDestroyEnabled(v);
}
bool getFillWithDestroy() { return detail::PlacementState::getInstance().fillWithDestroy(); }
void setRangePrecisePlace(bool precise) {
    detail::PlacementState::getInstance().setRangePrecisePlace(precise);
}
bool getRangePrecisePlace() { return detail::PlacementState::getInstance().rangePrecisePlace(); }
void setLiquidFillMode(LiquidFillMode mode) {
    detail::PlacementState::getInstance().setLiquidFillMode(static_cast<int>(mode));
    if (mode == LiquidFillMode::Off) detail::PlacementState::getInstance().setFillLockedBlockName({});
}
LiquidFillMode getLiquidFillMode() {
    switch (detail::PlacementState::getInstance().liquidFillMode()) {
    case 1: return LiquidFillMode::Water;
    case 2: return LiquidFillMode::Lava;
    case 3: return LiquidFillMode::Both;
    default: return LiquidFillMode::Off;
    }
}
}

// Mining assists keep the real MiningSession, but the free-function facade lives
// in MiningHelper.cpp, which installs GameMode hooks and is excluded from this
// target. Mirror it here so SettingsActions links without the hook layer.
namespace lholo::mining {
void setNoBreakDelay(bool v) { detail::MiningSession::getInstance().setNoBreakDelay(v); }
bool isNoBreakDelay() { return detail::MiningSession::getInstance().noBreakDelay(); }
void setMiningSpeed(int v) { detail::MiningSession::getInstance().setMiningSpeed(v); }
int getMiningSpeed() { return detail::MiningSession::getInstance().miningSpeed(); }
} // namespace lholo::mining

// Hand restock state is a plain toggle in the mod; the test target only needs
// the same signature so SettingsActions can round-trip the field.
namespace lholo::inventory {
static bool restockEnabled{};
void setHandRestock(bool v) { restockEnabled = v; }
bool isHandRestock() { return restockEnabled; }
} // namespace lholo::inventory
int runSettingsActionsTests() {
    using namespace lholo;
    using namespace app;
    using F = SettingsField;
    auto& ui = structure::detail::StructureUiState::getInstance();
    auto& session = structure::detail::StructureSession::getInstance();
    int failures{};
    auto check = [&](bool ok, char const* msg) { if (!ok) {++failures; std::fprintf(stderr, "SettingsActionsTests: %s\n", msg);} };
    resetSettingsActions(); ui.resetHotkeys(); ui.setExperimentalConsentGiven(false);
    place::setEnabled(false); place::setManualMode(false); place::setRangeEnabled(false);
    place::setRangeDestroyEnabled(false);
    auto snapshot = getSettingsSnapshot();
    nlohmann::json j{{"id", 1}, {"context", snapshot.context}, {"action", "set"}, {"field", "hudEnabled"}, {"expected", ui.hud().enabled}, {"value", false}};
    check(oreui::parseSettingsIntent(j.dump()).has_value(), "valid HUD boolean");
    auto bad = j; bad["value"] = 1;
    check(!oreui::parseSettingsIntent(bad.dump()), "boolean cannot become integer");
    bad = j; bad["field"] = "uiScale"; check(!oreui::parseSettingsIntent(bad.dump()), "OreUI cannot write legacy ImGui scale");
    bad = j; bad["field"] = "uiScalePercent"; bad["expected"] = 100; bad["value"] = 49;
    check(!oreui::parseSettingsIntent(bad.dump()), "UI scale rejects below 50");
    bad["value"] = 201;
    check(!oreui::parseSettingsIntent(bad.dump()), "UI scale rejects above 200");
    bad["value"] = 1.5;
    check(!oreui::parseSettingsIntent(bad.dump()), "UI scale rejects non-integer");
    bad["value"] = 130;
    check(oreui::parseSettingsIntent(bad.dump()).has_value(), "valid UI scale percent accepted");
    bad = j; bad["field"] = "activeMode"; bad["expected"] = 0; bad["value"] = 7;
    check(oreui::parseSettingsIntent(bad.dump()).has_value(), "range destruction mode accepted");
    bad["value"] = 8;
    check(oreui::parseSettingsIntent(bad.dump()).has_value(), "water fill mode accepted");
    bad["value"] = 9;
    check(oreui::parseSettingsIntent(bad.dump()).has_value(), "lava fill mode accepted");
    bad["value"] = 10;
    check(oreui::parseSettingsIntent(bad.dump()).has_value(), "combined water and lava fill accepted");
    bad["value"] = 11;
    check(!oreui::parseSettingsIntent(bad.dump()), "mode range");
    bad["field"] = "placementRadius"; bad["expected"] = 1; bad["value"] = 18446744073709551615ULL;
    check(!oreui::parseSettingsIntent(bad.dump()), "integer overflow rejected");
    bad["value"] = 1.5; check(!oreui::parseSettingsIntent(bad.dump()), "fraction rejected");
    bad = j; bad["id"] = 9007199254740992ULL; check(!oreui::parseSettingsIntent(bad.dump()), "unsafe id");
    check(!oreui::parseSettingsIntent("{") && !oreui::parseSettingsIntent(std::string(4097, ' ')), "malformed and oversized");
    SettingsIntent i; i.id = 1; i.context = snapshot.context;
    auto apply = [&](F field, SettingsValue value) {
        auto s = getSettingsSnapshot(); i = {}; i.id = s.ack + 1; i.context = s.context; i.field = field;
        i.expected = s.values[static_cast<std::size_t>(field)]; i.value = value;
        check(submitSettingsIntent(i), "queue setting"); return processSettingsActions();
    };
    check(apply(F::HudEnabled, !ui.hud().enabled), "HUD change needs persistence");
    check(apply(F::HudPosition, (ui.hud().position + 1) % 4), "HUD position persisted");
    check(apply(F::WriteHudEnabled, !ui.writeHudEnabled()), "independent write HUD toggle uses saved-settings path");
    check(apply(F::CaptureHudEnabled, !ui.captureHudEnabled()), "independent capture HUD toggle uses saved-settings path");
    check(apply(F::MaterialHudEnabled, !ui.materialHudEnabled()), "material HUD toggle");
    auto conversion = j; conversion["field"] = "materialHudStackConversion"; conversion["expected"] = false; conversion["value"] = true;
    check(oreui::parseSettingsIntent(conversion.dump()).has_value(), "conversion boolean protocol");
    conversion["value"] = 1;
    check(!oreui::parseSettingsIntent(conversion.dump()), "conversion rejects numeric input");
    check(apply(F::MaterialHudStackConversion, true) && ui.materialHudStackConversion(), "conversion persists independently");
    check(apply(F::MaterialHudStackConversion, false) && !ui.materialHudStackConversion(), "conversion can be disabled");
    check(apply(F::MaterialHudMaxItems, 6) && ui.materialHudMaxItems() == 6, "visible item count persists");
    conversion["field"] = "materialHudMaxItems"; conversion["expected"] = 6; conversion["value"] = 0;
    check(!oreui::parseSettingsIntent(conversion.dump()), "zero rows rejected before queueing");
    conversion["value"] = 51;
    check(!oreui::parseSettingsIntent(conversion.dump()), "item limit range enforced");
    conversion["value"] = true;
    check(!oreui::parseSettingsIntent(conversion.dump()), "item count rejects booleans");
    check(apply(F::MaterialHudMaxItems, 5), "restore item limit");
    check(apply(F::UiScalePercent, 130) && ui.uiScalePercent() == 130, "UI scale persists");
    check(apply(F::UiScalePercent, 100) && ui.uiScalePercent() == 100, "restore UI scale");
    check(!apply(F::Mode, 2) && !getSettingsSnapshot().accepted && !place::isEnabled(), "backend refuses mode before consent");
    check(!apply(F::Mode, 4) && !getSettingsSnapshot().accepted && place::getLocalPlacementMode() == place::LocalPlacementMode::Off,
          "singleplayer range requires an eligible local world");
    check(!apply(F::Mode, 5) && !getSettingsSnapshot().accepted && place::getLocalPlacementMode() == place::LocalPlacementMode::Off,
          "singleplayer easy requires an eligible local world");
    check(!apply(F::Mode, 6) && !getSettingsSnapshot().accepted && place::getLocalPlacementMode() == place::LocalPlacementMode::Off,
          "singleplayer manual requires an eligible local world");
    place::localAvailable = true;
    check(!apply(F::Mode, 4) && getSettingsSnapshot().accepted && place::getLocalPlacementMode() == place::LocalPlacementMode::Range && !ui.experimentalConsentGiven(),
          "singleplayer range is a live setting independent of legacy consent");
    check(!apply(F::Mode, 5) && getSettingsSnapshot().accepted && place::getLocalPlacementMode() == place::LocalPlacementMode::Easy
          && !ui.experimentalConsentGiven(), "singleplayer easy replaces range without saving or requiring consent");
    check(!apply(F::Mode, 6) && getSettingsSnapshot().accepted && place::getLocalPlacementMode() == place::LocalPlacementMode::Manual
          && !place::isManualMode() && !ui.experimentalConsentGiven(), "singleplayer manual replaces easy without saving or requiring consent");
    i = {}; snapshot = getSettingsSnapshot(); i.id = snapshot.ack + 1; i.context = snapshot.context;
    i.action = SettingsAction::Consent; i.expected = 6; i.value = 1;
    submitSettingsIntent(i); check(!processSettingsActions() && getSettingsSnapshot().accepted && ui.experimentalConsentGiven() && place::isManualMode()
          && place::getLocalPlacementMode() == place::LocalPlacementMode::Off, "session consent activates legacy mode without saving");
    place::localAvailable = false;
    check(!apply(F::Mode, 3) && getSettingsSnapshot().accepted && place::isRangeEnabled() && !place::isManualMode() && !place::isEnabled(), "live mode mutually exclusive and not persisted");
    check(!apply(F::Mode, 2) && place::isEnabled() && !place::isRangeEnabled(), "easy mode exclusive");
    check(!apply(F::Mode, 0) && !place::isEnabled(), "disable live modes without save");
    check(!apply(F::Mode, 8) && getSettingsSnapshot().accepted && place::getLiquidFillMode() == place::LiquidFillMode::Water
          && !place::isEnabled() && !place::isRangeEnabled(), "water fill mode is exclusive and session-only");
    check(!apply(F::Mode, 9) && place::getLiquidFillMode() == place::LiquidFillMode::Lava, "lava fill replaces water fill");
    check(!apply(F::Mode, 0) && place::getLiquidFillMode() == place::LiquidFillMode::Off, "disabling fill clears the fill lock");
    check(!apply(F::Mode, 8) && place::getLiquidFillMode() == place::LiquidFillMode::Water, "water fill re-enabled");
    check(!apply(F::Mode, 10) && place::getLiquidFillMode() == place::LiquidFillMode::Both,
          "water and lava fill can run together");
    check(!apply(F::Mode, 9) && place::getLiquidFillMode() == place::LiquidFillMode::Lava,
          "selecting one liquid again drops the combined mode");
    check(!apply(F::FillWithDestroy, true) && place::getFillWithDestroy() && !place::isRangeDestroyEnabled(),
          "cleanup switch no longer forces range destruction");
    check(!apply(F::Mode, 0) && place::getLiquidFillMode() == place::LiquidFillMode::Off,
          "disabling fill leaves range destruction alone");
    check(!apply(F::Mode, 7) && place::isRangeDestroyEnabled(), "range destruction switch works on its own");
    check(!apply(F::Mode, 8) && place::getLiquidFillMode() == place::LiquidFillMode::Water
          && place::isRangeDestroyEnabled(),
          "enabling fill keeps range destruction running");
    check(!apply(F::Mode, 0) && place::getLiquidFillMode() == place::LiquidFillMode::Off
          && place::isRangeDestroyEnabled(),
          "disabling fill does not stop range destruction");
    check(!apply(F::FillWithDestroy, false) && !place::getFillWithDestroy(), "fill destruction can be turned off");
    check(!apply(F::RangePrecisePlace, true) && place::getRangePrecisePlace(), "precise range placement is session-only");
    check(!apply(F::RangePrecisePlace, false) && !place::getRangePrecisePlace(), "precise range placement can be turned off");
    place::setPlacementRadius(4);
    check(!apply(F::Radius, 2) && getSettingsSnapshot().accepted && place::getPlacementRadius() == 2, "legacy radius is session-only");
    place::setLiquidFillRadius(4);
    check(!apply(F::LiquidFillRadius, 6) && place::getLiquidFillRadius() == 6 && place::getPlacementRadius() == 2,
          "liquid fill radius is independent of placement radius");
    bad = j; bad["field"] = "liquidFillRadius"; bad["expected"] = 6; bad["value"] = 0;
    check(!oreui::parseSettingsIntent(bad.dump()), "liquid fill radius rejects zero");
    bad["value"] = 11;
    check(!oreui::parseSettingsIntent(bad.dump()), "liquid fill radius rejects values above ten");
    check(!apply(F::LocalCreativeRestock, true) && getSettingsSnapshot().accepted && place::getLocalCreativeRestock(), "creative restock is session-only");
    check(!place::getLocalCreativeRestockOverwrite() && !std::get<bool>(getSettingsSnapshot().values[static_cast<std::size_t>(F::LocalCreativeRestockOverwrite)]),
          "creative restock overwrite defaults off");
    check(!apply(F::LocalCreativeRestockOverwrite, true) && getSettingsSnapshot().accepted && place::getLocalCreativeRestockOverwrite(),
          "creative restock overwrite can be enabled without saving");
    check(!apply(F::LocalCreativeRestockOverwrite, false) && getSettingsSnapshot().accepted && !place::getLocalCreativeRestockOverwrite(),
          "creative restock overwrite can be disabled without saving");
    check(!apply(F::LocalShulkerRestock, true) && getSettingsSnapshot().accepted && place::getLocalShulkerRestock(), "shulker restock is session-only");
    check(!apply(F::LocalLiquidsDisabled, false) && getSettingsSnapshot().accepted && !place::getLocalPlacementLiquidsDisabled(), "liquid toggle is session-only");
    check(!apply(F::LocalRadius, 64) && getSettingsSnapshot().accepted && place::getLocalPlacementRadius() == 64 && place::getPlacementRadius() == 2,
          "singleplayer radius is independent and session-only");
    place::setAutoPlacementBreakCooldownSeconds(10);
    check(!apply(F::Cooldown, 31) && getSettingsSnapshot().accepted && place::getAutoPlacementBreakCooldownSeconds() == 31, "cooldown is session-only");
    auto originalLanguage = std::string{i18n::languagePreferenceCode()};
    auto target = i18n::languageCode(i18n::language()) == "en_US" ? "zh_CN" : "en_US";
    check(apply(F::Language, std::string{target}) && i18n::languageCode(i18n::language()) == target, "stable locale code applied");
    check(!apply(F::Language, std::string{"not_a_locale"}) && !getSettingsSnapshot().accepted, "unknown language rejected");
    check(apply(F::Language, std::string{i18n::kFollowGameLanguageCode}) && i18n::followsGameLanguage(),
          "follow-game preference accepted");
    i18n::setLanguageByCode(originalLanguage);
    auto command = [&](SettingsAction action, std::size_t slot = 0) {
        auto s = getSettingsSnapshot(); i = {}; i.id = s.ack + 1; i.context = s.context; i.action = action;
        i.slot = slot; i.hotkeysRevision = s.hotkeysRevision; check(submitSettingsIntent(i), "queue hotkey action"); return processSettingsActions();
    };
    auto const resetPosition = lholo::oreui::parseSettingsIntent(R"({"id":1,"context":0,"action":"resetPauseMenuButtonPosition"})");
    check(resetPosition && resetPosition->action == SettingsAction::ResetPauseMenuButtonPosition, "position reset does not require a hotkey revision");
    auto const previousButtonSettings = ui.pauseMenuButtonSettings();
    ui.setPauseMenuButtonSettings({false, settings::PauseMenuButtonPosition{0.18f, 0.82f}});
    check(apply(F::PauseMenuButtonLocked, true) && ui.pauseMenuButtonSettings().locked
        && ui.pauseMenuButtonSettings().position.has_value(), "locking keeps the custom pause button position");
    check(apply(F::PauseMenuButtonEnabled, false) && !ui.pauseMenuButtonSettings().enabled
        && ui.pauseMenuButtonSettings().locked && ui.pauseMenuButtonSettings().position.has_value(), "disabling keeps the lock and custom position");
    check(command(SettingsAction::ResetPauseMenuButtonPosition) && getSettingsSnapshot().accepted
        && !ui.pauseMenuButtonSettings().enabled && ui.pauseMenuButtonSettings().locked
        && !ui.pauseMenuButtonSettings().position, "reset keeps enabled and locked preferences and clears the position");
    check(!command(SettingsAction::ResetPauseMenuButtonPosition) && getSettingsSnapshot().accepted, "repeated reset is an accepted no-op");
    ui.setPauseMenuButtonSettings(previousButtonSettings);
    auto const previousPageSlot = input::hotkeyIndex(input::HotkeyId::MaterialHudPreviousPage);
    auto const nextPageSlot = input::hotkeyIndex(input::HotkeyId::MaterialHudNextPage);
    check(ui.hotkey(previousPageSlot).key == 0 && ui.hotkey(nextPageSlot).key == 0, "paging defaults are unbound");
    command(SettingsAction::BeginCapture, previousPageSlot); input::captureHotkeyKey('J', 2);
    check(ui.hotkey(previousPageSlot).key == 'J' && ui.hotkey(previousPageSlot).modifiers == 2, "previous page uses native capture");
    command(SettingsAction::BeginCapture, nextPageSlot); input::captureHotkeyKey('J', 2);
    check(ui.hotkey(nextPageSlot).key == 'J' && ui.hotkey(previousPageSlot).key == 0, "page bindings share duplicate handling");
    check(ui.tryPressHotkey(nextPageSlot) && !ui.tryPressHotkey(nextPageSlot), "held page binding triggers once");
    ui.resetHotkeyState();
    command(SettingsAction::ResetHotkey, nextPageSlot);
    check(ui.hotkey(nextPageSlot).key == 0 && ui.hotkey(nextPageSlot).modifiers == 0, "reset page binding restores unbound default");
    check(!command(SettingsAction::BeginCapture, 8) && input::hotkeyCaptureActive(), "capture is live session state");
    auto before = ui.hotkey(8);
    check(!input::captureHotkeyKey(VK_F11, 0) && input::hotkeyCaptureActive(), "F11 belongs to game");
    input::captureHotkeyKey(VK_CONTROL, 1);
    check(input::hotkeyCaptureActive(), "modifier alone does not bind");
    input::captureHotkeyKey(VK_ESCAPE, 0);
    check(!input::hotkeyCaptureActive() && ui.hotkey(8).key == before.key, "Escape cancels without editing");
    command(SettingsAction::BeginCapture, 8); input::captureHotkeyKey('M', 2);
    check(ui.hotkey(8).key == 'M' && ui.hotkey(0).key == 0, "captured duplicate clears existing owner");
    command(SettingsAction::BeginCapture, 8); input::captureHotkeyKey(VK_BACK, 0);
    check(ui.hotkey(8).key == 0 && !input::hotkeyCaptureActive(), "Backspace clears binding");
    command(SettingsAction::BeginCapture, 7); input::captureHotkeyKey(VK_XBUTTON1, 1);
    check(ui.hotkey(7).key == VK_XBUTTON1 && ui.hotkey(7).modifiers == 1, "mouse side button captured with modifier");
    ui.setAltWheelOffsetEnabled(false); command(SettingsAction::ResetHotkeys);
    check(ui.hotkey(0).key == 'M' && ui.hotkey(0).modifiers == 2 && ui.altWheelOffsetEnabled(), "native defaults restore bindings and Alt wheel");
    command(SettingsAction::BeginCapture, 1); requestHotkeyCaptureCancel(); processSettingsActions();
    check(!input::hotkeyCaptureActive(), "leaving hotkey page cancels capture");
    snapshot = getSettingsSnapshot(); i = {}; i.id = snapshot.ack + 1; i.context = snapshot.context;
    i.action = SettingsAction::ClearHotkey; i.hotkeysRevision = snapshot.hotkeysRevision;
    submitSettingsIntent(i); ui.setHotkey(0, 'Q', 1);
    check(!processSettingsActions() && !getSettingsSnapshot().accepted && ui.hotkey(0).key == 'Q', "stale hotkey revision cannot overwrite external edit");
    i = {}; snapshot = getSettingsSnapshot(); i.id = snapshot.ack + 1; i.context = snapshot.context;
    i.field = F::HudEnabled; i.expected = ui.hud().enabled; i.value = !ui.hud().enabled;
    submitSettingsIntent(i); (void)session.beginFileLoad({});
    check(!processSettingsActions() && !getSettingsSnapshot().accepted, "context change rejects stale settings");
    resetSettingsActions(); ui.resetHotkeys(); ui.resetHotkeyState();
    requestHudLayoutEdit();
    check(consumeHudLayoutEditRequest() && !consumeHudLayoutEditRequest(), "HUD layout command is consumed once by the application frame");
    requestHudLayoutEdit(); resetSettingsActions();
    check(!consumeHudLayoutEditRequest(), "closing settings clears unconsumed HUD layout command");
    std::printf("SettingsActionsTests: %d failures\n", failures); return failures;
}
