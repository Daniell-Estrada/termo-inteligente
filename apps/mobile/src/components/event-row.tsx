import { es, type EventType, type ThermoEvent } from '@thermo/contract';
import { memo, type ComponentType } from 'react';
import { StyleSheet, Text, View } from 'react-native';

import { palette, radius, space, typography } from '@/theme/tokens';

import {
  BellIcon,
  BellOffIcon,
  BoxIcon,
  CardIcon,
  CheckIcon,
  DoorIcon,
  FanIcon,
  LocateIcon,
  LockIcon,
  PhoneIcon,
  PowerIcon,
  PulseIcon,
  ResetIcon,
  RulerIcon,
  SnowflakeIcon,
  ThermometerIcon,
  WarningIcon,
  type IconProps,
} from './icons';

interface EventVisual {
  Icon: ComponentType<IconProps>;
  color: string;
}

const VISUALS: Record<EventType, EventVisual> = {
  SYSTEM_STARTED: { Icon: PulseIcon, color: palette.ice },
  SELF_TEST: { Icon: CheckIcon, color: palette.ok },
  ACCESS_GRANTED: { Icon: CardIcon, color: palette.ok },
  ACCESS_DENIED: { Icon: CardIcon, color: palette.danger },
  REMOTE_UNLOCK: { Icon: PhoneIcon, color: palette.ice },
  BUZZER_SILENCED: { Icon: BellOffIcon, color: palette.warn },
  DOOR_OPENED: { Icon: DoorIcon, color: palette.textMuted },
  DOOR_FORCED: { Icon: WarningIcon, color: palette.danger },
  DOOR_CLOSED: { Icon: DoorIcon, color: palette.textMuted },
  LOCKED: { Icon: LockIcon, color: palette.textMuted },
  ALARM_RAISED: { Icon: WarningIcon, color: palette.danger },
  ALARM_CLEARED: { Icon: CheckIcon, color: palette.ok },
  SAFE_RANGE_REACHED: { Icon: SnowflakeIcon, color: palette.ok },
  CAPACITY_HIGH: { Icon: BoxIcon, color: palette.warn },
  CAPACITY_NORMAL: { Icon: BoxIcon, color: palette.textMuted },
  ITEM_ADDED: { Icon: BoxIcon, color: palette.ice },
  ITEM_REMOVED: { Icon: BoxIcon, color: palette.warn },
  PROFILE_CHANGED: { Icon: ThermometerIcon, color: palette.violet },
  BUZZER_RESUMED: { Icon: BellIcon, color: palette.ok },
  SENSORS_CALIBRATED: { Icon: RulerIcon, color: palette.violet },
  FAN_MODE_CHANGED: { Icon: FanIcon, color: palette.ice },
  LOCATE_STARTED: { Icon: LocateIcon, color: palette.ice },
  STATS_RESET: { Icon: ResetIcon, color: palette.warn },
  REBOOT_REQUESTED: { Icon: PowerIcon, color: palette.danger },
};

export const EventRow = memo(function EventRow({
  event,
  now,
  profileNames,
}: {
  event: ThermoEvent;
  now: number;
  profileNames: Readonly<Record<string, string>>;
}) {
  const { Icon, color } = VISUALS[event.type];
  const detail = es.describeEventDetail(event, profileNames);
  return (
    <View style={styles.row} accessible accessibilityLabel={`${es.eventLabels[event.type]}. ${detail}`}>
      <View style={[styles.badge, { backgroundColor: `${color}22` }]}>
        <Icon size={18} color={color} />
      </View>
      <View style={styles.texts}>
        <Text style={styles.title}>{es.eventLabels[event.type]}</Text>
        {detail ? (
          <Text style={styles.detail} numberOfLines={2}>
            {detail}
          </Text>
        ) : null}
      </View>
      <Text style={styles.time}>{es.formatTimeAgo(now - event.ts)}</Text>
    </View>
  );
});

const styles = StyleSheet.create({
  row: { flexDirection: 'row', alignItems: 'center', gap: space.md, paddingVertical: space.sm },
  badge: {
    width: 38,
    height: 38,
    borderRadius: radius.sm,
    borderCurve: 'continuous',
    alignItems: 'center',
    justifyContent: 'center',
  },
  texts: { flex: 1, gap: 2 },
  title: { ...typography.body, color: palette.text, fontWeight: '600' },
  detail: { ...typography.caption, color: palette.textMuted },
  time: { ...typography.caption, color: palette.textFaint, fontVariant: ['tabular-nums'] },
});
