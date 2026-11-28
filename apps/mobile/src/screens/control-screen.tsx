import {
  FAN_MODE_COMMAND,
  FAN_MODES,
  PROFILE_COMMAND,
  PROFILE_LIMITS,
  es,
  isBuiltinProfile,
  isOffline,
  newProfileId,
  readingProfile,
  toCommandProfile,
  type CommandType,
  type FanMode,
  type ProfileDefinition,
  type ProfileOption,
} from '@thermo/contract';
import { useState } from 'react';
import { Alert, Pressable, StyleSheet, Text, View } from 'react-native';

import { ActionButton, PHASE_TEXT, ProfileRow, Segmented } from '@/components/controls';
import {
  BellIcon,
  BellOffIcon,
  FanIcon,
  LocateIcon,
  LockIcon,
  PlusIcon,
  PowerIcon,
  PulseIcon,
  ResetIcon,
  RulerIcon,
} from '@/components/icons';
import { Card, Screen, SectionLabel } from '@/components/primitives';
import { ProfileEditor } from '@/components/profile-editor';
import { useRepository } from '@/hooks/repository-context';
import { useCurrentReading, useNow, useProfiles } from '@/hooks/thermo-data';
import { useCommand } from '@/hooks/use-command';
import { palette, space, typography } from '@/theme/tokens';

const c = es.ui.control;

const FAN_COMMANDS: readonly CommandType[] = Object.values(FAN_MODE_COMMAND);
const PROFILE_COMMANDS: readonly CommandType[] = [...Object.values(PROFILE_COMMAND), 'USE_PROFILE'];

const FAN_OPTIONS = FAN_MODES.map((mode) => ({ value: mode, title: es.fanModeLabels[mode] }));

function confirm(message: string, onConfirm: () => void, destructive = false) {
  Alert.alert(c.confirmTitle, message, [
    { text: c.cancel, style: 'cancel' },
    { text: c.confirm, style: destructive ? 'destructive' : 'default', onPress: onConfirm },
  ]);
}

function commandFor(profile: ProfileOption): CommandType {
  return isBuiltinProfile(profile.id) ? PROFILE_COMMAND[profile.id] : 'USE_PROFILE';
}

