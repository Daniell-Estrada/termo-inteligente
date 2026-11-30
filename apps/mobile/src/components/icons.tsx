import { memo } from 'react';
import Svg, { Circle, G, Line, Path, Rect } from 'react-native-svg';

export interface IconProps {
  size?: number;
  color: string;
  strokeWidth?: number;
}

const ARMS = [0, 60, 120, 180, 240, 300] as const;

export const SnowflakeIcon = memo(function SnowflakeIcon({ size = 24, color, strokeWidth = 2 }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="-12 -12 24 24">
      {ARMS.map((angle) => (
        <Path
          key={angle}
          d="M 0 0 L 0 -10 M 0 -6 L -3 -9 M 0 -6 L 3 -9"
          stroke={color}
          strokeWidth={strokeWidth}
          strokeLinecap="round"
          strokeLinejoin="round"
          fill="none"
          transform={`rotate(${angle})`}
        />
      ))}
    </Svg>
  );
});

export const CapsuleMark = memo(function CapsuleMark({
  size = 24,
  warm,
  cold,
}: {
  size?: number;
  warm: string;
  cold: string;
}) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <G rotation={-45} origin="12, 12">
        <Path d="M 12 7.5 H 7.5 a 4.5 4.5 0 0 0 0 9 H 12 Z" fill={warm} />
        <Path d="M 12 7.5 H 16.5 a 4.5 4.5 0 0 1 0 9 H 12 Z" fill={cold} />
      </G>
    </Svg>
  );
});

export const FanIcon = memo(function FanIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="-12 -12 24 24">
      {[0, 120, 240].map((angle) => (
        <Path key={angle} d="M 0 -1.5 C 3 -4, 2 -10, 0 -10 C -4 -10, -4 -4, 0 -1.5 Z" fill={color} transform={`rotate(${angle})`} />
      ))}
      <Circle r={2} fill={color} />
    </Svg>
  );
});

export const LockIcon = memo(function LockIcon({ size = 24, color, open = false }: IconProps & { open?: boolean }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path
        d={open ? 'M 7 11 V 7 a 5 5 0 0 1 9.6 -2' : 'M 7 11 V 7 a 5 5 0 0 1 10 0 v 4'}
        stroke={color}
        strokeWidth={2}
        strokeLinecap="round"
        fill="none"
      />
      <Rect x={4} y={11} width={16} height={11} rx={3} fill={color} />
    </Svg>
  );
});

export const DropIcon = memo(function DropIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 12 2.5 C 12 2.5 5 10.5 5 15 a 7 7 0 0 0 14 0 C 19 10.5 12 2.5 12 2.5 Z" fill={color} />
    </Svg>
  );
});

export const BoxIcon = memo(function BoxIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 3 7.5 L 12 3 L 21 7.5 V 17 L 12 21.5 L 3 17 Z M 3 7.5 L 12 12 L 21 7.5 M 12 12 V 21.5" stroke={color} strokeWidth={1.8} strokeLinejoin="round" fill="none" />
    </Svg>
  );
});

export const ThermometerIcon = memo(function ThermometerIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 10 4 a 2 2 0 0 1 4 0 v 10.3 a 4 4 0 1 1 -4 0 Z" stroke={color} strokeWidth={1.8} fill="none" />
      <Circle cx={12} cy={17.5} r={2} fill={color} />
      <Line x1={12} y1={9} x2={12} y2={16} stroke={color} strokeWidth={2} strokeLinecap="round" />
    </Svg>
  );
});

export const DoorIcon = memo(function DoorIcon({ size = 24, color, open = false }: IconProps & { open?: boolean }) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Rect x={4} y={3} width={16} height={18} rx={2} stroke={color} strokeWidth={1.8} fill="none" />
      <Path d={open ? 'M 4 3 L 13 6 V 21 L 4 21 Z' : 'M 4 3 H 20 V 21 H 4 Z'} fill={color} opacity={open ? 1 : 0.25} />
      <Circle cx={open ? 11 : 16} cy={13} r={1.2} fill={color} />
    </Svg>
  );
});

export const PulseIcon = memo(function PulseIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 2 12 H 7 L 9.5 5 L 14 19 L 16.5 12 H 22" stroke={color} strokeWidth={2} strokeLinecap="round" strokeLinejoin="round" fill="none" />
    </Svg>
  );
});

export const ClockIcon = memo(function ClockIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Circle cx={12} cy={12} r={9} stroke={color} strokeWidth={1.8} fill="none" />
      <Path d="M 12 7 V 12 L 15.5 14" stroke={color} strokeWidth={2} strokeLinecap="round" fill="none" />
    </Svg>
  );
});

