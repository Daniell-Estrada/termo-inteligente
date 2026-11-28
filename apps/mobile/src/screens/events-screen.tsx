import { es, type ThermoEvent, type WithId } from '@thermo/contract';
import { useCallback, useMemo } from 'react';
import { FlatList, StyleSheet, Text, View, type ListRenderItem } from 'react-native';
import Animated, { FadeInRight } from 'react-native-reanimated';

import { EventRow } from '@/components/event-row';
import { useScreenPadding } from '@/components/primitives';
import { useEvents, useNow, useProfileNames } from '@/hooks/thermo-data';
import { palette, space, typography } from '@/theme/tokens';

const EVENT_LIMIT = 60;
const ROW_STAGGER_MS = 40;
const MAX_STAGGERED_ROWS = 12;
const keyOf = (event: WithId<ThermoEvent>) => event.id;

export function EventsScreen() {
  const events = useEvents(EVENT_LIMIT);
  const now = useNow(15_000);
  const profileNames = useProfileNames();
  const newestFirst = useMemo(() => [...events].reverse(), [events]);
  const padding = useScreenPadding();

  const renderItem = useCallback<ListRenderItem<WithId<ThermoEvent>>>(
    ({ item, index }) => (
      <Animated.View entering={FadeInRight.delay(Math.min(index, MAX_STAGGERED_ROWS) * ROW_STAGGER_MS)}>
        <EventRow event={item} now={now} profileNames={profileNames} />
      </Animated.View>
    ),
    [now, profileNames],
  );

  return (
    <FlatList
      style={styles.list}
      contentContainerStyle={[styles.content, padding]}
      data={newestFirst}
      keyExtractor={keyOf}
      renderItem={renderItem}
      ItemSeparatorComponent={Separator}
      ListHeaderComponent={<Text style={styles.title}>{es.ui.tabs.events}</Text>}
      ListEmptyComponent={<Text style={styles.empty}>{es.ui.events.empty}</Text>}
    />
  );
}

function Separator() {
  return <View style={styles.separator} />;
}

const styles = StyleSheet.create({
  list: { flex: 1, backgroundColor: palette.background },
  content: { padding: space.lg, paddingBottom: space.xxl * 3 },
  title: { ...typography.title, color: palette.text, paddingTop: space.sm, paddingBottom: space.md },
  empty: { ...typography.body, color: palette.textFaint, textAlign: 'center', paddingVertical: space.xxl },
  separator: { height: StyleSheet.hairlineWidth, backgroundColor: palette.border, marginLeft: 50 },
});
