const defaults = {
  compact: false,
  largeText: false,
  reduceMotion: false,
  autoplay: true,
  loop: true,
  following: false,
  mute: false,
};
export type LocalKey = keyof typeof defaults;
export function readOptions() {
  const result = { ...defaults };
  try {
    const saved = JSON.parse(localStorage.getItem('vibe.interface') ?? '{}');
    for (const key of Object.keys(result) as LocalKey[])
      if (typeof saved?.[key] === 'boolean') result[key] = saved[key];
  } catch {
    /* Storage may be disabled. */
  }
  return result;
}
let options = readOptions();
export function option(key: LocalKey) {
  return options[key];
}
export function saveOption(key: LocalKey, enabled: boolean) {
  options = { ...options, [key]: enabled };
  try {
    localStorage.setItem('vibe.interface', JSON.stringify(options));
  } catch {
    /* Keep changes for this tab. */
  }
  applyOptions();
}
export function applyOptions() {
  for (const key of ['compact', 'largeText', 'reduceMotion'] as const)
    document.documentElement.classList.toggle('vibe-' + key, options[key]);
}
