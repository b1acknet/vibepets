export interface Hsv {
  hue: number;
  saturation: number;
  brightness: number;
}

export function clampUnit(value: number) {
  return Math.max(0, Math.min(1, value));
}

export function fromHex(hex: string, neutralHue = 0): Hsv {
  const channel = (offset: number) => parseInt(hex.slice(offset, offset + 2), 16) / 255;
  const r = channel(1),
    g = channel(3),
    b = channel(5);
  const max = Math.max(r, g, b);
  const min = Math.min(r, g, b);
  const delta = max - min;
  if (!delta) return { hue: neutralHue, saturation: 0, brightness: max };
  const sector =
    max === r ? (g - b) / delta : max === g ? 2 + (b - r) / delta : 4 + (r - g) / delta;
  return { hue: (sector * 60 + 360) % 360, saturation: delta / max, brightness: max };
}

export function toHex({ hue, saturation, brightness }: Hsv) {
  const base = (hue % 360) / 60;
  const channel = (offset: number) => {
    const level = (offset + base) % 6;
    const value = brightness * (1 - saturation * Math.max(0, Math.min(level, 4 - level, 1)));
    return Math.round(value * 255)
      .toString(16)
      .padStart(2, '0');
  };
  return '#' + channel(5) + channel(3) + channel(1);
}
