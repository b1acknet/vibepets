export const customShapes = {
  ghost: 'Привидение',
  stone: 'Камешек',
  round: 'Круг',
  square: 'Квадрат',
  petal: 'Цветок',
  triangle: 'Треугольник',
  heart: 'Сердце',
  cat: 'Котик',
  bunny: 'Зайчик',
  bear: 'Мишка',
  cloud: 'Облако',
  drop: 'Капля',
  gem: 'Ромб',
  nova: 'Искра',
  clover: 'Клевер',
} as const;

export const shapes = { arch: 'Зипли', ...customShapes } as const;

export const faces = {
  zipply: 'Глаза Зипли',
  capsules: 'Капсулы',
  dots: 'Точки',
  happy: 'Улыбка',
  wink: 'Подмигивание',
  stars: 'Звёзды',
  bright: 'Огоньки',
  sleepy: 'Сонные',
  hearts: 'Сердечки',
  curious: 'Любопытные',
  pixel: 'Пиксели',
  closed: 'Спокойные',
  moons: 'Полумесяцы',
  focus: 'Сосредоточенные',
  spark: 'Сияние',
  laugh: 'Смех',
} as const;

export const finishes = {
  satin: 'Матовый',
  glass: 'Стекло',
  pearl: 'Перламутр',
  metal: 'Металл',
  velvet: 'Бархат',
  knit: 'Вязка',
} as const;

export const palette = {
  '#0088ff': 'Синий',
  '#895aff': 'Фиолетовый',
  '#ff5591': 'Розовый',
  '#ff683d': 'Коралловый',
  '#ffca40': 'Жёлтый',
  '#27d79c': 'Мятный',
  '#4a5967': 'Графит',
} as const;

export const widthRange = { min: 75, max: 115 };
export const faceRange = { min: 65, max: 115 };
export const hexPattern = /^#[0-9a-f]{6}$/i;

export const rests = {
  calm: 'Наблюдает',
  float: 'Парит',
  sway: 'Качается',
  breathe: 'Дышит',
  still: 'Замирает',
} as const;

export const reactions = {
  joy: 'Радость',
  wink: 'Подмигивание',
  love: 'Любовь',
  dance: 'Танец',
  spin: 'Волчок',
  laugh: 'Смех',
  nod: 'Кивок',
  surprised: 'Удивление',
  curious: 'Интерес',
  working: 'Фокус',
  sleeping: 'Сон',
  bounce: 'Прыжок',
} as const;

export const reactionChoices = {random: 'Случайная', ...reactions} as const;

export interface Appearance {
  rest?: keyof typeof rests;
  reaction?: keyof typeof reactionChoices;
  shape: keyof typeof shapes;
  color: string;
  finish: keyof typeof finishes;
  face: keyof typeof faces;
  width: number;
  faceSize: number;
}

export function keys<T extends object>(record: T) {
  return Object.keys(record) as Array<keyof T & string>;
}

export function faceColor(hex: string) {
  const r = parseInt(hex.slice(1, 3), 16);
  const g = parseInt(hex.slice(3, 5), 16);
  const b = parseInt(hex.slice(5, 7), 16);
  return 0.299 * r + 0.587 * g + 0.114 * b > 155 ? '#151515' : '#ffffff';
}
