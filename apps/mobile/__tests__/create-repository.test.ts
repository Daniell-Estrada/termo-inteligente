import { firebaseOptionsFromEnv } from '@/services/create-repository';

describe('firebaseOptionsFromEnv', () => {
  it('falls back to demo mode when the configuration is incomplete', () => {
    expect(firebaseOptionsFromEnv({})).toBeNull();
    expect(firebaseOptionsFromEnv({ EXPO_PUBLIC_FIREBASE_API_KEY: 'k' })).toBeNull();
  });

  it('builds Firebase options when key, URL and project are present', () => {
    const options = firebaseOptionsFromEnv({
      EXPO_PUBLIC_FIREBASE_API_KEY: 'k',
      EXPO_PUBLIC_FIREBASE_DATABASE_URL: 'https://demo.firebaseio.com',
      EXPO_PUBLIC_FIREBASE_PROJECT_ID: 'demo',
    });
    expect(options?.databaseURL).toBe('https://demo.firebaseio.com');
  });
});
