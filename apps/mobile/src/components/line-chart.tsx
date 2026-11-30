import { isHistoryGap, type Reading } from '@thermo/contract';
import { useEffect, useMemo, useState } from 'react';
import { StyleSheet, Text, View, type LayoutChangeEvent } from 'react-native';
import Animated, { Easing, useAnimatedProps, useSharedValue, withTiming } from 'react-native-reanimated';
import Svg, { Circle, Line, Path, Rect } from 'react-native-svg';

import { isolatedPoints, linearScale, linePath, polylineLength, type Point } from '@/theme/geometry';
import { palette, space, typography } from '@/theme/tokens';

const HEIGHT = 200;
const PADDING = { top: 12, right: 12, bottom: 22, left: 34 };
const AnimatedPath = Animated.createAnimatedComponent(Path);

const LONG_RANGE_MS = 12 * 3_600_000;

const timeLabel = (ts: number, longRange: boolean) =>
  new Date(ts).toLocaleString('es-CO', {
    ...(longRange ? { weekday: 'short' as const } : {}),
    hour: '2-digit',
    minute: '2-digit',
    hour12: false,
  });

export function chartableCount(readings: readonly Reading[]): number {
  return readings.filter((reading) => reading.t_in !== null).length;
}

interface LineChartProps {
  readings: readonly Reading[];
  startMs: number;
  endMs: number;
  animationKey: string;
}

export function LineChart({ readings, startMs, endMs, animationKey }: LineChartProps) {
  const [width, setWidth] = useState(0);
  const draw = useSharedValue(0);

  const chart = useMemo(() => {
    const series = readings.filter((reading) => reading.t_in !== null);
    const first = series[0];
    const last = series[series.length - 1];
    if (width === 0 || !first || !last || series.length < 2) return null;
    const values = series.map((reading) => reading.t_in as number);
    const low = Math.min(...values, last.safe_min) - 1;
    const high = Math.max(...values, last.safe_max) + 1;
    const x = linearScale([startMs, endMs], [PADDING.left, width - PADDING.right]);
    const y = linearScale([low, high], [HEIGHT - PADDING.bottom, PADDING.top]);
    const points: Point[] = series.map((reading, index) => {
      const previous = series[index - 1];
      return {
        x: x(reading.ts),
        y: y(reading.t_in as number),
        startsSegment: previous !== undefined && isHistoryGap(previous.ts, reading.ts),
      };
    });
    return {
      points,
      path: linePath(points),
      isolated: isolatedPoints(points.slice(0, -1)),
      length: polylineLength(points),
      bandTop: y(last.safe_max),
      bandBottom: y(last.safe_min),
      safeMin: last.safe_min,
      safeMax: last.safe_max,
      start: startMs,
      end: endMs,
    };
  }, [readings, width, startMs, endMs]);

  const ready = chart !== null;
  useEffect(() => {
    if (!ready) return;
    draw.set(0);
    draw.set(withTiming(1, { duration: 1_100, easing: Easing.out(Easing.cubic) }));
  }, [animationKey, ready, draw]);

  const pathProps = useAnimatedProps(() => ({ strokeDashoffset: (chart?.length ?? 0) * (1 - draw.get()) }));
  const onLayout = (event: LayoutChangeEvent) => setWidth(event.nativeEvent.layout.width);
  const lastPoint = chart?.points[chart.points.length - 1];

  return (
    <View onLayout={onLayout} style={styles.container}>
      {chart && lastPoint ? (
        <Svg width={width} height={HEIGHT}>
          <Rect
            x={PADDING.left}
            y={chart.bandTop}
            width={width - PADDING.left - PADDING.right}
            height={chart.bandBottom - chart.bandTop}
            fill={palette.okSoft}
          />
          {[chart.bandTop, chart.bandBottom].map((lineY) => (
            <Line
              key={lineY}
              x1={PADDING.left}
              x2={width - PADDING.right}
              y1={lineY}
              y2={lineY}
              stroke={palette.ok}
              strokeOpacity={0.45}
              strokeDasharray="4 5"
            />
          ))}
          <AnimatedPath
            d={chart.path}
            stroke={palette.ice}
            strokeWidth={2.5}
            strokeLinejoin="round"
            strokeLinecap="round"
            strokeDasharray={chart.length}
            animatedProps={pathProps}
            fill="none"
          />
          {chart.isolated.map((point) => (
            <Circle key={`${point.x}-${point.y}`} cx={point.x} cy={point.y} r={2.5} fill={palette.ice} />
          ))}
          <Circle cx={lastPoint.x} cy={lastPoint.y} r={6} fill={palette.iceSoft} />
          <Circle cx={lastPoint.x} cy={lastPoint.y} r={3.5} fill={palette.ice} />
        </Svg>
      ) : null}
      {chart ? (
        <>
          <Text style={[styles.axis, { top: chart.bandTop - 7 }]}>{chart.safeMax}°</Text>
          <Text style={[styles.axis, { top: chart.bandBottom - 7 }]}>{chart.safeMin}°</Text>
          <View style={styles.timeRow}>
            <Text style={styles.time}>{timeLabel(chart.start, chart.end - chart.start > LONG_RANGE_MS)}</Text>
            <Text style={styles.time}>{timeLabel(chart.end, chart.end - chart.start > LONG_RANGE_MS)}</Text>
          </View>
        </>
      ) : null}
    </View>
  );
}

const styles = StyleSheet.create({
  container: { height: HEIGHT, width: '100%' },
  axis: { ...typography.caption, position: 'absolute', left: 0, color: palette.ok, fontSize: 11 },
  timeRow: {
    position: 'absolute',
    bottom: 0,
    left: PADDING.left,
    right: PADDING.right,
    flexDirection: 'row',
    justifyContent: 'space-between',
    paddingTop: space.xs,
  },
  time: { ...typography.caption, color: palette.textFaint, fontSize: 11 },
});
