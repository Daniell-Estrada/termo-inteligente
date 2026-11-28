import {
  DEMO_HISTORY_PERIOD_MS,
  demoEvents,
  demoHistory,
  demoReading,
  PROFILE_COMMAND,
  SCHEMA_VERSION,
  type CommandType,
  type Profile,
  type Reading,
  type ThermoEvent,
  type WithId,
} from '@thermo/contract';

import type { Session, ThermoRepository, Unsubscribe } from './thermo-repository';

export const DEMO_TICK_MS = 2_000;
export const DEMO_DEVICE_DELAY_MS = 1_200;
const DEMO_UNLOCK_MS = 10_000;
const DEMO_SOURCE = 'App/Demo';
const DEMO_SESSION: Session = { uid: 'demo', name: 'Demo' };

const PROFILE_OF = Object.fromEntries(
  Object.entries(PROFILE_COMMAND).map(([profile, command]) => [command, profile as Profile]),
) as Partial<Record<CommandType, Profile>>;

const EVENT_OF: Record<CommandType, ThermoEvent['type']> = {
  UNLOCK: 'REMOTE_UNLOCK',
  SILENCE: 'BUZZER_SILENCED',
  USE_COLD_CHAIN: 'PROFILE_CHANGED',
  USE_CONTROLLED_ROOM: 'PROFILE_CHANGED',
};

export class DemoThermoRepository implements ThermoRepository {
  readonly mode = 'demo' as const;
  private profile: Profile = 'CONTROLLED_ROOM';
  private readonly startedAt: number;
  private sequence = 0;
  private unlockedUntil = 0;
  private events: WithId<ThermoEvent>[];
  private readonly listeners = {
    current: new Set<(reading: Reading | null) => void>(),
    events: new Set<() => void>(),
    history: new Set<() => void>(),
  };

  constructor(private readonly clock: () => number = Date.now) {
    this.startedAt = clock() - 3 * 60 * 60_000;
    this.events = demoEvents(clock());
  }

  watchSession(listener: (session: Session | null) => void): Unsubscribe {
    listener(DEMO_SESSION);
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

  sendCommand(type: CommandType): Promise<void> {
    setTimeout(() => this.execute(type), DEMO_DEVICE_DELAY_MS);
    return Promise.resolve();
  }

  private execute(type: CommandType): void {
    const profile = PROFILE_OF[type];
    if (profile) this.profile = profile;
    if (type === 'UNLOCK') this.unlockedUntil = this.clock() + DEMO_UNLOCK_MS;
    const detail = profile ? `${profile} ${DEMO_SOURCE}` : DEMO_SOURCE;
    this.events = [
      ...this.events,
      { id: `demo-command-${this.events.length}`, v: SCHEMA_VERSION, ts: this.clock(), type: EVENT_OF[type], detail },
    ];
    this.listeners.events.forEach((emit) => emit());
    this.listeners.history.forEach((emit) => emit());
    const reading = this.reading();
    this.listeners.current.forEach((listener) => listener(reading));
  }

  private reading(): Reading {
    this.sequence += 1;
    const now = this.clock();
    const base = demoReading(now, this.profile, this.sequence, this.startedAt);
    return { ...base, locked: now >= this.unlockedUntil };
  }
}
