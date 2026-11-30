export interface Point {
  x: number;
  y: number;
  startsSegment?: boolean;
}

export function polar(center: Point, radius: number, angleDeg: number): Point {
  const radians = ((angleDeg - 90) * Math.PI) / 180;
  return { x: center.x + radius * Math.cos(radians), y: center.y + radius * Math.sin(radians) };
}

export function arcPath(center: Point, radius: number, startDeg: number, endDeg: number): string {
  const start = polar(center, radius, startDeg);
  const end = polar(center, radius, endDeg);
  const largeArc = Math.abs(endDeg - startDeg) > 180 ? 1 : 0;
  return `M ${start.x} ${start.y} A ${radius} ${radius} 0 ${largeArc} 1 ${end.x} ${end.y}`;
}

export function clamp01(value: number): number {
  return Math.min(1, Math.max(0, value));
}

export function linePath(points: readonly Point[]): string {
  return points
    .map((point, index) => `${index === 0 || point.startsSegment ? 'M' : 'L'} ${point.x} ${point.y}`)
    .join(' ');
}

export function isolatedPoints(points: readonly Point[]): Point[] {
  return points.filter((point, index) => {
    const next = points[index + 1];
    const startsHere = index === 0 || point.startsSegment === true;
    const endsHere = next === undefined || next.startsSegment === true;
    return startsHere && endsHere;
  });
}

export function polylineLength(points: readonly Point[]): number {
  let length = 0;
  for (let index = 1; index < points.length; index += 1) {
    const previous = points[index - 1];
    const current = points[index];
    if (previous && current && !current.startsSegment) length += Math.hypot(current.x - previous.x, current.y - previous.y);
  }
  return length;
}

export interface Scale {
  (value: number): number;
}

export function linearScale(domain: [number, number], range: [number, number]): Scale {
  const [d0, d1] = domain;
  const [r0, r1] = range;
  const span = d1 - d0 || 1;
  return (value) => r0 + ((value - d0) / span) * (r1 - r0);
}
