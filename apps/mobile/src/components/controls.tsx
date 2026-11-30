import { es, type ProfileOption } from '@thermo/contract';
import * as Haptics from 'expo-haptics';
import { useEffect, useState, type ReactNode } from 'react';
import { ActivityIndicator, Pressable, StyleSheet, Text, View, type LayoutChangeEvent } from 'react-native';
import Animated, { useAnimatedStyle, useSharedValue, withSpring, withTiming } from 'react-native-reanimated';

import type { CommandPhase } from '@/hooks/use-command';
import { motion, palette, radius, space, typography } from '@/theme/tokens';

import { CheckIcon, PencilIcon, WarningIcon } from './icons';

const PRESS_SCALE = 0.97;

export const PHASE_TEXT: Partial<Record<CommandPhase, string>> = {
  sending: es.ui.control.sending,
  waiting: es.ui.control.waiting,
  done: es.ui.control.done,
  failed: es.ui.control.failed,
};

export function ActionButton({
  title,
  hint,
  icon,
  tint,
  phase,
  disabled,
  onPress,
}: {
  title: string;
  hint: string;
  icon: ReactNode;
  tint: string;
  phase: CommandPhase;
  disabled: boolean;
  onPress: () => void;
}) {
  const scale = useSharedValue(1);
  const pressStyle = useAnimatedStyle(() => ({ transform: [{ scale: scale.get() }] }));
  const status = PHASE_TEXT[phase];
  const busy = phase === 'sending' || phase === 'waiting';

  return (
    <Pressable
      accessibilityRole="button"
      accessibilityLabel={title}
      accessibilityHint={hint}
      accessibilityState={{ disabled, busy }}
      disabled={disabled}
      onPressIn={() => {
        scale.set(withSpring(PRESS_SCALE, { damping: 18, stiffness: 400 }));
      }}
      onPressOut={() => {
        scale.set(withSpring(1, { damping: 14, stiffness: 300 }));
      }}
      onPress={() => {
        Haptics.impactAsync(Haptics.ImpactFeedbackStyle.Medium);
        onPress();
      }}>
      <Animated.View style={[styles.action, disabled && styles.disabled, pressStyle]}>
        <View style={[styles.actionIcon, { backgroundColor: `${tint}22` }]}>{icon}</View>
        <View style={styles.actionTexts}>
          <Text style={styles.actionTitle}>{title}</Text>
          <Text style={styles.actionHint}>{status ?? hint}</Text>
        </View>
        {busy ? <ActivityIndicator color={tint} /> : null}
        {phase === 'done' ? <CheckIcon size={22} color={palette.ok} /> : null}
        {phase === 'failed' ? <WarningIcon size={22} color={palette.danger} /> : null}
      </Animated.View>
    </Pressable>
  );
}

export interface SegmentOption<T extends string> {
  value: T;
  title: string;
  subtitle?: string;
}

export function Segmented<T extends string>({
  options,
  active,
  disabled,
  onSelect,
}: {
  options: readonly SegmentOption<T>[];
  active: T | null;
  disabled: boolean;
  onSelect: (value: T) => void;
}) {
  const [segmentWidth, setSegmentWidth] = useState(0);
  const offset = useSharedValue(0);
  const activeIndex = active ? options.findIndex((option) => option.value === active) : -1;

  useEffect(() => {
    offset.set(withTiming(Math.max(0, activeIndex) * segmentWidth, { duration: motion.base }));
  }, [activeIndex, segmentWidth, offset]);

  const indicatorStyle = useAnimatedStyle(() => ({ transform: [{ translateX: offset.get() }] }));
  const onLayout = (event: LayoutChangeEvent) =>
    setSegmentWidth((event.nativeEvent.layout.width - space.xs * 2) / options.length);

  return (
    <View style={[styles.segmented, disabled && styles.disabled]} onLayout={onLayout} accessibilityRole="radiogroup">
      {segmentWidth > 0 && activeIndex >= 0 ? (
        <Animated.View style={[styles.indicator, { width: segmentWidth }, indicatorStyle]} />
      ) : null}
      {options.map((option) => {
        const selected = option.value === active;
        return (
          <Pressable
            key={option.value}
            style={styles.segment}
            disabled={disabled || selected}
            accessibilityRole="radio"
            accessibilityLabel={option.title}
            accessibilityState={{ checked: selected, disabled }}
            onPress={() => {
              Haptics.selectionAsync();
              onSelect(option.value);
            }}>
            <Text style={[styles.segmentTitle, selected && styles.segmentTitleActive]}>{option.title}</Text>
            {option.subtitle ? <Text style={styles.segmentRange}>{option.subtitle}</Text> : null}
          </Pressable>
        );
      })}
    </View>
  );
}

