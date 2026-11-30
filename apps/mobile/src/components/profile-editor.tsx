import { es, validateProfileDraft, type ProfileDefinition, type ProfileOption } from '@thermo/contract';
import { useState } from 'react';
import {
  ActivityIndicator,
  KeyboardAvoidingView,
  Modal,
  Pressable,
  StyleSheet,
  Text,
  TextInput,
  View,
} from 'react-native';

import { palette, radius, space, typography } from '@/theme/tokens';

const c = es.ui.control;
const FAN_ON_FRACTION = 0.7;
const FAN_OFF_FRACTION = 0.5;

function parseNumber(text: string): number {
  const normalized = text.trim().replace(',', '.');
  return normalized === '' ? Number.NaN : Number(normalized);
}

function formatNumber(value: number): string {
  return Number.isInteger(value) ? String(value) : value.toFixed(1);
}

export function ProfileEditor({
  initial,
  onCancel,
  onSave,
  onDelete,
}: {
  initial: ProfileOption | null;
  onCancel: () => void;
  onSave: (draft: ProfileDefinition, use: boolean) => Promise<void>;
  onDelete?: () => void;
}) {
  const [name, setName] = useState(initial?.name ?? '');
  const [min, setMin] = useState(initial ? formatNumber(initial.min) : '2');
  const [max, setMax] = useState(initial ? formatNumber(initial.max) : '8');
  const [saving, setSaving] = useState(false);
  const [failed, setFailed] = useState(false);

  const minValue = parseNumber(min);
  const maxValue = parseNumber(max);
  const error = validateProfileDraft(name, minValue, maxValue);
  const span = maxValue - minValue;

  const save = async (use: boolean) => {
    if (error) return;
    setSaving(true);
    setFailed(false);
    try {
      await onSave({ name: name.trim(), min: minValue, max: maxValue }, use);
    } catch {
      setFailed(true);
      setSaving(false);
    }
  };

  return (
    <Modal visible transparent animationType="fade" onRequestClose={onCancel} statusBarTranslucent>
      <KeyboardAvoidingView behavior="padding" style={styles.backdrop}>
        <View style={styles.sheet} accessibilityViewIsModal>
          <Text style={styles.title}>{initial ? c.editProfile : c.newProfile}</Text>

          <View style={styles.field}>
            <Text style={styles.label}>{c.profileName}</Text>
            <TextInput
              style={styles.input}
              value={name}
              onChangeText={setName}
              placeholder={c.profileNamePlaceholder}
              placeholderTextColor={palette.textFaint}
              accessibilityLabel={c.profileName}
              maxLength={20}
              autoFocus={!initial}
            />
          </View>

          <View style={styles.row}>
            <View style={[styles.field, styles.half]}>
              <Text style={styles.label}>{c.profileMin}</Text>
              <TextInput
                style={styles.input}
                value={min}
                onChangeText={setMin}
                keyboardType="numbers-and-punctuation"
                accessibilityLabel={c.profileMin}
                selectTextOnFocus
              />
            </View>
            <View style={[styles.field, styles.half]}>
              <Text style={styles.label}>{c.profileMax}</Text>
              <TextInput
                style={styles.input}
                value={max}
                onChangeText={setMax}
                keyboardType="numbers-and-punctuation"
                accessibilityLabel={c.profileMax}
                selectTextOnFocus
              />
            </View>
          </View>

          {error ? (
            <Text style={styles.error} accessibilityRole="alert">
              {c.profileErrors[error]}
            </Text>
          ) : (
            <Text style={styles.note}>
              {c.profileFanNote(minValue + span * FAN_ON_FRACTION, minValue + span * FAN_OFF_FRACTION)}
            </Text>
          )}
          {failed ? (
            <Text style={styles.error} accessibilityRole="alert">
              {c.saveFailed}
            </Text>
          ) : null}

          <View style={styles.actions}>
            {onDelete ? (
              <Pressable accessibilityRole="button" onPress={onDelete} style={styles.delete} disabled={saving}>
                <Text style={styles.deleteText}>{c.deleteProfile}</Text>
              </Pressable>
            ) : null}
            <Pressable accessibilityRole="button" onPress={onCancel} style={styles.secondary} disabled={saving}>
              <Text style={styles.secondaryText}>{c.cancel}</Text>
            </Pressable>
            <Pressable
              accessibilityRole="button"
              onPress={() => save(false)}
              style={[styles.secondary, (error || saving) && styles.disabled]}
              disabled={Boolean(error) || saving}
              accessibilityState={{ disabled: Boolean(error) || saving }}>
              <Text style={styles.secondaryText}>{c.save}</Text>
            </Pressable>
            <Pressable
              accessibilityRole="button"
              onPress={() => save(true)}
              style={[styles.primary, (error || saving) && styles.disabled]}
              disabled={Boolean(error) || saving}
              accessibilityState={{ disabled: Boolean(error) || saving, busy: saving }}>
              {saving ? (
                <ActivityIndicator color={palette.background} />
              ) : (
                <Text style={styles.primaryText}>{c.saveAndUse}</Text>
              )}
            </Pressable>
          </View>
        </View>
      </KeyboardAvoidingView>
    </Modal>
  );
}

const styles = StyleSheet.create({
  backdrop: {
    flex: 1,
    justifyContent: 'center',
    padding: space.xl,
    backgroundColor: 'rgba(3, 7, 15, 0.72)',
  },
  sheet: {
    backgroundColor: palette.surface,
    borderRadius: radius.lg,
    borderCurve: 'continuous',
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: palette.border,
    padding: space.xl,
    gap: space.lg,
  },
  title: { ...typography.heading, color: palette.text, fontSize: 20 },
  field: { gap: space.xs },
  row: { flexDirection: 'row', gap: space.md },
  half: { flex: 1 },
  label: { ...typography.label, color: palette.textMuted },
  input: {
    ...typography.body,
    color: palette.text,
    backgroundColor: palette.surfaceRaised,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: palette.border,
    paddingHorizontal: space.md,
    paddingVertical: space.md,
  },
  note: { ...typography.caption, color: palette.textMuted },
  error: { ...typography.caption, color: palette.danger },
  actions: { flexDirection: 'row', gap: space.sm, justifyContent: 'flex-end', flexWrap: 'wrap' },
  secondary: { paddingVertical: space.md, paddingHorizontal: space.md },
  delete: { paddingVertical: space.md, paddingHorizontal: space.sm, marginRight: 'auto' },
  deleteText: { ...typography.body, color: palette.danger, fontWeight: '600' },
  secondaryText: { ...typography.body, color: palette.textMuted, fontWeight: '600' },
  primary: {
    paddingVertical: space.md,
    paddingHorizontal: space.lg,
    borderRadius: radius.pill,
    backgroundColor: palette.violet,
    minWidth: 132,
    alignItems: 'center',
  },
  primaryText: { ...typography.body, color: palette.background, fontWeight: '700' },
  disabled: { opacity: 0.45 },
});
