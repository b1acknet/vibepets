import { randomLook, type Appearance } from './features/social/avatar/appearance';
export { Avatar } from './features/social/avatar/Avatar';
export { default as AvatarEditor } from './features/social/avatar/AvatarEditor';
export { usePetReaction } from './features/social/avatar/usePetReaction';
export { randomLook, presetForId, type Appearance } from './features/social/avatar/appearance';
export const defaultLook: Appearance = { shape: 'petal', face: 'happy', finish: 'satin', color: '#a07bfa', width: 100, faceSize: 100 };
export function demoFrom(look: Appearance, recent: readonly Appearance[] = []): Appearance {
  return { ...look, ...randomLook(look, recent) };
}