import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

import { describe, expect, it } from 'vitest';

import {
  commandSchema,
  confirmsCommand,
  DEMO_HISTORY_PERIOD_MS,
  builtinProfileOptions,
  newProfileId,
  PROFILE_LIMITS,
  profileDefinitionSchema,
  profileOptions,
  readingProfile,
  validateProfileDraft,
  demoHistory,
  demoReading,
  es,
  isOffline,
  missingSequenceCount,
  parseCollection,
  readingSchema,
  thermoEventSchema,
  thermoStatus,
  timeInRangePercent,
  toCsv,
  type Reading,
  type ThermoEvent,
} from '../src';

const fixture = (name: string): Record<string, unknown> =>
  JSON.parse(readFileSync(fileURLToPath(new URL(`../fixtures/${name}`, import.meta.url)), 'utf8'));

const storedByFirebase = (value: Record<string, unknown>) => ({ ...value, ts: 1_795_800_000_000 });

const builtin = (id: string) => builtinProfileOptions().find((option) => option.id === id) ?? builtinProfileOptions()[0]!;
const reading = (overrides: Partial<Reading>): Reading => ({
  ...demoReading(0, builtin('COLD_CHAIN'), 1, 0),
  ...overrides,
});

describe('firmware fixtures', () => {
  it('accepts every reading the firmware serializes', () => {
    for (const name of ['reading.json', 'reading_sensor_fault.json']) {
      expect(readingSchema.safeParse(storedByFirebase(fixture(name))).success).toBe(true);
    }
  });

  it('reads null fields that Firebase omits when storing', () => {
    const stored = Object.fromEntries(
      Object.entries(storedByFirebase(fixture('reading_sensor_fault.json'))).filter(([, value]) => value !== null),
    );
    const parsed = readingSchema.parse(stored);
    expect(parsed.t_in).toBeNull();
    expect(parsed.eta_safe_min).toBeNull();
    expect(parsed.dist).toBeNull();
    expect(parsed.dist_lower).toBeNull();
    expect(parsed.occupancy_lower).toBeNull();
  });

  it('reads compartment occupancy from the firmware reading', () => {
    const parsed = readingSchema.parse(storedByFirebase(fixture('reading.json')));
    expect(parsed.occupancy_upper).toBe(30);
    expect(parsed.occupancy_lower).toBe(16);
    expect(parsed.dist_lower).toBe(12.4);
  });

  it('accepts readings stored before the lower compartment sensor existed', () => {
    const older = Object.fromEntries(
      Object.entries(storedByFirebase(fixture('reading.json'))).filter(
        ([key]) => !['dist_lower', 'occupancy_upper', 'occupancy_lower'].includes(key),
      ),
    );
    const parsed = readingSchema.parse(older);
    expect(parsed.occupancy_upper).toBeNull();
    expect(parsed.occupancy_lower).toBeNull();
  });

  it('accepts the event the firmware serializes', () => {
    const parsed = thermoEventSchema.parse(storedByFirebase(fixture('event.json')));
    expect(parsed.type).toBe('ACCESS_GRANTED');
    expect(parsed.detail).toBe('Dan "el" admin');
  });

  it('keeps a Spanish label for every alarm reason and event type', () => {
    const sensorFault = readingSchema.parse(storedByFirebase(fixture('reading_sensor_fault.json')));
    expect(es.alarmLabels[sensorFault.alarm_reason]).toBe('Falla de la sonda interior');
  });
});

describe('commands', () => {
  it('accepts the payload the app writes', () => {
    const command = { type: 'UNLOCK', uid: 'u1', by: 'Daniel', ts: { '.sv': 'timestamp' } };
    expect(commandSchema.safeParse(command).success).toBe(true);
  });

  it('rejects unknown command types', () => {
    expect(commandSchema.safeParse({ type: 'FORMAT', uid: 'u1', by: 'x', ts: 1 }).success).toBe(false);
  });
});

