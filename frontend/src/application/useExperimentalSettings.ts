import {useEffect, useState} from 'react';
import type {SettingsControls} from './useSettings';
export type AssistedPlacementMode = 'manual' | 'easy' | 'range' | 'destroy' | 'waterFill' | 'lavaFill';
export type ExperimentalConsentTarget = 'view' | AssistedPlacementMode | null;
type RangeField = 'placementRadius' | 'liquidFillRadius' | 'localPlacementRadius' | 'autoPlacementCooldown';
// Legacy session mode ids. 4-6 are reserved for the singleplayer local
// placement modes, range destruction uses 7 and liquid fill uses 8-9.
const modeNumbers: Record<AssistedPlacementMode, number> = {manual: 1, easy: 2, range: 3, destroy: 7, waterFill: 8, lavaFill: 9};
const numberModes: Record<number, AssistedPlacementMode> = {1: 'manual', 2: 'easy', 3: 'range', 7: 'destroy', 8: 'waterFill', 9: 'lavaFill'};
export function useExperimentalSettings(settings: SettingsControls) {
  const [pendingConsentFeature, setModal] = useState<ExperimentalConsentTarget>(null);
  const [text, setText] = useState<Partial<Record<RangeField, string>>>({});
  useEffect(() => { setModal(null); setText({}); }, [settings.state?.context]);
  useEffect(() => {
    if (settings.state?.consent && !settings.pending) setModal(null);
    if (settings.state && !settings.state.accepted && !settings.pending) setText({});
  }, [settings.state, settings.pending]);
  const activeNumber = settings.state?.values.activeMode ?? 0;
  const experimentalConsent = settings.state?.consent ?? false;
  const activeMode = numberModes[activeNumber] ?? null;
  // Water and lava fill can be enabled together (mode 10), so the two checkboxes
  // read their own flags instead of comparing against one active mode.
  const fillWaterEnabled = activeNumber === 8 || activeNumber === 10;
  const fillLavaEnabled = activeNumber === 9 || activeNumber === 10;
  const toggleFill = (liquid: 'water' | 'lava', checked: boolean) => {
    if (!settings.canCommand) return;
    const feature: AssistedPlacementMode = liquid === 'water' ? 'waterFill' : 'lavaFill';
    if (checked && !experimentalConsent) { setModal(feature); return; }
    const water = liquid === 'water' ? checked : fillWaterEnabled;
    const lava = liquid === 'lava' ? checked : fillLavaEnabled;
    settings.change('activeMode', water && lava ? 10 : water ? 8 : lava ? 9 : 0);
  };
  const toggleMode = (mode: AssistedPlacementMode, checked: boolean) => {
    if (!settings.canCommand) return;
    if (checked && !experimentalConsent) { setModal(mode); return; }
    settings.change('activeMode', checked ? modeNumbers[mode] : 0);
  };
  const confirmConsent = () => {
    if (pendingConsentFeature && settings.canCommand)
      settings.command('consent', undefined, pendingConsentFeature === 'view' ? 0 : modeNumbers[pendingConsentFeature]);
  };
  const maximum = (field: string) => field === 'placementRadius' || field === 'liquidFillRadius' ? 10 : field === 'localPlacementRadius' ? 64 : 60;
  const minimum = (field: string) => field === 'autoPlacementCooldown' ? 0 : 1;
  const edit = (field: RangeField, value: string) => {
    setText(previous => ({...previous, [field]: value}));
    const n = /^-?\d+$/.test(value.trim()) ? Number(value) : NaN;
    if (Number.isFinite(n)) settings.change(field, Math.max(minimum(field), Math.min(maximum(field), n)));
  };
  const commit = (field: RangeField) => setText(previous => {
    const next = {...previous}; delete next[field]; return next;
  });
  const step = (field: RangeField, delta: number) => {
    commit(field);
    settings.change(field, Math.max(minimum(field), Math.min(maximum(field), settings.values[field] + delta)));
  };
  const rangeDestroyStepMultiplier = settings.values.rangeDestroyStepMultiplier;
  const cycleRangeDestroyStepMultiplier = () => {
    const values = [1, 2, 4, 8, 16, 32];
    const index = Math.max(0, values.indexOf(rangeDestroyStepMultiplier));
    settings.change('rangeDestroyStepMultiplier', values[(index + 1) % values.length]);
  };
  return {ready: settings.ready, canCommand: settings.canCommand, experimentalConsent, activeMode, pendingConsentFeature,
    fillWaterEnabled, fillLavaEnabled, toggleFill,
    localRangeAvailable: settings.state?.localRangeAvailable ?? false,
    localRangeEnabled: activeNumber === 4,
    localEasyEnabled: activeNumber === 5,
    localManualEnabled: activeNumber === 6,
    toggleLocalManual: (checked: boolean) => settings.change('activeMode', checked ? 6 : 0),
    toggleLocalEasy: (checked: boolean) => settings.change('activeMode', checked ? 5 : 0),
    localShulkerRestock: settings.values.localShulkerRestock,
    setLocalShulkerRestock: (checked: boolean) => settings.change('localShulkerRestock', checked),
    localCreativeRestock: settings.values.localCreativeRestock,
    setLocalCreativeRestock: (checked: boolean) => settings.change('localCreativeRestock', checked),
    localCreativeRestockOverwrite: settings.values.localCreativeRestockOverwrite,
    setLocalCreativeRestockOverwrite: (checked: boolean) => settings.change('localCreativeRestockOverwrite', checked),
    localLiquidsDisabled: settings.values.localPlacementLiquidsDisabled,
    setLocalLiquidsDisabled: (checked: boolean) => settings.change('localPlacementLiquidsDisabled', checked),
    rangeDestroyStepMultiplier,
    cycleRangeDestroyStepMultiplier,
    fillLockBlock: settings.values.fillLockBlock,
    setFillLockBlock: (checked: boolean) => settings.change('fillLockBlock', checked),
    fillWithDestroy: settings.values.fillWithDestroy,
    setFillWithDestroy: (checked: boolean) => settings.change('fillWithDestroy', checked),
    rangePrecisePlace: settings.values.rangePrecisePlace,
    setRangePrecisePlace: (checked: boolean) => settings.change('rangePrecisePlace', checked),
    miningNoBreakDelay: settings.values.miningNoBreakDelay,
    setMiningNoBreakDelay: (checked: boolean) => settings.change('miningNoBreakDelay', checked),
    miningSpeed4x: settings.values.miningSpeed4x,
    setMiningSpeed4x: (checked: boolean) => settings.change('miningSpeed4x', checked),
    handRestock: settings.values.handRestock,
    setHandRestock: (checked: boolean) => settings.change('handRestock', checked),
    toggleLocalRange: (checked: boolean) => settings.change('activeMode', checked ? 4 : 0),
    openInfoModal: () => setModal('view'), closeModal: () => setModal(null), confirmConsent, toggleMode,
    radius: (field: 'placementRadius' | 'liquidFillRadius' | 'localPlacementRadius') => ({
      text: text[field] ?? String(settings.values[field]),
      edit: (value: string) => edit(field, value),
      commit: () => commit(field),
      step: (delta: number) => step(field, delta),
    }),
    autoPlacementCooldown: {text: text.autoPlacementCooldown ?? String(settings.values.autoPlacementCooldown)},
    editAutoPlacementCooldown: (v: string) => edit('autoPlacementCooldown', v), commitAutoPlacementCooldown: () => commit('autoPlacementCooldown'),
    stepAutoPlacementCooldown: (d: number) => step('autoPlacementCooldown', d)};
}
export type ExperimentalSettingsControls = ReturnType<typeof useExperimentalSettings>;
