import {
  getReactNativePersistence,
  initializeAuth,
  onAuthStateChanged,
  signInWithEmailAndPassword,
  signOut,
  type Auth,
} from '@firebase/auth';
import AsyncStorage from '@react-native-async-storage/async-storage';
import {
  PATHS,
  parseCollection,
  profileDefinitionSchema,
  readingSchema,
  thermoEventSchema,
  userPath,
  userSchema,
  type CommandProfile,
  type CommandType,
  type ProfileDefinition,
  type Reading,
  type ThermoEvent,
  type WithId,
} from '@thermo/contract';
import { initializeApp, type FirebaseOptions } from 'firebase/app';
import {
  get,
  getDatabase,
  limitToLast,
  onValue,
  orderByChild,
  orderByKey,
  push,
  query,
  ref,
  remove,
  set,
  serverTimestamp,
  startAt,
  type Database,
  type Query,
} from 'firebase/database';

import type { RepositoryProblem, Session, ThermoRepository, Unsubscribe } from './thermo-repository';

const CONNECTED_PATH = '.info/connected';
const DISCONNECTED_GRACE_MS = 8_000;

export class FirebaseThermoRepository implements ThermoRepository {
  readonly mode = 'firebase' as const;
  private readonly auth: Auth;
  private readonly database: Database;
  private session: Session | null = null;
  private problem: RepositoryProblem | null = null;
  private readonly problemListeners = new Set<(problem: RepositoryProblem | null) => void>();

  constructor(options: FirebaseOptions) {
    const app = initializeApp(options);
    this.auth = initializeAuth(app, { persistence: getReactNativePersistence(AsyncStorage) });
    this.database = getDatabase(app);
  }

  watchSession(listener: (session: Session | null) => void): Unsubscribe {
    return onAuthStateChanged(this.auth, async (user) => {
      if (!user) {
        this.session = null;
        listener(null);
        return;
      }
      try {
        const snapshot = await get(ref(this.database, userPath(user.uid)));
        const profile = userSchema.safeParse(snapshot.val());
        this.session = { uid: user.uid, name: profile.success ? profile.data.name : (user.email ?? user.uid) };
        listener(this.session);
      } catch {
        this.session = { uid: user.uid, name: user.email ?? user.uid };
        listener(this.session);
      }
    });
  }

  private whileSignedIn(subscribe: () => Unsubscribe): Unsubscribe {
    let active: Unsubscribe | null = null;
    const stopAuth = onAuthStateChanged(this.auth, (user) => {
      active?.();
      active = user ? subscribe() : null;
    });
    return () => {
      stopAuth();
      active?.();
    };
  }

  async signIn(email: string, password: string): Promise<void> {
    await signInWithEmailAndPassword(this.auth, email, password);
  }

  async signOut(): Promise<void> {
    await signOut(this.auth);
  }

  watchProblem(listener: (problem: RepositoryProblem | null) => void): Unsubscribe {
    this.problemListeners.add(listener);
    listener(this.problem);
    let timer: ReturnType<typeof setTimeout> | undefined;
    const stop = onValue(ref(this.database, CONNECTED_PATH), (snapshot) => {
      if (timer) clearTimeout(timer);
      if (snapshot.val() === true) {
        if (this.problem === 'disconnected') this.setProblem(null);
        return;
      }
      timer = setTimeout(() => {
        if (this.problem === null) this.setProblem('disconnected');
      }, DISCONNECTED_GRACE_MS);
    });
    return () => {
      if (timer) clearTimeout(timer);
      stop();
      this.problemListeners.delete(listener);
    };
  }

  private setProblem(problem: RepositoryProblem | null): void {
    if (this.problem === problem) return;
    this.problem = problem;
    this.problemListeners.forEach((listener) => listener(problem));
  }

  private listen(target: Query, onData: (value: unknown) => void): Unsubscribe {
    return onValue(
      target,
      (snapshot) => {
        if (this.problem === 'permission') this.setProblem(null);
        onData(snapshot.val());
      },
      () => this.setProblem('permission'),
    );
  }

  watchCurrent(listener: (reading: Reading | null) => void): Unsubscribe {
    return this.whileSignedIn(() =>
      this.listen(ref(this.database, PATHS.current), (value) => {
        const parsed = readingSchema.safeParse(value);
        listener(parsed.success ? parsed.data : null);
      }),
    );
  }

  watchHistory(sinceMs: number, listener: (readings: WithId<Reading>[]) => void): Unsubscribe {
    const latest = query(ref(this.database, PATHS.history), orderByChild('ts'), startAt(sinceMs));
    return this.whileSignedIn(() =>
      this.listen(latest, (value) => listener(parseCollection(readingSchema, value))),
    );
  }

  watchEvents(limit: number, listener: (events: WithId<ThermoEvent>[]) => void): Unsubscribe {
    const latest = query(ref(this.database, PATHS.events), orderByKey(), limitToLast(limit));
    return this.whileSignedIn(() =>
      this.listen(latest, (value) => listener(parseCollection(thermoEventSchema, value))),
    );
  }

  async sendCommand(type: CommandType, profile?: CommandProfile): Promise<void> {
    if (!this.session) throw new Error('not signed in');
    await push(ref(this.database, PATHS.commands), {
      type,
      uid: this.session.uid,
      by: this.session.name,
      ts: serverTimestamp(),
      ...(profile ? { profile } : {}),
    });
  }

  watchProfiles(listener: (profiles: WithId<ProfileDefinition>[]) => void): Unsubscribe {
    return this.whileSignedIn(() =>
      this.listen(ref(this.database, PATHS.profiles), (value) =>
        listener(parseCollection(profileDefinitionSchema, value)),
      ),
    );
  }

  async saveProfile(id: string, profile: ProfileDefinition): Promise<void> {
    if (!this.session) throw new Error('not signed in');
    await set(ref(this.database, `${PATHS.profiles}/${id}`), {
      name: profile.name.trim(),
      min: profile.min,
      max: profile.max,
      by: this.session.name,
      ts: serverTimestamp(),
    });
  }

  async deleteProfile(id: string): Promise<void> {
    await remove(ref(this.database, `${PATHS.profiles}/${id}`));
  }
}
