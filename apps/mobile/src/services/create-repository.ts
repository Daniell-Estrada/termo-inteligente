import type { FirebaseOptions } from 'firebase/app';

import { DemoThermoRepository } from './demo-repository';
import { FirebaseThermoRepository } from './firebase-repository';
import type { ThermoRepository } from './thermo-repository';

export function firebaseOptionsFromEnv(env: Record<string, string | undefined>): FirebaseOptions | null {
  const options = {
    apiKey: env.EXPO_PUBLIC_FIREBASE_API_KEY,
    authDomain: env.EXPO_PUBLIC_FIREBASE_AUTH_DOMAIN,
    databaseURL: env.EXPO_PUBLIC_FIREBASE_DATABASE_URL,
    projectId: env.EXPO_PUBLIC_FIREBASE_PROJECT_ID,
    appId: env.EXPO_PUBLIC_FIREBASE_APP_ID,
  };
  return options.apiKey && options.databaseURL && options.projectId ? options : null;
}

export function createRepository(): ThermoRepository {
  const options = firebaseOptionsFromEnv({
    EXPO_PUBLIC_FIREBASE_API_KEY: process.env.EXPO_PUBLIC_FIREBASE_API_KEY,
    EXPO_PUBLIC_FIREBASE_AUTH_DOMAIN: process.env.EXPO_PUBLIC_FIREBASE_AUTH_DOMAIN,
    EXPO_PUBLIC_FIREBASE_DATABASE_URL: process.env.EXPO_PUBLIC_FIREBASE_DATABASE_URL,
    EXPO_PUBLIC_FIREBASE_PROJECT_ID: process.env.EXPO_PUBLIC_FIREBASE_PROJECT_ID,
    EXPO_PUBLIC_FIREBASE_APP_ID: process.env.EXPO_PUBLIC_FIREBASE_APP_ID,
  });
  return options ? new FirebaseThermoRepository(options) : new DemoThermoRepository();
}
