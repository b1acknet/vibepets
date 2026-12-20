import { reactions, type Appearance } from './appearance';

export const moods = { idle: 'Обычный вид', ...reactions } as const;

export type Mood = keyof typeof moods;
export const moodFaces: Record<Mood, Appearance['face'] | undefined> = {
  idle: undefined,
  joy: 'happy',
  working: 'focus',
  wink: 'wink',
  love: 'hearts',
  dance: 'stars',
  spin: 'moons',
  laugh: 'laugh',
  nod: 'happy',
  bounce: 'spark',
  curious: undefined,
  surprised: 'bright',
  sleeping: 'closed',
};

export function chatMood(
  working: boolean,
  completed: boolean,
  surprise: boolean,
  asleep: boolean,
  composing: boolean,
): Mood {
  if (working) return 'working';
  if (surprise) return 'surprised';
  if (completed) return 'joy';
  if (asleep) return 'sleeping';
  return composing ? 'curious' : 'idle';
}