export function ProfileRow({
  profile,
  active,
  disabled,
  onPress,
  onEdit,
}: {
  profile: ProfileOption;
  active: boolean;
  disabled: boolean;
  onPress: () => void;
  onEdit?: () => void;
}) {
  const c = es.ui.control;
  const range = `${es.formatRange(profile.min, profile.max)}`;
  return (
    <Pressable
      accessibilityRole="button"
      accessibilityLabel={`${profile.name}, ${range}`}
      accessibilityState={{ selected: active, disabled }}
      disabled={disabled}
      onPress={() => {
        Haptics.selectionAsync();
        onPress();
      }}
      style={[styles.profileRow, active && styles.profileRowActive, disabled && styles.disabled]}>
      <View style={styles.actionTexts}>
        <Text style={[styles.profileName, active && styles.segmentTitleActive]} numberOfLines={1}>
          {profile.name}
        </Text>
        <Text style={styles.segmentRange}>{range}</Text>
      </View>
      {active ? (
        <Text style={[styles.badge, styles.badgeActive]}>{c.profileActive}</Text>
      ) : profile.builtin ? (
        <Text style={styles.badge}>{c.profileBuiltin}</Text>
      ) : null}
      {onEdit ? (
        <Pressable
          accessibilityRole="button"
          accessibilityLabel={`${c.editProfile} ${profile.name}`}
          onPress={onEdit}
          hitSlop={10}
          style={styles.editButton}>
          <PencilIcon size={18} color={palette.textMuted} />
        </Pressable>
      ) : null}
    </Pressable>
  );
}

const styles = StyleSheet.create({
  action: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: space.md,
    backgroundColor: palette.surface,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    borderWidth: StyleSheet.hairlineWidth,
    borderColor: palette.border,
    padding: space.lg,
  },
  disabled: { opacity: 0.45 },
  actionIcon: {
    width: 44,
    height: 44,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    alignItems: 'center',
    justifyContent: 'center',
  },
  actionTexts: { flex: 1, gap: 2 },
  actionTitle: { ...typography.heading, color: palette.text },
  actionHint: { ...typography.caption, color: palette.textMuted },
  segmented: {
    flexDirection: 'row',
    backgroundColor: palette.surfaceRaised,
    borderRadius: radius.md,
    borderCurve: 'continuous',
    padding: space.xs,
  },
  indicator: {
    position: 'absolute',
    top: space.xs,
    bottom: space.xs,
    left: space.xs,
    backgroundColor: palette.violetSoft,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    borderWidth: 1,
    borderColor: palette.violet,
  },
  segment: { flex: 1, alignItems: 'center', paddingVertical: space.md, gap: 2 },
  segmentTitle: { ...typography.body, color: palette.textMuted, fontWeight: '600' },
  segmentTitleActive: { color: palette.text },
  segmentRange: { ...typography.caption, color: palette.textFaint },
  profileRow: {
    flexDirection: 'row',
    alignItems: 'center',
    gap: space.md,
    paddingVertical: space.md,
    paddingHorizontal: space.md,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    borderWidth: 1,
    borderColor: 'transparent',
    backgroundColor: palette.surfaceRaised,
  },
  profileRowActive: { backgroundColor: palette.violetSoft, borderColor: palette.violet },
  profileName: { ...typography.body, color: palette.textMuted, fontWeight: '600' },
  badge: {
    ...typography.caption,
    fontSize: 11,
    fontWeight: '700',
    color: palette.textFaint,
    paddingHorizontal: space.sm,
    paddingVertical: 2,
    borderRadius: radius.pill,
    backgroundColor: palette.track,
    overflow: 'hidden',
  },
  badgeActive: { color: palette.violet, backgroundColor: palette.background },
  editButton: { padding: space.xs },
});