describe('command confirmation', () => {
  const event = (type: ThermoEvent['type'], detail: string, ts: number): ThermoEvent => ({ v: 3, ts, type, detail });

  it('matches the event the firmware publishes after executing a command', () => {
    expect(confirmsCommand(event('REMOTE_UNLOCK', 'App/Daniel', 10_000), 'UNLOCK', 9_000)).toBe(true);
    expect(confirmsCommand(event('PROFILE_CHANGED', 'COLD_CHAIN App/Daniel', 10_000), 'USE_COLD_CHAIN', 9_000)).toBe(
      true,
    );
    expect(
      confirmsCommand(event('PROFILE_CHANGED', 'CONTROLLED_ROOM App/Daniel', 10_000), 'USE_COLD_CHAIN', 9_000),
    ).toBe(false);
  });

  it('ignores events older than the command', () => {
    expect(confirmsCommand(event('REMOTE_UNLOCK', 'Telegram', 1_000), 'UNLOCK', 60_000)).toBe(false);
  });
});

describe('status', () => {
  it('detects offline, alarm and out of range', () => {
    const now = 1_000_000;
    expect(thermoStatus(null, now)).toBe('unknown');
    expect(isOffline(reading({ ts: now - 31_000 }), now)).toBe(true);
    expect(isOffline(reading({ ts: now - 20_000 }), now)).toBe(false);
    expect(thermoStatus(reading({ ts: now, alarm: true }), now)).toBe('alarm');
    expect(thermoStatus(reading({ ts: now, t_in: 9 }), now)).toBe('out_of_range');
    expect(thermoStatus(reading({ ts: now, t_in: 5 }), now)).toBe('ok');
  });
});

describe('history metrics', () => {
  it('weights time in range by elapsed time', () => {
    const series = [
      reading({ ts: 0, t_in: 5 }),
      reading({ ts: 30_000, t_in: 9 }),
      reading({ ts: 40_000, t_in: 5 }),
    ];
    expect(timeInRangePercent(series)).toBeCloseTo(75);
  });

  it('leaves periods without readings out of time in range', () => {
    const series = [
      reading({ ts: 0, t_in: 5 }),
      reading({ ts: 30_000, t_in: 9 }),
      reading({ ts: 40_000, t_in: 5 }),
      reading({ ts: 10_000_000, t_in: 5 }),
    ];
    expect(timeInRangePercent(series)).toBeCloseTo(75);
  });

  it('counts missing sequence numbers for the IoT loss test', () => {
    const series = [1, 2, 5, 6].map((seq) => reading({ seq }));
    expect(missingSequenceCount(series)).toBe(2);
  });

  it('does not count a reboot as lost readings', () => {
    const series = [
      reading({ ts: 1_000, seq: 498 }),
      reading({ ts: 2_000, seq: 499 }),
      reading({ ts: 3_000, seq: 1 }),
      reading({ ts: 4_000, seq: 2 }),
      reading({ ts: 5_000, seq: 4 }),
    ];
    expect(missingSequenceCount(series)).toBe(1);
  });

  it('parses Firebase collections in key order and skips invalid entries', () => {
    const history = demoHistory(100_000, builtin('CONTROLLED_ROOM'), DEMO_HISTORY_PERIOD_MS, 0);
    const raw = { b: history[1], a: history[0], c: { broken: true } };
    const parsed = parseCollection(readingSchema, raw);
    expect(parsed.map((entry) => entry.id)).toEqual(['a', 'b']);
  });
});

