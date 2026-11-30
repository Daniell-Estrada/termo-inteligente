import { arcPath, clamp01, isolatedPoints, linearScale, linePath, polar, polylineLength } from '@/theme/geometry';

describe('geometry', () => {
  it('finds readings with no neighbours to draw as dots', () => {
    const points = [
      { x: 0, y: 0 },
      { x: 10, y: 0, startsSegment: true },
      { x: 11, y: 1 },
      { x: 30, y: 2, startsSegment: true },
    ];
    expect(isolatedPoints(points).map((point) => point.x)).toEqual([0, 30]);
  });

  it('places zero degrees at the top of the circle', () => {
    const point = polar({ x: 50, y: 50 }, 10, 0);
    expect(point.x).toBeCloseTo(50);
    expect(point.y).toBeCloseTo(40);
  });

  it('uses the large arc flag for sweeps over 180 degrees', () => {
    expect(arcPath({ x: 0, y: 0 }, 10, -130, 130)).toContain(' 0 1 1 ');
    expect(arcPath({ x: 0, y: 0 }, 10, 0, 90)).toContain(' 0 0 1 ');
  });

  it('maps and clamps linear scales', () => {
    const scale = linearScale([2, 8], [0, 100]);
    expect(scale(5)).toBe(50);
    expect(clamp01(1.4)).toBe(1);
    expect(clamp01(-0.2)).toBe(0);
  });

  it('measures polyline length', () => {
    expect(polylineLength([{ x: 0, y: 0 }, { x: 3, y: 4 }, { x: 3, y: 10 }])).toBe(11);
  });

  it('breaks the line where a new segment starts', () => {
    const points = [
      { x: 0, y: 0 },
      { x: 3, y: 4 },
      { x: 50, y: 4, startsSegment: true },
      { x: 53, y: 8 },
    ];
    expect(linePath(points)).toBe('M 0 0 L 3 4 M 50 4 L 53 8');
    expect(polylineLength(points)).toBe(10);
  });
});
