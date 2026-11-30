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
  'BUZZER_RESUMED',
  'SENSORS_CALIBRATED',
  'FAN_MODE_CHANGED',
  'LOCATE_STARTED',
  'STATS_RESET',
  'REBOOT_REQUESTED',
] as const;

export const COMMAND_TYPES = [
  'UNLOCK',
  'LOCK',
  'SILENCE',
  'UNSILENCE',
  'USE_COLD_CHAIN',
  'USE_CONTROLLED_ROOM',
  'USE_PROFILE',
  'FAN_AUTO',
  'FAN_ON',
  'FAN_OFF',
  'CALIBRATE',
  'LOCATE',
  'SELF_TEST',
  'RESET_STATS',
  'REBOOT',
] as const;

export const FAN_MODES = ['AUTO', 'ON', 'OFF'] as const;

export const FAN_MODE_COMMAND = {
  AUTO: 'FAN_AUTO',
  ON: 'FAN_ON',
  OFF: 'FAN_OFF',
} as const satisfies Record<(typeof FAN_MODES)[number], (typeof COMMAND_TYPES)[number]>;

export const PROFILE_LIMITS = {
  minC: -10,
  maxC: 40,
  minSpanC: 2,
  nameMaxLength: 20,
  idPattern: /^[A-Za-z0-9_]{1,15}$/,
  maxCustom: 8,
} as const;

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
export type FanMode = (typeof FAN_MODES)[number];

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
  profile: z.string().min(1),
  profile_name: z.string().default(''),
  safe_min: z.number(),
  safe_max: z.number(),
  silenced: z.boolean().default(false),
  fan_mode: z.enum(FAN_MODES).default('AUTO'),
  locating: z.boolean().default(false),
  uptime: z.number().int().nonnegative(),
});

export const thermoEventSchema = z.object({
  v: z.number().int(),
  ts: z.number(),
  type: z.enum(EVENT_TYPES),
  detail: z.string(),
});

export const serverTimestampSchema = z.object({ '.sv': z.literal('timestamp') });

export const profileDefinitionSchema = z
  .object({
    name: z.string().trim().min(1).max(PROFILE_LIMITS.nameMaxLength),
    min: z.number().min(PROFILE_LIMITS.minC).max(PROFILE_LIMITS.maxC),
    max: z.number().min(PROFILE_LIMITS.minC).max(PROFILE_LIMITS.maxC),
  })
  .refine((profile) => profile.max - profile.min >= PROFILE_LIMITS.minSpanC);

export const commandProfileSchema = z.object({
  id: z.string().regex(PROFILE_LIMITS.idPattern),
  name: z.string().min(1).max(PROFILE_LIMITS.nameMaxLength),
  min: z.number(),
  max: z.number(),
});

export const commandSchema = z.object({
  type: z.enum(COMMAND_TYPES),
  profile: commandProfileSchema.optional(),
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
export type ProfileDefinition = z.infer<typeof profileDefinitionSchema>;
export type CommandProfile = z.infer<typeof commandProfileSchema>;
export type ThermoUser = z.infer<typeof userSchema>;

export type WithId<T> = T & { id: string };
