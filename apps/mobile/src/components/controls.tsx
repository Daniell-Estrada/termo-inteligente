import { es, type Profile } from '@thermo/contract';
import * as Haptics from 'expo-haptics';
import { useEffect, useState, type ReactNode } from 'react';
import { ActivityIndicator, Pressable, StyleSheet, Text, View, type LayoutChangeEvent } from 'react-native';
import Animated, { useAnimatedStyle, useSharedValue, withSpring, withTiming } from 'react-native-reanimated';

import type { CommandPhase } from '@/hooks/use-command';
import { motion, palette, radius, space, typography } from '@/theme/tokens';

import { CheckIcon, WarningIcon } from './icons';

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

const PROFILES: readonly Profile[] = ['CONTROLLED_ROOM', 'COLD_CHAIN'];

export function ProfileSelector({
  active,
  disabled,
  onSelect,
}: {
  active: Profile | null;
  disabled: boolean;
  onSelect: (profile: Profile) => void;
}) {
  const [segmentWidth, setSegmentWidth] = useState(0);
  const offset = useSharedValue(0);
  const activeIndex = active ? PROFILES.indexOf(active) : -1;

  useEffect(() => {
    offset.set(withTiming(Math.max(0, activeIndex) * segmentWidth, { duration: motion.base }));
  }, [activeIndex, segmentWidth, offset]);

  const indicatorStyle = useAnimatedStyle(() => ({ transform: [{ translateX: offset.get() }] }));
  const onLayout = (event: LayoutChangeEvent) =>
    setSegmentWidth((event.nativeEvent.layout.width - space.xs * 2) / PROFILES.length);

  return (
    <View style={styles.segmented} onLayout={onLayout} accessibilityRole="radiogroup">
      {segmentWidth > 0 && activeIndex >= 0 ? (
        <Animated.View style={[styles.indicator, { width: segmentWidth }, indicatorStyle]} />
      ) : null}
      {PROFILES.map((profile) => {
        const info = es.profileInfo[profile];
        const selected = profile === active;
        return (
          <Pressable
            key={profile}
            style={styles.segment}
            disabled={disabled || selected}
            accessibilityRole="radio"
            accessibilityState={{ checked: selected, disabled }}
            onPress={() => {
              Haptics.selectionAsync();
              onSelect(profile);
            }}>
            <Text style={[styles.segmentTitle, selected && styles.segmentTitleActive]}>{info.name}</Text>
            <Text style={styles.segmentRange}>{info.range}</Text>
          </Pressable>
        );
      })}
    </View>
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
});