export function ControlScreen() {
  const repository = useRepository();
  const reading = useCurrentReading();
  const now = useNow();
  const { state, send, busy } = useCommand();
  const { custom, options } = useProfiles();
  const [editing, setEditing] = useState<{ open: boolean; profile: ProfileOption | null }>({
    open: false,
    profile: null,
  });
  const offline = isOffline(reading, now);
  const disabled = offline || busy;
  const phaseOf = (...commands: CommandType[]) =>
    state.command !== null && commands.includes(state.command) ? state.phase : 'idle';
  const activeProfile = reading ? readingProfile(reading) : null;
  const unlocked = reading ? !reading.locked : false;
  const silenced = reading?.silenced ?? false;
  const fanMode: FanMode | null = reading?.fan_mode ?? null;

  const activateProfile = (profile: ProfileOption) => {
    const command = commandFor(profile);
    send(command, command === 'USE_PROFILE' ? toCommandProfile(profile) : undefined);
  };

  const chooseProfile = (profile: ProfileOption) => {
    if (profile.id === activeProfile?.id || disabled) return;
    confirm(c.confirmUseProfile(profile.name), () => activateProfile(profile));
  };

  const deleteProfile = (profile: ProfileOption) => {
    if (profile.id === activeProfile?.id) {
      Alert.alert(profile.name, c.profileInUse);
      return;
    }
    confirm(
      c.confirmDeleteProfile(profile.name),
      () => {
        setEditing({ open: false, profile: null });
        repository.deleteProfile(profile.id);
      },
      true,
    );
  };

  const saveProfile = async (draft: ProfileDefinition, use: boolean) => {
    const id = editing.profile?.id ?? newProfileId();
    await repository.saveProfile(id, draft);
    setEditing({ open: false, profile: null });
    const editedActive = id === activeProfile?.id;
    if ((use || editedActive) && !offline) {
      activateProfile({ id, ...draft, builtin: false });
    }
  };

  const newProfile = () => {
    if (custom.length >= PROFILE_LIMITS.maxCustom) {
      Alert.alert(c.newProfile, c.profileLimit(PROFILE_LIMITS.maxCustom));
      return;
    }
    setEditing({ open: true, profile: null });
  };

  const profilePhase = phaseOf(...PROFILE_COMMANDS);
  const fanPhase = phaseOf(...FAN_COMMANDS);

  return (
    <Screen
      title={es.ui.tabs.control}
      subtitle={offline ? <Text style={styles.offline}>{c.offline}</Text> : undefined}>
      <SectionLabel>{c.accessTitle}</SectionLabel>
      {unlocked ? (
        <ActionButton
          title={es.commandLabels.LOCK}
          hint={reading?.door_open ? c.lockOpenHint : c.lockHint}
          icon={<LockIcon size={22} color={palette.warn} open />}
          tint={palette.warn}
          phase={phaseOf('LOCK')}
          disabled={disabled}
          onPress={() => send('LOCK')}
        />
      ) : (
        <ActionButton
          title={es.commandLabels.UNLOCK}
          hint={c.unlockHint}
          icon={<LockIcon size={22} color={palette.ice} />}
          tint={palette.ice}
          phase={phaseOf('UNLOCK')}
          disabled={disabled}
          onPress={() => confirm(c.confirmUnlock, () => send('UNLOCK'))}
        />
      )}
      {silenced ? (
        <ActionButton
          title={es.commandLabels.UNSILENCE}
          hint={c.unsilenceHint}
          icon={<BellIcon size={22} color={palette.ok} />}
          tint={palette.ok}
          phase={phaseOf('UNSILENCE')}
          disabled={disabled}
          onPress={() => send('UNSILENCE')}
        />
      ) : (
        <ActionButton
          title={es.commandLabels.SILENCE}
          hint={c.silenceHint}
          icon={<BellOffIcon size={22} color={palette.warn} />}
          tint={palette.warn}
          phase={phaseOf('SILENCE')}
          disabled={disabled}
          onPress={() => send('SILENCE')}
        />
      )}

      <Card index={2}>
        <View style={styles.cardTitle}>
          <FanIcon size={18} color={palette.ice} />
          <SectionLabel>{c.fanTitle}</SectionLabel>
        </View>
        <Segmented
          options={FAN_OPTIONS}
          active={fanMode}
          disabled={disabled}
          onSelect={(mode) => send(FAN_MODE_COMMAND[mode])}
        />
        <Text style={styles.hint}>{PHASE_TEXT[fanPhase] ?? (fanMode === 'AUTO' ? c.fanAutoHint : c.fanHint)}</Text>
      </Card>

      <Card index={3}>
        <View style={styles.cardHeader}>
          <SectionLabel>{c.profileTitle}</SectionLabel>
          <Pressable
            accessibilityRole="button"
            accessibilityLabel={c.newProfile}
            onPress={newProfile}
            hitSlop={8}
            style={styles.addButton}>
            <PlusIcon size={16} color={palette.violet} />
            <Text style={styles.addText}>{c.newProfile}</Text>
          </Pressable>
        </View>
        <View style={styles.profileList}>
          {options.map((profile) => (
            <ProfileRow
              key={profile.id}
              profile={profile}
              active={profile.id === activeProfile?.id}
              disabled={disabled && profile.id !== activeProfile?.id}
              onPress={() => chooseProfile(profile)}
              onEdit={profile.builtin ? undefined : () => setEditing({ open: true, profile })}
            />
          ))}
          {activeProfile && !options.some((profile) => profile.id === activeProfile.id) ? (
            <ProfileRow profile={activeProfile} active disabled={false} onPress={() => undefined} />
          ) : null}
        </View>
        <Text style={styles.hint}>
          {PHASE_TEXT[profilePhase] ??
            (activeProfile && isBuiltinProfile(activeProfile.id) ? es.profileInfo[activeProfile.id].description : '')}
        </Text>
      </Card>

      <SectionLabel>{c.maintenanceTitle}</SectionLabel>
      <ActionButton
        title={es.commandLabels.LOCATE}
        hint={c.locateHint}
        icon={<LocateIcon size={22} color={palette.ice} />}
        tint={palette.ice}
        phase={phaseOf('LOCATE')}
        disabled={disabled}
        onPress={() => send('LOCATE')}
      />
      <ActionButton
        title={es.commandLabels.SELF_TEST}
        hint={c.selfTestHint}
        icon={<PulseIcon size={22} color={palette.ok} />}
        tint={palette.ok}
        phase={phaseOf('SELF_TEST')}
        disabled={disabled}
        onPress={() => send('SELF_TEST')}
      />
      <ActionButton
        title={es.commandLabels.CALIBRATE}
        hint={c.calibrateHint}
        icon={<RulerIcon size={22} color={palette.violet} />}
        tint={palette.violet}
        phase={phaseOf('CALIBRATE')}
        disabled={disabled}
        onPress={() => confirm(c.confirmCalibrate, () => send('CALIBRATE'))}
      />
      <ActionButton
        title={es.commandLabels.RESET_STATS}
        hint={c.resetStatsHint}
        icon={<ResetIcon size={22} color={palette.warn} />}
        tint={palette.warn}
        phase={phaseOf('RESET_STATS')}
        disabled={disabled}
        onPress={() => confirm(c.confirmResetStats, () => send('RESET_STATS'), true)}
      />
      <ActionButton
        title={es.commandLabels.REBOOT}
        hint={c.rebootHint}
        icon={<PowerIcon size={22} color={palette.danger} />}
        tint={palette.danger}
        phase={phaseOf('REBOOT')}
        disabled={disabled}
        onPress={() => confirm(c.confirmReboot, () => send('REBOOT'), true)}
      />

      {repository.mode === 'firebase' ? (
        <Pressable accessibilityRole="button" onPress={() => repository.signOut()} style={styles.signOut}>
          <Text style={styles.signOutText}>{es.ui.login.signOut}</Text>
        </Pressable>
      ) : null}

      {editing.open ? (
        <ProfileEditor
          initial={editing.profile}
          onCancel={() => setEditing({ open: false, profile: null })}
          onSave={saveProfile}
          onDelete={editing.profile ? () => editing.profile && deleteProfile(editing.profile) : undefined}
        />
      ) : null}
    </Screen>
  );
}

const styles = StyleSheet.create({
  offline: { ...typography.caption, color: palette.warn },
  hint: { ...typography.caption, color: palette.textMuted },
  cardTitle: { flexDirection: 'row', alignItems: 'center', gap: space.sm },
  cardHeader: { flexDirection: 'row', alignItems: 'center', gap: space.sm, justifyContent: 'space-between' },
  addButton: { flexDirection: 'row', alignItems: 'center', gap: space.xs },
  addText: { ...typography.caption, color: palette.violet, fontWeight: '700' },
  profileList: { gap: space.sm },
  signOut: { alignSelf: 'center', padding: space.lg },
  signOutText: { ...typography.body, color: palette.danger, fontWeight: '600' },
});
