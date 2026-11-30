import {
  builtinProfileOptions,
  DEMO_HISTORY_PERIOD_MS,
  demoEvents,
  demoHistory,
  demoReading,
  PROFILE_COMMAND,
  SCHEMA_VERSION,
  type CommandProfile,
  type CommandType,
  type DemoControls,
  type DemoProfile,
  type FanMode,
  type ProfileDefinition,
  type Reading,
  type ThermoEvent,
  type WithId,
} from '@thermo/contract';

import type { Session, ThermoRepository, Unsubscribe } from './thermo-repository';

export const DEMO_TICK_MS = 2_000;
export const DEMO_DEVICE_DELAY_MS = 1_200;
const DEMO_UNLOCK_MS = 10_000;
const DEMO_SILENCE_MS = 300_000;
const DEMO_LOCATE_MS = 10_000;
const DEMO_SOURCE = 'App/Demo';
const DEMO_SESSION: Session = { uid: 'demo', name: 'Demo' };

const BUILTINS = builtinProfileOptions();
const DEFAULT_PROFILE: DemoProfile = BUILTINS.find((option) => option.id === 'CONTROLLED_ROOM') ?? BUILTINS[0]!;

const PROFILE_OF = Object.fromEntries(
  Object.entries(PROFILE_COMMAND).map(([id, command]) => [command, BUILTINS.find((option) => option.id === id)]),
) as Partial<Record<CommandType, DemoProfile>>;

const FAN_MODE_OF: Partial<Record<CommandType, FanMode>> = { FAN_AUTO: 'AUTO', FAN_ON: 'ON', FAN_OFF: 'OFF' };

const EVENT_OF: Record<CommandType, ThermoEvent['type']> = {
  UNLOCK: 'REMOTE_UNLOCK',
  LOCK: 'LOCKED',
  SILENCE: 'BUZZER_SILENCED',
  UNSILENCE: 'BUZZER_RESUMED',
  USE_COLD_CHAIN: 'PROFILE_CHANGED',
  USE_CONTROLLED_ROOM: 'PROFILE_CHANGED',
  USE_PROFILE: 'PROFILE_CHANGED',
  FAN_AUTO: 'FAN_MODE_CHANGED',
  FAN_ON: 'FAN_MODE_CHANGED',
  FAN_OFF: 'FAN_MODE_CHANGED',
  CALIBRATE: 'SENSORS_CALIBRATED',
  LOCATE: 'LOCATE_STARTED',
  SELF_TEST: 'SELF_TEST',
  RESET_STATS: 'STATS_RESET',
  REBOOT: 'REBOOT_REQUESTED',
};

export class DemoThermoRepository implements ThermoRepository {
  readonly mode = 'demo' as const;
  private profile: DemoProfile = DEFAULT_PROFILE;
  private silencedUntil = 0;
  private locateUntil = 0;
  private fanMode: FanMode = 'AUTO';
  private profiles: WithId<ProfileDefinition>[] = [{ id: 'pdemo01', name: 'Insulina', min: 2, max: 12 }];
  private readonly startedAt: number;
  private sequence = 0;
  private unlockedUntil = 0;
  private events: WithId<ThermoEvent>[];
  private readonly listeners = {
    current: new Set<(reading: Reading | null) => void>(),
    events: new Set<() => void>(),
    history: new Set<() => void>(),
    profiles: new Set<(profiles: WithId<ProfileDefinition>[]) => void>(),
  };

  constructor(private readonly clock: () => number = Date.now) {
    this.startedAt = clock() - 3 * 60 * 60_000;
    this.events = demoEvents(clock());
  }

  watchSession(listener: (session: Session | null) => void): Unsubscribe {
    listener(DEMO_SESSION);
    return () => undefined;
  }

  watchProblem(listener: (problem: null) => void): Unsubscribe {
    listener(null);
    return () => undefined;
  }

  async signIn(): Promise<void> {}

  async signOut(): Promise<void> {}

