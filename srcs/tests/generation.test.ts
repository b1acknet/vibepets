import { describe, expect, it } from 'vitest';
import { randomLook, presetForId } from '../src/shared/avatars/randomLook';
import { avatarLook, newAvatar } from '../src/shared/avatars/server';
import { rests, reactionChoices, type Appearance } from '../src/shared/avatars/appearance';

const look: Appearance = { shape: 'petal', face: 'happy', finish: 'satin', color: '#a07bfa', width: 100, faceSize:100 };
describe('Vibe pet generator', () => {
  it('changes shape, face and color, avoids recent shapes and keeps values valid', () => {
    const recent: Appearance[] = [{...look,shape:'ghost'},{...look,shape:'cat'},{...look,shape:'bear'}];
    for (let i=0;i<200;i++) {
      const next = randomLook(look,recent);
      expect([look.shape,...recent.map(x=>x.shape)]).not.toContain(next.shape);
      expect(next.face).not.toBe(look.face);
      expect(next.color).not.toBe(look.color);
      expect(avatarLook.safeParse({...look,...next}).success).toBe(true);
    }
  });
  it('keeps stable ID fallbacks and emits valid first-generation data', () => {
    expect(presetForId('demo-user')).toEqual(presetForId('demo-user'));
    expect(avatarLook.safeParse(JSON.parse(newAvatar())).success).toBe(true);
  });
  it('contains the original 5 idle states and 12 reaction choices', () => {
    expect(Object.keys(rests)).toHaveLength(5);
    expect(Object.keys(reactionChoices).filter(choice => choice !== 'random')).toHaveLength(12);
  });
});