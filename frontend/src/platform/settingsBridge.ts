export interface SettingsValues {
  writeHudEnabled: boolean;
  captureHudEnabled: boolean;
  hudEnabled: boolean; hudPosition: number; hudShowFileName: boolean; hudShowLayer: boolean;
  hudShowOverallProgress: boolean; hudShowProgress: boolean; hudShowProjectedBlockName: boolean;
  hudShowWrongState: boolean; hudShowWrongType: boolean; hudShowExtraBlocks: boolean;
  materialHudEnabled: boolean; materialHudStackConversion: boolean; materialHudMaxItems: number; materialHudPosition: number; altWheelOffsetEnabled: boolean;
  placementRadius: number; localPlacementRadius: number; localPlacementLiquidsDisabled: boolean; localShulkerRestock: boolean; localCreativeRestock: boolean; localCreativeRestockOverwrite: boolean; autoPlacementCooldown: number; activeMode: number; language: string; uiScalePercent: number; pauseMenuButtonLocked: boolean; pauseMenuButtonEnabled: boolean; rangeDestroyStepMultiplier: number; fillLockBlock: boolean; fillWithDestroy: boolean; rangePrecisePlace: boolean; rangeSilentMaterial: boolean;
  miningNoBreakDelay: boolean; miningSpeed4x: boolean; miningAutoTool: boolean; handRestock: boolean;
}
export type SettingsField = keyof SettingsValues;
export interface SettingsHotkey {slot: number; labelKey: string; groupKey: string; key: number; modifiers: number; capturing: boolean; display: string}
export interface SettingsState {
  values: SettingsValues; hotkeys: SettingsHotkey[]; languages: {code: string; name: string}[];
  consent: boolean; localRangeAvailable: boolean; context: number; ack: number; accepted: boolean; hotkeysRevision: number;
}
export type SettingsCommand = 'capture' | 'clearHotkey' | 'resetHotkey' | 'resetHotkeys' | 'consent' | 'resetPauseMenuButtonPosition';
export interface SettingsIntent {
  id: number; context: number; action: 'set' | SettingsCommand; field?: SettingsField;
  expected?: boolean | number | string; value?: boolean | number | string; slot?: number; hotkeysRevision?: number;
}
export interface SettingsBridge {
  subscribeSettings(listener: (state: SettingsState) => void): () => void;
  settings(intent: SettingsIntent): void;
  cancelHotkeyCapture(): void;
}
export function parseSettings(payload: string): SettingsState {
  const s = JSON.parse(payload), v = s?.values;
  const integer = (n: unknown, low: number, high: number) => typeof n === 'number' && Number.isInteger(n) && n >= low && n <= high;
  const stepMultiplier = (n: unknown) => n === 1 || n === 2 || n === 4 || n === 8 || n === 16 || n === 32;
  const id = (n: unknown) => typeof n === 'number' && Number.isSafeInteger(n) && n >= 0;
  const boolFields = ['pauseMenuButtonEnabled', 'pauseMenuButtonLocked', 'writeHudEnabled', 'captureHudEnabled', 'localPlacementLiquidsDisabled', 'localShulkerRestock', 'localCreativeRestock', 'localCreativeRestockOverwrite', 'hudEnabled', 'hudShowFileName', 'hudShowLayer', 'hudShowOverallProgress', 'hudShowProgress',
    'hudShowProjectedBlockName', 'hudShowWrongState', 'hudShowWrongType', 'hudShowExtraBlocks', 'materialHudEnabled', 'materialHudStackConversion', 'altWheelOffsetEnabled', 'fillLockBlock', 'fillWithDestroy', 'rangePrecisePlace', 'rangeSilentMaterial', 'miningNoBreakDelay', 'miningSpeed4x', 'miningAutoTool', 'handRestock'];
  // The native side owns this value; normalize an unexpected one instead of
  // rejecting the whole snapshot, which would leave every settings panel disabled.
  if (v && !stepMultiplier(v.rangeDestroyStepMultiplier)) v.rangeDestroyStepMultiplier = 2;
  if (!v || !boolFields.every(k => typeof v[k] === 'boolean') || !integer(v.hudPosition, 0, 3)
    || !integer(v.materialHudMaxItems, 1, 50) || !integer(v.materialHudPosition, 0, 3) || !integer(v.placementRadius, 1, 10)
    || !integer(v.localPlacementRadius, 1, 64)
    || !integer(v.autoPlacementCooldown, 0, 60) || !integer(v.activeMode, 0, 9) || typeof v.language !== 'string'
    || !stepMultiplier(v.rangeDestroyStepMultiplier)
    || !integer(v.uiScalePercent, 50, 200)
    || !id(s.context) || !id(s.ack) || !id(s.hotkeysRevision) || typeof s.accepted !== 'boolean' || typeof s.consent !== 'boolean' || typeof s.localRangeAvailable !== 'boolean'
    || !Array.isArray(s.languages) || !s.languages.length || !s.languages.every((l: any) => l && typeof l.code === 'string' && !!l.code && typeof l.name === 'string')
    || new Set(s.languages.map((l: any) => l.code)).size !== s.languages.length || !s.languages.some((l: any) => l.code === v.language)
    || !Array.isArray(s.hotkeys) || !s.hotkeys.length || s.hotkeys.length > 256
    || !s.hotkeys.every((b: any, n: number) => b && b.slot === n && typeof b.labelKey === 'string' && typeof b.groupKey === 'string' && !!b.groupKey
      && integer(b.key, 0, 255) && integer(b.modifiers, 0, 7) && typeof b.capturing === 'boolean' && typeof b.display === 'string')
    || s.hotkeys.filter((b: any) => b.capturing).length > 1) throw new Error('Invalid LHolo settings state');
  return s as SettingsState;
}
export const settingsBridge: SettingsBridge = {
  subscribeSettings(listener) {
    const receive = (payload: string) => {
      try { listener(parseSettings(payload)); } catch (error) { console.error(error); }
    };
    window.engine.on('lholo:settings', receive);
    return () => window.engine.off('lholo:settings', receive);
  },
  settings(intent) {
    window.engine.trigger('facet:discard', 'lholo.settings.intent');
    window.engine.trigger('facet:request', 'lholo.settings.intent', 'lholo.settings.intent', {request: JSON.stringify(intent)});
  },
  cancelHotkeyCapture() {
    const name = 'lholo.hotkeys.cancel';
    let hash = 0;
    for (let n = 0; n < name.length; ++n) hash = (name.charCodeAt(n) + (hash << 5) - hash) >>> 0;
    window.engine.trigger('query:subscribe/' + name, hash);
  },
};
