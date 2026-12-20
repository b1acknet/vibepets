import { useEffect, useState } from 'react';
import type { Appearance } from './appearance';
import { outlines } from './shapes';

type ShellProps = Pick<Appearance, 'shape' | 'color' | 'finish'> & {
  id: string;
  small?: boolean;
  favicon?: boolean;
};

// The shared SVG clip follows the live, interpolated contour. Knit uses
// the actual yarn silhouette instead. Colour and width never reload a texture.
export function Shell({ id, shape, color, finish, small, favicon }: ShellProps) {
  const url = `${import.meta.env.BASE_URL}surfaces/${small ? 'mini/' : ''}${shape}-${finish}.webp`;
  const [previous, setPrevious] = useState({ url, shape, finish });
  useEffect(() => {
    if (previous.url === url) return;
    const timer = window.setTimeout(() => setPrevious({ url, shape, finish }), 430);
    return () => window.clearTimeout(timer);
  }, [url, previous, shape, finish]);
  if (favicon) return <path d={outlines[shape]} fill={color} />;
  const changing = previous.url !== url;
  function layer(surface: typeof previous, old: boolean) {
    const knit = surface.finish === 'knit';
    const mask = id + surface.shape;
    const maskUrl = `${import.meta.env.BASE_URL}surfaces/${surface.shape}-knit-mask.png`;
    return (
      <g key={surface.url} className={changing ? (old ? 'old-surface' : 'new-surface') : undefined}>
        {knit && (
          <mask id={mask} maskUnits="userSpaceOnUse" x="0" y="0" width="320" height="300">
            <image href={maskUrl} width="320" height="300" />
          </mask>
        )}
        <g
          mask={knit ? `url(#${mask})` : undefined}
          clipPath={knit ? undefined : `url(#${id}outline)`}
        >
          <rect width="320" height="300" fill={color} className="pigment" />
          <image href={surface.url} width="320" height="300" opacity="0.68" />
        </g>
      </g>
    );
  }
  return (
    <>
      <defs>
        <clipPath id={id + 'outline'}>
          <path className="shell" d={outlines[shape]} />
        </clipPath>
      </defs>
      {changing && layer(previous, true)}
      {layer({ url, shape, finish }, false)}
    </>
  );
}
