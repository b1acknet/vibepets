import type { Appearance } from './appearance';

// Eight clockwise curves per eye, starting at its crown. All expressions share
// the same landmarks, even the inner bend of a smile and the tips of a star.
function oval(rx: number, ry: number, flat = 0) {
  const x = rx + flat;
  const dx = rx * 0.552285;
  const dy = ry * 0.552285;
  return `M0 ${-ry} C
    0 ${-ry} ${flat} ${-ry} ${flat} ${-ry}
    ${flat + dx} ${-ry} ${x} ${-dy} ${x} 0
    ${x} ${dy} ${flat + dx} ${ry} ${flat} ${ry}
    ${flat} ${ry} 0 ${ry} 0 ${ry}
    0 ${ry} ${-flat} ${ry} ${-flat} ${ry}
    ${-flat - dx} ${ry} ${-x} ${dy} ${-x} 0
    ${-x} ${-dy} ${-flat - dx} ${-ry} ${-flat} ${-ry}
    ${-flat} ${-ry} 0 ${-ry} 0 ${-ry} Z`;
}

const smile =
  'M0 -29 C18 -29 34 -12 46 12 49 18 47 26 41 29 35 32 27 30 24 24 15 7 6 -4 0 -4 -6 -4 -15 7 -24 24 -27 30 -35 32 -41 29 -47 26 -49 18 -46 12 -34 -12 -18 -29 0 -29 Z';
const star =
  'M0 -51 C8 -51 7 -24 19 -18 31 -10 51 -9 51 0 51 9 31 10 19 18 7 24 8 51 0 51 -8 51 -7 24 -19 18 -31 10 -51 9 -51 0 -51 -9 -31 -10 -19 -18 -7 -24 -8 -51 0 -51 Z';
const wink =
  'M-14 -34 C-7 -30 11 -19 29 -9 38 -4 37 8 28 13 12 20 -4 27 -17 33 -31 39 -42 18 -26 11 -19 8 -11 4 -3 1 -11 -4 -19 -9 -27 -13 -41 -22 -31 -41 -19 -36 -17 -36 -16 -35 -14 -34 Z';

const heart =
  'M0 -25 C12 -43 34 -43 42 -27 52 -9 36 10 24 22 17 29 10 35 6 38 3 40 1 40 0 40 -1 40 -3 40 -6 38 -10 35 -17 29 -24 22 -36 10 -52 -9 -42 -27 -34 -43 -12 -43 0 -25 Z';
const closed =
  'M0 3 C13 3 24 -4 33 -13 44 -24 57 -9 47 4 35 19 18 26 6 26 4 26 2 26 0 26 -2 26 -4 26 -6 26 -18 26 -35 19 -47 4 -57 -9 -44 -24 -33 -13 -24 -4 -13 3 0 3 Z';
const sleepy =
  'M0 -7 C12 -7 25 -9 35 -13 45 -17 51 -6 45 4 40 18 21 28 8 29 5 29 3 29 0 29 -3 29 -5 29 -8 29 -21 28 -40 18 -45 4 -51 -6 -45 -17 -35 -13 -25 -9 -12 -7 0 -7 Z';
const pixel =
  'M0 -34 C0 -34 22 -34 24 -34 31 -34 34 -31 34 -24 34 -8 34 8 34 24 34 31 31 34 0 34 -31 34 -34 31 -34 24 -34 8 -34 -8 -34 -24 -34 -31 -31 -34 -24 -34 -22 -34 0 -34 0 -34 Z';
const moon =
  'M0 -40 C9 -42 15 -38 10 -30 -4 -15 3 7 20 12 33 16 42 13 36 25 29 37 15 43 0 42 -12 42 -24 36 -30 27 -40 16 -43 5 -40 -9 -38 -20 -33 -29 -22 -34 -14 -38 -9 -40 0 -40 Z';
const focus =
  'M0 -13 C14 -6 24 -4 33 -2 41 0 42 12 34 21 26 30 10 32 0 31 -15 30 -28 24 -34 12 -39 3 -41 -5 -41 -13 -41 -23 -37 -30 -29 -29 -24 -28 -19 -24 -14 -21 -9 -18 -3 -15 0 -13 Z';
const leftWink =
  'M14 -34 C16 -35 36 -37 39 -24 42 -13 26 -11 3 1 14 6 25 10 31 14 44 24 30 40 17 33 4 27 -12 20 -28 13 -37 8 -38 -4 -29 -9 -11 -19 0 -25 7 -30 10 -32 13 -34 14 -34 Z';

type Eye = { x: number; y: number; d: string; flip?: boolean };

function pair(distance: number, y: number, d: string): [Eye, Eye] {
  return [
    { x: 160 - distance, y, d },
    { x: 160 + distance, y, d },
  ];
}

export const eyes: Record<Appearance['face'], [Eye, Eye]> = {
  zipply: pair(59, 150, oval(37, 37, 3)),
  capsules: pair(54.5, 130.5, oval(30.5, 30.5, 16)),
  dots: pair(54, 140, oval(27, 38)),
  happy: pair(59, 141, smile),
  wink: [
    { x: 108, y: 141, d: oval(28, 36) },
    { x: 220, y: 140, d: wink },
  ],
  stars: pair(58, 141, star),
  bright: pair(54, 142, oval(34, 41)),
  sleepy: pair(56, 141, sleepy),
  hearts: pair(56, 144, heart),
  curious: [
    { x: 110, y: 147, d: oval(22, 27) },
    { x: 211, y: 136, d: oval(34, 38) },
  ],
  pixel: pair(56, 145, pixel),
  closed: pair(57, 141, closed),
  moons: pair(54, 141, moon),
  focus: [
    { x: 106, y: 140, d: focus },
    { x: 214, y: 140, d: focus, flip: true },
  ],
  spark: [
    { x: 109, y: 143, d: oval(27, 30) },
    { x: 218, y: 142, d: star },
  ],
  laugh: [
    { x: 104, y: 142, d: wink },
    { x: 216, y: 142, d: leftWink },
  ],
};
