import type { ComponentProps, CSSProperties } from 'react';
import './slider.css';

type Props = Omit<ComponentProps<'input'>, 'type' | 'min' | 'max' | 'value'> & {
  min: number;
  max: number;
  value: number;
};

export function Slider({ min, max, value, ...props }: Props) {
  const progress = (value - min) / (max - min);
  return (
    <span className="range" style={{ '--progress': progress } as CSSProperties}>
      <input type="range" min={min} max={max} value={value} {...props} />
      <span className="range-track" aria-hidden="true" />
      <span className="range-knob" aria-hidden="true" />
    </span>
  );
}
