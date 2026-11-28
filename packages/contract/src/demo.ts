import type { Profile, Reading, ThermoEvent, WithId } from './schema';
import { PROFILE_RANGES, SCHEMA_VERSION } from './schema';

const DEMO_SHAPE: Record<Profile, { center: number; fanOn: number }> = {
  COLD_CHAIN: { center: 5.2, fanOn: 6 },
  CONTROLLED_ROOM: { center: 21.4, fanOn: 22 },
};

export const DEMO_HISTORY_PERIOD_MS = 30_000;

export function demoReading(nowMs: number, profile: Profile, sequence: number, startedAtMs: number): Reading {
  const band = { ...PROFILE_RANGES[profile], ...DEMO_SHAPE[profile] };
  const minutes = nowMs / 60_000;
  const inside = band.center + 1.1 * Math.sin(minutes / 9) + 0.25 * Math.sin(minutes * 1.7);
  const outside = 26 + 2.5 * Math.sin(minutes / 40);
  const humidity = 52 + 8 * Math.sin(minutes / 25);
  const trend = (1.1 / 9) * Math.cos(minutes / 9);
  return {
    v: SCHEMA_VERSION,
    ts: nowMs,
    seq: sequence,
    t_in: round(inside, 2),
    t_out: round(outside, 1),
    hum: Math.round(humidity),
    dew_point: round(outside - (100 - humidity) / 5, 1),
    dist: 7.6,
    dist_lower: 12.1,
    occupancy: 38,
    occupancy_upper: 46,
    occupancy_lower: 30,
    door_open: false,
    fan_on: inside >= band.fanOn,
    locked: true,
    alarm: false,
    alarm_reason: 'OK',
    sensor_error: false,
    t_min: round(band.center - 1.35, 2),
    t_max: round(band.center + 1.35, 2),
    mkt: round(band.center + 0.12, 2),
    trend: round(trend, 3),
    eta_min: trend > 0.02 ? Math.round((band.max - inside) / trend) : null,
    eta_safe_min: null,
    in_range_pct: 98.7,
    profile,
    safe_min: band.min,
    safe_max: band.max,
    uptime: Math.round((nowMs - startedAtMs) / 1000),
  };
}

export function demoHistory(nowMs: number, profile: Profile, windowMs: number, startedAtMs: number): WithId<Reading>[] {
  const count = Math.floor(windowMs / DEMO_HISTORY_PERIOD_MS) + 1;
  return Array.from({ length: count }, (_, index) => {
    const ts = nowMs - (count - 1 - index) * DEMO_HISTORY_PERIOD_MS;
    return { ...demoReading(ts, profile, index + 1, startedAtMs), id: `demo-${index}` };
  });
}

export function demoEvents(nowMs: number): WithId<ThermoEvent>[] {
  const entries: [number, ThermoEvent['type'], string][] = [
    [190, 'SYSTEM_STARTED', ''],
    [189, 'SELF_TEST', '8/8'],
    [176, 'SAFE_RANGE_REACHED', ''],
    [95, 'ACCESS_GRANTED', 'Daniell'],
    [95, 'DOOR_OPENED', 'Daniell'],
    [94, 'DOOR_CLOSED', ''],
    [94, 'LOCKED', ''],
    [93, 'ITEM_REMOVED', 'Daniell -20% LOWER'],
    [41, 'ACCESS_DENIED', 'FFFFFFFF'],
    [12, 'REMOTE_UNLOCK', 'App/Camilo'],
  ];
  return entries.map(([minutesAgo, type, detail], index) => ({
    id: `demo-event-${index}`,
    v: SCHEMA_VERSION,
    ts: nowMs - minutesAgo * 60_000,
    type,
    detail,
  }));
}

function round(value: number, decimals: number): number {
  const factor = 10 ** decimals;
  return Math.round(value * factor) / factor;
}