  watchCurrent(listener: (reading: Reading | null) => void): Unsubscribe {
    this.listeners.current.add(listener);
    listener(this.reading());
    const timer = setInterval(() => listener(this.reading()), DEMO_TICK_MS);
    return () => {
      clearInterval(timer);
      this.listeners.current.delete(listener);
    };
  }

  watchHistory(sinceMs: number, listener: (readings: WithId<Reading>[]) => void): Unsubscribe {
    const emit = () => {
      const now = this.clock();
      listener(demoHistory(now, this.profile, Math.max(0, now - sinceMs), this.startedAt));
    };
    this.listeners.history.add(emit);
    emit();
    const timer = setInterval(emit, DEMO_HISTORY_PERIOD_MS);
    return () => {
      clearInterval(timer);
      this.listeners.history.delete(emit);
    };
  }

  watchEvents(limit: number, listener: (events: WithId<ThermoEvent>[]) => void): Unsubscribe {
    const emit = () => listener(this.events.slice(-limit));
    this.listeners.events.add(emit);
    emit();
    return () => this.listeners.events.delete(emit);
  }

  sendCommand(type: CommandType, profile?: CommandProfile): Promise<void> {
    setTimeout(() => this.execute(type, profile), DEMO_DEVICE_DELAY_MS);
    return Promise.resolve();
  }

  watchProfiles(listener: (profiles: WithId<ProfileDefinition>[]) => void): Unsubscribe {
    this.listeners.profiles.add(listener);
    listener(this.profiles);
    return () => this.listeners.profiles.delete(listener);
  }

  saveProfile(id: string, profile: ProfileDefinition): Promise<void> {
    this.profiles = [...this.profiles.filter((entry) => entry.id !== id), { ...profile, id }];
    this.listeners.profiles.forEach((listener) => listener(this.profiles));
    return Promise.resolve();
  }

  deleteProfile(id: string): Promise<void> {
    this.profiles = this.profiles.filter((entry) => entry.id !== id);
    this.listeners.profiles.forEach((listener) => listener(this.profiles));
    return Promise.resolve();
  }

  private detailFor(type: CommandType, profile: DemoProfile | undefined): string {
    if (profile) return `${profile.id} ${DEMO_SOURCE}`;
    const fanMode = FAN_MODE_OF[type];
    if (fanMode) return `${fanMode} ${DEMO_SOURCE}`;
    if (type === 'CALIBRATE') return `7.6 12.1 ${DEMO_SOURCE}`;
    if (type === 'SELF_TEST') return '9/9';
    return DEMO_SOURCE;
  }

  private execute(type: CommandType, custom?: CommandProfile): void {
    const now = this.clock();
    const profile = type === 'USE_PROFILE' ? custom : PROFILE_OF[type];
    if (profile) this.profile = profile;
    const fanMode = FAN_MODE_OF[type];
    if (fanMode) this.fanMode = fanMode;
    if (type === 'UNLOCK') this.unlockedUntil = now + DEMO_UNLOCK_MS;
    if (type === 'LOCK') this.unlockedUntil = 0;
    if (type === 'SILENCE') this.silencedUntil = now + DEMO_SILENCE_MS;
    if (type === 'UNSILENCE') this.silencedUntil = 0;
    if (type === 'LOCATE') this.locateUntil = now + DEMO_LOCATE_MS;
    this.events = [
      ...this.events,
      {
        id: `demo-command-${this.events.length}`,
        v: SCHEMA_VERSION,
        ts: now,
        type: EVENT_OF[type],
        detail: this.detailFor(type, profile),
      },
    ];
    this.listeners.events.forEach((emit) => emit());
    this.listeners.history.forEach((emit) => emit());
    const reading = this.reading();
    this.listeners.current.forEach((listener) => listener(reading));
  }

  private reading(): Reading {
    this.sequence += 1;
    const now = this.clock();
    const controls: DemoControls = {
      locked: now >= this.unlockedUntil,
      silenced: now < this.silencedUntil,
      fanMode: this.fanMode,
      locating: now < this.locateUntil,
    };
    return demoReading(now, this.profile, this.sequence, this.startedAt, controls);
  }
}
