import type { ThermoStatus } from '@thermo/contract';
import type { TextStyle } from 'react-native';

export const palette = {
  background: '#0B1220',
  surface: '#111A2E',
  surfaceRaised: '#17223A',
  border: '#22304D',
  text: '#E8EEF9',
  textMuted: '#8A9BB8',
  textFaint: '#5A6A88',
  ice: '#5CC8FF',
  iceSoft: 'rgba(92, 200, 255, 0.14)',
  ok: '#34D399',
  okSoft: 'rgba(52, 211, 153, 0.14)',
  warn: '#FBBF24',
  warnSoft: 'rgba(251, 191, 36, 0.14)',
  danger: '#F87171',
  dangerSoft: 'rgba(248, 113, 113, 0.16)',
  violet: '#A78BFA',
  violetSoft: 'rgba(167, 139, 250, 0.14)',
  track: '#1E2A44',
} as const;

export const radius = { sm: 10, md: 16, lg: 24, pill: 999 } as const;

export const space = { xs: 4, sm: 8, md: 12, lg: 16, xl: 24, xxl: 32 } as const;

export const typography = {
  hero: { fontSize: 56, fontWeight: '200', letterSpacing: -1.5, fontVariant: ['tabular-nums'] },
  title: { fontSize: 28, fontWeight: '700', letterSpacing: -0.5 },
  heading: { fontSize: 17, fontWeight: '600' },
  label: { fontSize: 11, fontWeight: '700', letterSpacing: 1.2, textTransform: 'uppercase' },
  body: { fontSize: 15, fontWeight: '400' },
  value: { fontSize: 20, fontWeight: '600', fontVariant: ['tabular-nums'] },
  caption: { fontSize: 13, fontWeight: '400' },
} as const satisfies Record<string, TextStyle>;

export const statusTone: Record<ThermoStatus, { color: string; soft: string }> = {
  ok: { color: palette.ok, soft: palette.okSoft },
  alarm: { color: palette.danger, soft: palette.dangerSoft },
  out_of_range: { color: palette.warn, soft: palette.warnSoft },
  offline: { color: palette.textMuted, soft: palette.track },
  unknown: { color: palette.ice, soft: palette.iceSoft },
};

export const motion = {
  quick: 180,
  base: 320,
  slow: 700,
  stagger: 70,
} as const;
