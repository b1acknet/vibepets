import { option } from '../settings/local';
import { memo, useId, useLayoutEffect, useRef } from 'react';
import { faceColor, type Appearance } from './appearance';
import { Shell } from './Materials';
import { eyes } from './eyes';
import { type Mood, moodFaces } from './moods';
import './avatar.css';

export function Face({ face, relief }: { face: Appearance['face']; relief?: string }) {
  const mask = useId();
  return (
    <g className="eyes" data-face={face} fill={relief ? `url(#${relief})` : 'currentColor'}>
      {relief && (
        <defs>
          <radialGradient id={relief} cx=".34" cy=".17" r=".85">
            <stop stopColor="color-mix(in srgb, currentColor, white 16%)" />
            <stop offset=".44" stopColor="currentColor" />
            <stop offset=".84" stopColor="color-mix(in srgb, currentColor, #171535 17%)" />
            <stop offset="1" stopColor="color-mix(in srgb, currentColor, #a4cdff 16%)" />
          </radialGradient>
        </defs>
      )}
      {eyes[face].map(({ x, y, d, flip }, index) => {
        return (
          <g className="eye" key={index} style={{ transform: `translate(${x}px, ${y}px)` }}>
            {index === 0 && (
              <mask id={mask} maskUnits="userSpaceOnUse" x="-60" y="-60" width="120" height="120">
                <rect x="-60" y="-60" width="120" height="120" fill="white" />
                <path
                  fill="black"
                  className="glimmer"
                  opacity={face === 'bright' ? 1 : 0}
                  d="M-6 -30Q-3 -14 11 -12Q-3 -9 -6 6Q-9 -9 -23 -12Q-9 -14 -6 -30Z"
                />
              </mask>
            )}
            <path
              className="eye-shape"
              d={d}
              mask={`url(#${mask})`}
              transform={flip ? 'scale(-1 1)' : undefined}
            />
          </g>
        );
      })}
    </g>
  );
}

// Eye placement belongs to the head, so a reaction never moves or resizes it.
const eyePlacement: Partial<Record<Appearance['shape'], { offset: number; scale: number }>> = {
  arch: { offset: 75, scale: 0.84 },
  triangle: { offset: 32, scale: 0.79 },
  heart: { offset: 5, scale: 0.79 },
  cat: { offset: 25, scale: 0.92 },
  bear: { offset: 23, scale: 0.91 },
  bunny: { offset: 48, scale: 0.84 },
  drop: { offset: 34, scale: 0.83 },
  cloud: { offset: 31, scale: 0.87 },
  gem: { offset: 6, scale: 0.85 },
  nova: { offset: 5, scale: 0.73 },
  clover: { offset: 6, scale: 0.86 },
};

// The SVG paths interpolate independently. Squash their common parent so the
// expression and head stay together, even when the next change interrupts a bounce.
function useElasticPose(shape: Appearance['shape'], face: Appearance['face'], active: boolean) {
  const group = useRef<SVGGElement>(null);
  const last = useRef({ shape, face });
  const motion = useRef<Animation>(undefined);
  useLayoutEffect(() => {
    const node = group.current;
    const reshape = last.current.shape !== shape;
    const changed = reshape || last.current.face !== face;
    last.current = { shape, face };
    if (
      !node ||
      !active ||
      !changed ||
      !node.animate ||
      option('reduceMotion') ||
      window.matchMedia?.('(prefers-reduced-motion: reduce)').matches
    )
      return;

    const current = getComputedStyle(node).transform;
    motion.current?.cancel();
    const amount = reshape ? 0.075 : 0.035;
    const pose = (t: number, strength: number) => {
      const width = 1 + strength * amount;
      return { offset: t, transform: `scale(${width}, ${1 / width})`, easing: 'ease-in-out' };
    };
    motion.current = node.animate(
      [
        { offset: 0, transform: current, easing: 'ease-out' },
        pose(0.17, 1),
        pose(0.43, -0.75),
        pose(0.67, 0.32),
        pose(0.85, -0.1),
        pose(1, 0),
      ],
      { duration: reshape ? 650 : 490 },
    );
  }, [shape, face, active]);
  return group;
}

interface AvatarProps {
  swatch?: boolean;
  favicon?: boolean;
  look: Appearance;
  still?: boolean;
  badge?: boolean;
  thinking?: boolean;
  mood?: Mood;
  reaction?: Appearance['face'];
}

export const Avatar = memo(function Avatar({
  look,
  still,
  badge = false,
  thinking = false,
  reaction,
  swatch,
  favicon,
  mood,
}: AvatarProps) {
  const id = useId();
  const { color, shape, finish } = look;
  const state = badge || still ? 'idle' : (mood ?? (thinking ? 'working' : 'idle'));
  const face = reaction ?? moodFaces[state] ?? look.face;
  const { offset = 0, scale: shapeScale = 1 } = eyePlacement[shape] ?? {};
  const pose = useElasticPose(shape, face, !badge && !still);
  const ink = shape === 'arch' ? color : faceColor(color);
  const smallScale = shapeScale * (face === 'stars' ? 0.9 : 1);
  const scale = (shapeScale * look.faceSize) / 100;

  return (
    <svg
      viewBox="0 0 320 300"
      aria-hidden="true"
      data-mood={state}
      data-rest={look.rest ?? 'calm'}
      data-shape={shape}
      className={`avatar${!badge && !still ? ' alive' : ''}${thinking ? ' thinking' : ''}`}
      style={{ color: ink }}
    >
      <g className="mood-pose">
        <g ref={pose} className="elastic-pose">
          <g
            className="avatar-body"
            style={{ transform: `scaleX(${badge ? 1 : look.width / 100})` }}
          >
            <Shell
              id={id}
              shape={shape}
              color={color}
              finish={finish}
              small={badge || swatch || still}
              favicon={favicon}
            />
          </g>
          {!swatch && (
            <g
              className="features"
              style={{
                transform: badge
                  ? `translateY(${offset}px) scale(${smallScale})`
                  : `translateY(${offset}px) scale(${scale * Math.min(1, look.width / 100)}, ${scale})`,
              }}
            >
              <Face face={face} relief={!favicon && !badge ? id + 'eyes' : undefined} />
            </g>
          )}
        </g>
      </g>
      {state === 'sleeping' && (
        <g
          className="sleep-sign"
          fill="none"
          stroke="#dee6fa"
          strokeWidth="7"
          strokeLinecap="round"
          strokeLinejoin="round"
        >
          <path d="M259 61h17l-17 18h17" />
          <path d="M282 20h23l-23 26h23" />
        </g>
      )}
      {state === 'love' && (
        <g className="joy-sign" fill="#ff6385">
          <path d="M276 60C216 23 266 2 276 28C290 1 333 26 276 60Z"/>
          <path d="M310 85C279 62 305 51 310 66C318 50 342 62 310 85Z"/>
        </g>
      )}
      {(state === 'joy' || state === 'dance') && (
        <g className="joy-sign" fill="#fff3ba">
          <path d="M268 12Q272 35 292 37Q272 40 268 62Q264 40 244 37Q264 35 268 12Z" />
          <path d="M312 56Q314 70 326 72Q314 74 312 88Q310 74 298 72Q310 70 312 56Z" />
        </g>
      )}
    </svg>
  );
});
