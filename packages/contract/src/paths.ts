export const PATHS = {
  current: 'thermo/current',
  history: 'thermo/history',
  events: 'thermo/events',
  commands: 'thermo/commands',
  profiles: 'thermo/profiles',
  users: 'users',
} as const;

export const userPath = (uid: string) => `${PATHS.users}/${uid}`;
