import { PROFILE_COMMAND, es, isOffline, type CommandType } from '@thermo/contract';
import { Alert, Pressable, StyleSheet, Text } from 'react-native';

import { ActionButton, PHASE_TEXT, ProfileSelector } from '@/components/controls';
import { BellOffIcon, LockIcon } from '@/components/icons';
import { Card, Screen, SectionLabel } from '@/components/primitives';
import { useRepository } from '@/hooks/repository-context';
import { useCurrentReading, useNow } from '@/hooks/thermo-data';
import { useCommand } from '@/hooks/use-command';
import { palette, space, typography } from '@/theme/tokens';

const c = es.ui.control;

const PROFILE_COMMANDS: readonly CommandType[] = Object.values(PROFILE_COMMAND);

function isProfileCommand(command: CommandType | null): boolean {
  return command !== null && PROFILE_COMMANDS.includes(command);
}

function confirm(message: string, onConfirm: () => void) {
  Alert.alert(c.confirmTitle, message, [
    { text: c.cancel, style: 'cancel' },
    { text: c.confirm, onPress: onConfirm },
  ]);
}

export function ControlScreen() {
  const repository = useRepository();
  const reading = useCurrentReading();
  const now = useNow();
  const { state, send, busy } = useCommand();
  const offline = isOffline(reading, now);
  const disabled = offline || busy;
  const phaseOf = (command: CommandType) => (state.command === command ? state.phase : 'idle');

  return (
    <Screen
      title={es.ui.tabs.control}
      subtitle={offline ? <Text style={styles.offline}>{c.offline}</Text> : undefined}>
      <ActionButton
        title={es.commandLabels.UNLOCK}
        hint={c.unlockHint}
        icon={<LockIcon size={22} color={palette.ice} open={reading ? !reading.locked : false} />}
        tint={palette.ice}
        phase={phaseOf('UNLOCK')}
        disabled={disabled}
        onPress={() => confirm(c.confirmUnlock, () => send('UNLOCK'))}
      />
      <ActionButton
        title={es.commandLabels.SILENCE}
        hint={c.silenceHint}
        icon={<BellOffIcon size={22} color={palette.warn} />}
        tint={palette.warn}
        phase={phaseOf('SILENCE')}
        disabled={disabled}
        onPress={() => send('SILENCE')}
      />

      <Card index={2}>
        <SectionLabel>{c.profileTitle}</SectionLabel>
        <ProfileSelector
          active={reading?.profile ?? null}
          disabled={disabled}
          onSelect={(profile) => confirm(c.confirmProfile, () => send(PROFILE_COMMAND[profile]))}
        />
        {reading ? <Text style={styles.profileHint}>{es.profileInfo[reading.profile].description}</Text> : null}
        {isProfileCommand(state.command) && PHASE_TEXT[state.phase] ? (
          <Text style={styles.profileHint}>{PHASE_TEXT[state.phase]}</Text>
        ) : null}
      </Card>

      {repository.mode === 'firebase' ? (
        <Pressable accessibilityRole="button" onPress={() => repository.signOut()} style={styles.signOut}>
          <Text style={styles.signOutText}>{es.ui.login.signOut}</Text>
        </Pressable>
      ) : null}
    </Screen>
  );
}

const styles = StyleSheet.create({
  offline: { ...typography.caption, color: palette.warn },
  profileHint: { ...typography.caption, color: palette.textMuted },
  signOut: { alignSelf: 'center', padding: space.lg },
  signOutText: { ...typography.body, color: palette.danger, fontWeight: '600' },
});
