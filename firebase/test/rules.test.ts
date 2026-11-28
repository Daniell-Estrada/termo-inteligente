import { readFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

import {
  assertFails,
  assertSucceeds,
  initializeTestEnvironment,
  type RulesTestEnvironment,
} from '@firebase/rules-unit-testing';
import { get, push, ref, serverTimestamp, set, update } from 'firebase/database';
import { afterAll, beforeAll, beforeEach, describe, it } from 'vitest';

const rules = readFileSync(fileURLToPath(new URL('../database.rules.json', import.meta.url)), 'utf8');

let environment: RulesTestEnvironment;

const authorized = () => environment.authenticatedContext('daniel').database();
const stranger = () => environment.authenticatedContext('stranger').database();
const anonymous = () => environment.unauthenticatedContext().database();

const validCommand = (uid = 'daniel', by = 'Daniel') => ({ type: 'UNLOCK', uid, by, ts: serverTimestamp() });

beforeAll(async () => {
  environment = await initializeTestEnvironment({
    projectId: 'demo-thermo',
    database: { rules, host: '127.0.0.1', port: 9000 },
  });
});

beforeEach(async () => {
  await environment.clearDatabase();
  await environment.withSecurityRulesDisabled(async (context) => {
    await set(ref(context.database(), 'users/daniel'), { name: 'Daniel' });
    await set(ref(context.database(), 'thermo/current'), { v: 3, t_in: 21.4 });
  });
});

afterAll(async () => {
  await environment.cleanup();
});

describe('reading', () => {
  it('lets an authorized user read the thermo', async () => {
    await assertSucceeds(get(ref(authorized(), 'thermo/current')));
  });

  it('blocks anonymous users and users not in /users', async () => {
    await assertFails(get(ref(anonymous(), 'thermo/current')));
    await assertFails(get(ref(stranger(), 'thermo/current')));
  });

  it('lets each user read only its own profile', async () => {
    await assertSucceeds(get(ref(authorized(), 'users/daniel')));
    await assertFails(get(ref(authorized(), 'users/someone-else')));
  });
});

describe('writing', () => {
  it('never lets the app write readings, history or events', async () => {
    await assertFails(set(ref(authorized(), 'thermo/current'), { v: 3 }));
    await assertFails(push(ref(authorized(), 'thermo/history'), { v: 3 }));
    await assertFails(push(ref(authorized(), 'thermo/events'), { type: 'LOCKED' }));
    await assertFails(set(ref(authorized(), 'users/daniel'), { name: 'Admin' }));
  });

  it('accepts a well formed command from an authorized user', async () => {
    await assertSucceeds(push(ref(authorized(), 'thermo/commands'), validCommand()));
    await assertSucceeds(
      push(ref(authorized(), 'thermo/commands'), { ...validCommand(), type: 'USE_COLD_CHAIN' }),
    );
  });

  it('rejects commands from strangers and anonymous users', async () => {
    await assertFails(push(ref(stranger(), 'thermo/commands'), validCommand('stranger', 'Daniel')));
    await assertFails(push(ref(anonymous(), 'thermo/commands'), validCommand()));
  });

  it('rejects impersonation, unknown types, client clocks and extra fields', async () => {
    const commands = ref(authorized(), 'thermo/commands');
    await assertFails(push(commands, validCommand('someone-else')));
    await assertFails(push(commands, validCommand('daniel', 'Camilo')));
    await assertFails(push(commands, { ...validCommand(), type: 'FORMAT_DISK' }));
    await assertFails(push(commands, { ...validCommand(), ts: 1 }));
    await assertFails(push(commands, { ...validCommand(), extra: true }));
  });

  it('accepts the new control commands', async () => {
    const commands = ref(authorized(), 'thermo/commands');
    for (const type of ['LOCK', 'UNSILENCE', 'FAN_ON', 'CALIBRATE', 'LOCATE', 'SELF_TEST', 'RESET_STATS', 'REBOOT']) {
      await assertSucceeds(push(commands, { ...validCommand(), type }));
    }
  });

  it('requires a valid profile exactly on USE_PROFILE', async () => {
    const commands = ref(authorized(), 'thermo/commands');
    const profile = { id: 'pabc123', name: 'Insulina', min: 2, max: 8 };
    await assertSucceeds(push(commands, { ...validCommand(), type: 'USE_PROFILE', profile }));
    await assertFails(push(commands, { ...validCommand(), type: 'USE_PROFILE' }));
    await assertFails(push(commands, { ...validCommand(), profile }));
    await assertFails(push(commands, { ...validCommand(), type: 'USE_PROFILE', profile: { ...profile, max: 3 } }));
    await assertFails(push(commands, { ...validCommand(), type: 'USE_PROFILE', profile: { ...profile, id: 'a b' } }));
    await assertFails(push(commands, { ...validCommand(), type: 'USE_PROFILE', profile: { ...profile, min: -30 } }));
  });

  it('does not allow editing or deleting a pending command', async () => {
    const created = push(ref(authorized(), 'thermo/commands'), validCommand());
    await assertSucceeds(created);
    await assertFails(update(ref(authorized(), `thermo/commands/${created.key}`), { type: 'SILENCE' }));
    await assertFails(set(ref(authorized(), `thermo/commands/${created.key}`), null));
  });
});

describe('profiles', () => {
  const profile = () => ({ name: 'Insulina', min: 2, max: 8, by: 'Daniel', ts: serverTimestamp() });

  it('lets an authorized user create, edit and delete a custom profile', async () => {
    await assertSucceeds(set(ref(authorized(), 'thermo/profiles/pabc'), profile()));
    await assertSucceeds(set(ref(authorized(), 'thermo/profiles/pabc'), { ...profile(), max: 12 }));
    await assertSucceeds(set(ref(authorized(), 'thermo/profiles/pabc'), null));
  });

  it('rejects strangers, builtin ids, bad ranges and impersonation', async () => {
    await assertFails(set(ref(stranger(), 'thermo/profiles/pabc'), profile()));
    await assertFails(set(ref(authorized(), 'thermo/profiles/COLD_CHAIN'), profile()));
    await assertFails(set(ref(authorized(), 'thermo/profiles/pabc'), { ...profile(), max: 3 }));
    await assertFails(set(ref(authorized(), 'thermo/profiles/pabc'), { ...profile(), name: '' }));
    await assertFails(set(ref(authorized(), 'thermo/profiles/pabc'), { ...profile(), by: 'Camilo' }));
    await assertFails(set(ref(authorized(), 'thermo/profiles/pabc'), { ...profile(), extra: 1 }));
  });
});
