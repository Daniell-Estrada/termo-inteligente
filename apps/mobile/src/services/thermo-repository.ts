import type { CommandType, Reading, ThermoEvent, WithId } from '@thermo/contract';

export type Unsubscribe = () => void;

export interface Session {
  uid: string;
  name: string;
}

export type RepositoryMode = 'demo' | 'firebase';

export interface ThermoRepository {
  readonly mode: RepositoryMode;
  watchSession(listener: (session: Session | null) => void): Unsubscribe;
  signIn(email: string, password: string): Promise<void>;
  signOut(): Promise<void>;
  watchCurrent(listener: (reading: Reading | null) => void): Unsubscribe;
  watchHistory(sinceMs: number, listener: (readings: WithId<Reading>[]) => void): Unsubscribe;
  watchEvents(limit: number, listener: (events: WithId<ThermoEvent>[]) => void): Unsubscribe;
  sendCommand(type: CommandType): Promise<void>;
}
