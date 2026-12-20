import { z } from 'zod';
import {
  rests,
  reactionChoices,
  faces,
  faceRange,
  finishes,
  hexPattern,
  keys,
  customShapes,
  widthRange,
  type Appearance,
} from './appearance';
import { randomLook } from './randomLook';

export const avatarLook = z
  .object({
    rest: z.enum(keys(rests)).optional(),
    reaction: z.enum(keys(reactionChoices)).optional(),
    shape: z.enum(keys(customShapes)),
    face: z.enum(keys(faces)),
    finish: z.enum(keys(finishes)),
    color: z.string().regex(hexPattern),
    width: z.number().int().min(widthRange.min).max(widthRange.max),
    faceSize: z.number().int().min(faceRange.min).max(faceRange.max),
  })
  .strict();

export function newAvatar() {
  const initial: Appearance = {
    shape: 'arch',
    face: 'zipply',
    finish: 'satin',
    color: '#0088ff',
    width: 100,
    faceSize: 100,
  };
  return JSON.stringify({ ...initial, ...randomLook(initial) });
}

export function withLook<T extends { avatar_look: string | null }>(row: T) {
  const { avatar_look, ...fields } = row;
  return { ...fields, avatar_look: avatar_look ? (JSON.parse(avatar_look) as Appearance) : null };
}