describe('custom profiles', () => {
  it('lists builtins first and custom profiles by name', () => {
    const options = profileOptions([
      { id: 'pzeta', name: 'Vacunas', min: 2, max: 8 },
      { id: 'palfa', name: 'Insulina', min: 2, max: 12 },
      { id: 'COLD_CHAIN', name: 'Falso', min: 0, max: 5 },
    ]);
    expect(options.map((option) => option.id)).toEqual(['COLD_CHAIN', 'CONTROLLED_ROOM', 'palfa', 'pzeta']);
  });

  it('validates drafts like the firmware and the database rules', () => {
    expect(validateProfileDraft('Insulina', 2, 8)).toBeNull();
    expect(validateProfileDraft('  ', 2, 8)).toBe('name');
    expect(validateProfileDraft('X', -20, 8)).toBe('limits');
    expect(validateProfileDraft('X', 5, 6)).toBe('span');
    expect(validateProfileDraft('X', Number.NaN, 6)).toBe('range');
    expect(profileDefinitionSchema.safeParse({ name: 'X', min: 5, max: 6 }).success).toBe(false);
  });

  it('creates ids the firmware accepts', () => {
    const id = newProfileId(() => 0.5);
    expect(id).toMatch(PROFILE_LIMITS.idPattern);
    expect(id).toHaveLength(8);
  });

  it('names the active profile from the reading', () => {
    expect(readingProfile(reading({ profile: 'pabc', profile_name: 'Insulina', safe_min: 2, safe_max: 12 })).name).toBe(
      'Insulina',
    );
    expect(readingProfile(reading({ profile: 'COLD_CHAIN', profile_name: '' })).name).toBe('Refrigerado');
  });

  it('confirms a custom profile command only with its id', () => {
    const event = { v: 3, ts: 10_000, type: 'PROFILE_CHANGED' as const, detail: 'pabc App/Ana' };
    expect(confirmsCommand(event, 'USE_PROFILE', 9_000, 'pabc')).toBe(true);
    expect(confirmsCommand(event, 'USE_PROFILE', 9_000, 'pab')).toBe(false);
    expect(confirmsCommand({ ...event, type: 'FAN_MODE_CHANGED', detail: 'ON App/Ana' }, 'FAN_ON', 9_000)).toBe(true);
    expect(confirmsCommand({ ...event, type: 'FAN_MODE_CHANGED', detail: 'ON App/Ana' }, 'FAN_OFF', 9_000)).toBe(false);
  });

  it('accepts a profile command payload', () => {
    const command = { type: 'USE_PROFILE', uid: 'u', by: 'Ana', ts: 1, profile: { id: 'pabc', name: 'Insulina', min: 2, max: 8 } };
    expect(commandSchema.safeParse(command).success).toBe(true);
  });
});

describe('Spanish descriptions', () => {
  it('describes sources, profiles and item changes', () => {
    expect(es.describeEventDetail({ type: 'REMOTE_UNLOCK', detail: 'App/Camilo' })).toBe('desde la app · Camilo');
    expect(es.describeEventDetail({ type: 'PROFILE_CHANGED', detail: 'COLD_CHAIN Telegram' })).toBe(
      'Refrigerado (2 a 8 °C) · desde Telegram',
    );
    expect(es.describeEventDetail({ type: 'ITEM_REMOVED', detail: 'Daniell -20%' })).toBe('Daniell retiró 20 %');
    expect(es.describeEventDetail({ type: 'ITEM_ADDED', detail: '? +34%' })).toBe('Alguien sin permiso ingresó 34 %');
    expect(es.describeEventDetail({ type: 'ITEM_ADDED', detail: 'Daniell +50% UPPER' })).toBe(
      'Daniell ingresó 50 % (arriba)',
    );
    expect(es.describeEventDetail({ type: 'ITEM_REMOVED', detail: '? -61% LOWER' })).toBe(
      'Alguien sin permiso retiró 61 % (abajo)',
    );
    expect(es.describeEventDetail({ type: 'ALARM_RAISED', detail: 'TEMP_HIGH' })).toBe('Temperatura alta');
    expect(es.describeEventDetail({ type: 'PROFILE_CHANGED', detail: 'pabc App/Ana' }, { pabc: 'Insulina' })).toBe(
      'Insulina · desde la app · Ana',
    );
    expect(es.describeEventDetail({ type: 'SENSORS_CALIBRATED', detail: '11.1 ? Telegram' })).toBe(
      'Vacío arriba 11.1 cm, abajo sin cambio · desde Telegram',
    );
    expect(es.describeEventDetail({ type: 'FAN_MODE_CHANGED', detail: 'ON App/Ana' })).toBe(
      'Encendido 30 min · desde la app · Ana',
    );
    expect(es.describeEventDetail({ type: 'FAN_MODE_CHANGED', detail: 'AUTO ' })).toBe(
      'Automático: terminó el modo manual',
    );
  });

  it('formats durations', () => {
    expect(es.formatDuration(45)).toBe('45 min');
    expect(es.formatDuration(125)).toBe('2 h 5 min');
    expect(es.formatTimeAgo(3_000)).toBe('ahora');
    expect(es.formatTimeAgo(5 * 60_000)).toBe('hace 5 min');
  });
});

describe('csv export', () => {
  it('escapes commas and quotes', () => {
    expect(toCsv(['a', 'b'], [{ a: 'x,y', b: 'say "hi"' }])).toBe('a,b\n"x,y","say ""hi"""');
  });
});
