import type { z } from 'zod';

import type { CommandType, Reading, ThermoEvent, WithId } from './schema';

export const OFFLINE_AFTER_MS = 30_000;
export const COMMAND_CONFIRMATION_TIMEOUT_MS = 15_000;
export const CLOCK_SKEW_TOLERANCE_MS = 5_000;
export const HISTORY_GAP_MS = 120_000;

export function isHistoryGap(previousTs: number, currentTs: number): boolean {
  return currentTs - previousTs > HISTORY_GAP_MS;
}

const CONFIRMING_EVENT: Record<CommandType, { type: ThermoEvent['type']; detailPrefix: string }> = {
  UNLOCK: { type: 'REMOTE_UNLOCK', detailPrefix: '' },
  SILENCE: { type: 'BUZZER_SILENCED', detailPrefix: '' },
  USE_COLD_CHAIN: { type: 'PROFILE_CHANGED', detailPrefix: 'COLD_CHAIN' },
  USE_CONTROLLED_ROOM: { type: 'PROFILE_CHANGED', detailPrefix: 'CONTROLLED_ROOM' },
};

export function confirmsCommand(event: ThermoEvent, command: CommandType, sentAtMs: number): boolean {
  const expected = CONFIRMING_EVENT[command];
  return (
    event.type === expected.type &&
    event.detail.startsWith(expected.detailPrefix) &&
    event.ts >= sentAtMs - CLOCK_SKEW_TOLERANCE_MS
  );
}

export type ThermoStatus = 'ok' | 'alarm' | 'out_of_range' | 'offline' | 'unknown';

export function isOffline(reading: Reading | null, nowMs: number): boolean {
  return reading === null || nowMs - reading.ts > OFFLINE_AFTER_MS;
}

export function isInRange(reading: Pick<Reading, 't_in' | 'safe_min' | 'safe_max'>): boolean {
  return reading.t_in !== null && reading.t_in >= reading.safe_min && reading.t_in <= reading.safe_max;
}

export function thermoStatus(reading: Reading | null, nowMs: number): ThermoStatus {
  if (reading === null) return 'unknown';
  if (isOffline(reading, nowMs)) return 'offline';
  if (reading.alarm) return 'alarm';
  return isInRange(reading) ? 'ok' : 'out_of_range';
}

export function timeInRangePercent(readings: readonly Reading[]): number | null {
  if (readings.length < 2) return null;
  const ordered = [...readings].sort((a, b) => a.ts - b.ts);
  let observed = 0;
  let inRange = 0;
  for (let index = 1; index < ordered.length; index += 1) {
    const previous = ordered[index - 1];
    const current = ordered[index];
    if (previous === undefined || current === undefined) continue;
    if (isHistoryGap(previous.ts, current.ts)) continue;
    const elapsed = current.ts - previous.ts;
    observed += elapsed;
    if (isInRange(previous)) inRange += elapsed;
  }
  return observed > 0 ? (inRange * 100) / observed : null;
}

export interface TemperatureSpan {
  min: number;
  max: number;
  mean: number;
}

export function temperatureSpan(readings: readonly Reading[]): TemperatureSpan | null {
  const values = readings.map((reading) => reading.t_in).filter((value): value is number => value !== null);
  if (values.length === 0) return null;
  const total = values.reduce((sum, value) => sum + value, 0);
  return { min: Math.min(...values), max: Math.max(...values), mean: total / values.length };
}

export function missingSequenceCount(readings: readonly Reading[]): number {
  const ordered = [...readings].sort((a, b) => a.ts - b.ts);
  let missing = 0;
  for (let index = 1; index < ordered.length; index += 1) {
    const previous = ordered[index - 1];
    const current = ordered[index];
    if (previous && current && current.seq > previous.seq) missing += current.seq - previous.seq - 1;
  }
  return missing;
}

export function parseCollection<Schema extends z.ZodType>(
  schema: Schema,
  value: unknown,
): WithId<z.infer<Schema>>[] {
  if (value === null || typeof value !== 'object') return [];
  return Object.entries(value as Record<string, unknown>)
    .sort(([a], [b]) => (a < b ? -1 : a > b ? 1 : 0))
    .flatMap(([id, entry]) => {
      const parsed = schema.safeParse(entry);
      return parsed.success ? [{ ...(parsed.data as object), id } as WithId<z.infer<Schema>>] : [];
    });
}

export function toCsv(columns: readonly string[], rows: readonly Record<string, unknown>[]): string {
  const escape = (value: unknown) => {
    const text = value === null || value === undefined ? '' : String(value);
    return /[",\n]/.test(text) ? `"${text.replaceAll('"', '""')}"` : text;
  };
  return [columns.join(','), ...rows.map((row) => columns.map((column) => escape(row[column])).join(','))].join('\n');
}
