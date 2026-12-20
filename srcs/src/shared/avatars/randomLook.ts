import { customShapes, faces, finishes, keys, type Appearance } from './appearance';

type Preset = Pick<Appearance, 'shape' | 'face' | 'color' | 'finish'>;

const presets: Preset[] = [
  { shape: 'ghost', face: 'zipply', color: '#0088ff', finish: 'satin' },
  { shape: 'round', face: 'happy', color: '#ff925e', finish: 'glass' },
  { shape: 'petal', face: 'stars', color: '#a07bfa', finish: 'pearl' },
  { shape: 'square', face: 'capsules', color: '#748bb4', finish: 'metal' },
  { shape: 'stone', face: 'dots', color: '#27d79c', finish: 'glass' },
  { shape: 'heart', face: 'wink', color: '#f772a5', finish: 'pearl' },
  { shape: 'ghost', face: 'stars', color: '#5e75f6', finish: 'glass' },
  { shape: 'round', face: 'dots', color: '#f3bb64', finish: 'knit' },
  { shape: 'petal', face: 'happy', color: '#69ceec', finish: 'pearl' },
  { shape: 'triangle', face: 'capsules', color: '#a2dc7d', finish: 'satin' },
  { shape: 'stone', face: 'wink', color: '#d6646b', finish: 'velvet' },
  { shape: 'square', face: 'zipply', color: '#7d6fe2', finish: 'pearl' },
];

// Stable fallback for accounts created before avatar customization.
export function presetForId(id: string): Preset {
  let hash = 0;
  for (const char of id) hash = (Math.imul(hash, 31) + char.charCodeAt(0)) >>> 0;
  return presets[hash % presets.length]!;
}

export function randomLook(current: Appearance, recent: readonly Appearance[] = []): Preset {
  const pick = <T>(pool: T[]) => pool[Math.floor(Math.random() * pool.length)]!;
  const shapes = keys(customShapes).filter((s) => s !== current.shape);
  const fresh = shapes.filter((shape) => !recent.some((item) => item.shape === shape));
  const colors = presets
    .map((p) => p.color)
    .filter((color) => color !== current.color.toLowerCase());
  return {
    shape: pick(fresh.length ? fresh : shapes),
    color: pick(colors),
    face: pick(keys(faces).filter((face) => face !== current.face)),
    finish: pick(keys(finishes)),
  };
}
