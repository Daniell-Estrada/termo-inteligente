import { z } from 'zod';

export const SCHEMA_VERSION = 3;

export const ALARM_REASONS = [
  'OK',
  'SENSOR_FAULT',
  'TEMP_HIGH',
  'TEMP_LOW',
  'DOOR_FORCED',
  'DOOR_OPEN_TOO_LONG',
  'AMBIENT_HOT',
] as const;

export const EVENT_TYPES = [
  'SYSTEM_STARTED',
  'SELF_TEST',
  'ACCESS_GRANTED',
  'ACCESS_DENIED',
  'REMOTE_UNLOCK',
  'BUZZER_SILENCED',
  'DOOR_OPENED',
  'DOOR_FORCED',
  'DOOR_CLOSED',
  'LOCKED',
  'ALARM_RAISED',
  'ALARM_CLEARED',
  'SAFE_RANGE_REACHED',
  'CAPACITY_HIGH',
  'CAPACITY_NORMAL',
  'ITEM_ADDED',
  'ITEM_REMOVED',
  'PROFILE_CHANGED',
] as const;

export const COMMAND_TYPES = ['UNLOCK', 'SILENCE', 'USE_COLD_CHAIN', 'USE_CONTROLLED_ROOM'] as const;

export const PROFILES = ['COLD_CHAIN', 'CONTROLLED_ROOM'] as const;

export const PROFILE_RANGES = {
  COLD_CHAIN: { min: 2, max: 8 },
  CONTROLLED_ROOM: { min: 15, max: 25 },
} as const satisfies Record<(typeof PROFILES)[number], { min: number; max: number }>;

export const PROFILE_COMMAND = {
  COLD_CHAIN: 'USE_COLD_CHAIN',
  CONTROLLED_ROOM: 'USE_CONTROLLED_ROOM',
} as const satisfies Record<(typeof PROFILES)[number], (typeof COMMAND_TYPES)[number]>;

export type AlarmReason = (typeof ALARM_REASONS)[number];
export type EventType = (typeof EVENT_TYPES)[number];
export type CommandType = (typeof COMMAND_TYPES)[number];
export type Profile = (typeof PROFILES)[number];

const celsius = z.number().nullable().default(null);
const minutes = z.number().int().nonnegative().nullable().default(null);
const optionalNumber = z.number().nullable().default(null);
const optionalPercent = z.number().int().min(0).max(100).nullable().default(null);

export const readingSchema = z.object({
  v: z.literal(SCHEMA_VERSION),
  ts: z.number(),
  seq: z.number().int().nonnegative(),
  t_in: celsius,
  t_out: celsius,
  hum: optionalNumber,
  dew_point: celsius,
  dist: optionalNumber,
  dist_lower: optionalNumber,
  occupancy: z.number().int().min(0).max(100),
  occupancy_upper: optionalPercent,
  occupancy_lower: optionalPercent,
  door_open: z.boolean(),
  fan_on: z.boolean(),
  locked: z.boolean(),
  alarm: z.boolean(),
  alarm_reason: z.enum(ALARM_REASONS),
  sensor_error: z.boolean(),
  t_min: celsius,
  t_max: celsius,
  mkt: celsius,
  trend: optionalNumber,
  eta_min: minutes,
  eta_safe_min: minutes,
  in_range_pct: z.number().min(0).max(100),
  profile: z.enum(PROFILES),
  safe_min: z.number(),
  safe_max: z.number(),
  uptime: z.number().int().nonnegative(),
});

export const thermoEventSchema = z.object({
  v: z.number().int(),
  ts: z.number(),
  type: z.enum(EVENT_TYPES),
  detail: z.string(),
});

export const serverTimestampSchema = z.object({ '.sv': z.literal('timestamp') });

export const commandSchema = z.object({
  type: z.enum(COMMAND_TYPES),
  uid: z.string().min(1),
  by: z.string().min(1),
  ts: z.union([z.number(), serverTimestampSchema]),
});

export const userSchema = z.object({
  name: z.string().min(1),
});

export type Reading = z.infer<typeof readingSchema>;
export type ThermoEvent = z.infer<typeof thermoEventSchema>;
export type Command = z.infer<typeof commandSchema>;
export type ThermoUser = z.infer<typeof userSchema>;

export type WithId<T> = T & { id: string };