export const BellOffIcon = memo(function BellOffIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 6 16 V 11 a 6 6 0 0 1 12 0 V 16 L 20 18 H 4 Z" stroke={color} strokeWidth={1.8} strokeLinejoin="round" fill="none" />
      <Path d="M 10 21 h 4" stroke={color} strokeWidth={2} strokeLinecap="round" />
      <Line x1={3} y1={3} x2={21} y2={21} stroke={color} strokeWidth={2} strokeLinecap="round" />
    </Svg>
  );
});

export const WarningIcon = memo(function WarningIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 12 3 L 22 20 H 2 Z" fill={color} strokeLinejoin="round" />
      <Rect x={11} y={9} width={2} height={6} rx={1} fill="#0B1220" />
      <Circle cx={12} cy={17.3} r={1.1} fill="#0B1220" />
    </Svg>
  );
});

export const CardIcon = memo(function CardIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Rect x={3} y={5} width={18} height={14} rx={3} stroke={color} strokeWidth={1.8} fill="none" />
      <Rect x={6} y={9} width={5} height={4} rx={1} fill={color} />
      <Line x1={14} y1={10} x2={18} y2={10} stroke={color} strokeWidth={1.6} strokeLinecap="round" />
      <Line x1={14} y1={14} x2={18} y2={14} stroke={color} strokeWidth={1.6} strokeLinecap="round" />
    </Svg>
  );
});

export const PhoneIcon = memo(function PhoneIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Rect x={6.5} y={2.5} width={11} height={19} rx={2.5} stroke={color} strokeWidth={1.8} fill="none" />
      <Line x1={10.5} y1={18} x2={13.5} y2={18} stroke={color} strokeWidth={1.8} strokeLinecap="round" />
    </Svg>
  );
});

export const CheckIcon = memo(function CheckIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 5 12.5 L 10 17.5 L 19 7" stroke={color} strokeWidth={2.4} strokeLinecap="round" strokeLinejoin="round" fill="none" />
    </Svg>
  );
});

export const BellIcon = memo(function BellIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 6 16 V 11 a 6 6 0 0 1 12 0 V 16 L 20 18 H 4 Z" stroke={color} strokeWidth={1.8} strokeLinejoin="round" fill="none" />
      <Path d="M 10 21 h 4" stroke={color} strokeWidth={2} strokeLinecap="round" />
    </Svg>
  );
});

export const LocateIcon = memo(function LocateIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Circle cx={12} cy={12} r={7} stroke={color} strokeWidth={1.8} fill="none" />
      <Circle cx={12} cy={12} r={2.5} fill={color} />
      <Path d="M 12 2 V 5 M 12 19 V 22 M 2 12 H 5 M 19 12 H 22" stroke={color} strokeWidth={1.8} strokeLinecap="round" />
    </Svg>
  );
});

export const RulerIcon = memo(function RulerIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Rect x={3} y={8} width={18} height={8} rx={1.5} stroke={color} strokeWidth={1.8} fill="none" />
      <Path d="M 7 8 V 11 M 11 8 V 12 M 15 8 V 11 M 19 8 V 12" stroke={color} strokeWidth={1.6} strokeLinecap="round" />
    </Svg>
  );
});

export const ResetIcon = memo(function ResetIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 4 12 a 8 8 0 1 0 2.4 -5.7" stroke={color} strokeWidth={1.8} strokeLinecap="round" fill="none" />
      <Path d="M 4 3.5 V 7.5 H 8" stroke={color} strokeWidth={1.8} strokeLinecap="round" strokeLinejoin="round" fill="none" />
    </Svg>
  );
});

export const PowerIcon = memo(function PowerIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 7.5 6.5 a 7.5 7.5 0 1 0 9 0" stroke={color} strokeWidth={1.8} strokeLinecap="round" fill="none" />
      <Line x1={12} y1={3} x2={12} y2={12} stroke={color} strokeWidth={1.8} strokeLinecap="round" />
    </Svg>
  );
});

export const PlusIcon = memo(function PlusIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 12 5 V 19 M 5 12 H 19" stroke={color} strokeWidth={2} strokeLinecap="round" />
    </Svg>
  );
});

export const PencilIcon = memo(function PencilIcon({ size = 24, color }: IconProps) {
  return (
    <Svg width={size} height={size} viewBox="0 0 24 24">
      <Path d="M 4 20 L 5 15.5 L 15.5 5 L 19 8.5 L 8.5 19 Z" stroke={color} strokeWidth={1.8} strokeLinejoin="round" fill="none" />
    </Svg>
  );
});
