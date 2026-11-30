import type {
  CommandProfile,
  CommandType,
  ProfileDefinition,
  Reading,
  ThermoEvent,
  WithId,
} from '@thermo/contract';

export type Unsubscribe = () => void;

export interface Session {
  uid: string;
  name: string;
}

export type RepositoryMode = 'demo' | 'firebase';

export type RepositoryProblem = 'permission' | 'disconnected';

export interface ThermoRepository {
  readonly mode: RepositoryMode;
  watchSession(listener: (session: Session | null) => void): Unsubscribe;
  watchProblem(listener: (problem: RepositoryProblem | null) => void): Unsubscribe;
  signIn(email: string, password: string): Promise<void>;
  signOut(): Promise<void>;
  watchCurrent(listener: (reading: Reading | null) => void): Unsubscribe;
  watchHistory(sinceMs: number, listener: (readings: WithId<Reading>[]) => void): Unsubscribe;
  watchEvents(limit: number, listener: (events: WithId<ThermoEvent>[]) => void): Unsubscribe;
  sendCommand(type: CommandType, profile?: CommandProfile): Promise<void>;
  watchProfiles(listener: (profiles: WithId<ProfileDefinition>[]) => void): Unsubscribe;
  saveProfile(id: string, profile: ProfileDefinition): Promise<void>;
  deleteProfile(id: string): Promise<void>;
}
