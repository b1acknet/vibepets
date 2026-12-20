import { useId, useState, type KeyboardEvent, type PointerEvent } from 'react';
import { hexPattern } from './appearance';
import { Dialog } from '../ui/Dialog';
import { clampUnit, fromHex, toHex } from './color';
import './colorPicker.css';

interface Props {
  initial: string;
  onApply: (color: string) => void;
  onDismiss: () => void;
}

const arrows: Record<string, [number, number]> = {
  ArrowLeft: [-1, 0],
  ArrowRight: [1, 0],
  ArrowDown: [0, -1],
  ArrowUp: [0, 1],
};

export function ColorPicker({ initial, onApply, onDismiss }: Props) {
  const [color, setColor] = useState(() => fromHex(initial));
  const [hexDraft, setHexDraft] = useState<string>();
  const guideId = useId();
  const hex = toHex(color);
  const valid = hexDraft === undefined || hexPattern.test(hexDraft);

  function point(event: PointerEvent<HTMLDivElement>) {
    const { left, top, width, height } = event.currentTarget.getBoundingClientRect();
    setColor((previous) => ({
      ...previous,
      saturation: clampUnit((event.clientX - left) / width),
      brightness: clampUnit(1 - (event.clientY - top) / height),
    }));
    setHexDraft(undefined);
  }

  function move(event: KeyboardEvent<HTMLDivElement>) {
    const direction = arrows[event.key];
    if (!direction) return;
    event.preventDefault();
    const step = event.shiftKey ? 0.05 : 0.01;
    setColor((previous) => ({
      ...previous,
      saturation: clampUnit(previous.saturation + direction[0] * step),
      brightness: clampUnit(previous.brightness + direction[1] * step),
    }));
    setHexDraft(undefined);
  }

  function apply() {
    if (valid) onApply(hex);
  }

  return (
    <Dialog title="Свой цвет" className="color-dialog" onDismiss={onDismiss}>
      <div
        className="color-plane"
        role="group"
        tabIndex={0}
        aria-label="Насыщенность и яркость"
        aria-describedby={guideId}
        style={{ backgroundColor: `hsl(${color.hue}, 100%, 50%)` }}
        onPointerDown={(event) => {
          if (!event.isPrimary || event.button !== 0) return;
          event.currentTarget.setPointerCapture(event.pointerId);
          point(event);
        }}
        onPointerMove={(event) => {
          if (event.currentTarget.hasPointerCapture(event.pointerId)) point(event);
        }}
        onKeyDown={move}
      >
        <span
          className="color-thumb"
          aria-hidden="true"
          style={{
            left: `${color.saturation * 100}%`,
            top: `${(1 - color.brightness) * 100}%`,
            backgroundColor: hex,
          }}
        />
        <span id={guideId} className="color-plane-guide">
          Стрелки влево и вправо меняют насыщенность. Вверх и вниз меняют яркость.
        </span>
      </div>
      <input
        className="hue-slider"
        type="range"
        aria-label="Оттенок"
        min={0}
        max={359}
        step={1}
        value={Math.round(color.hue) % 360}
        onChange={(event) => {
          const hue = event.currentTarget.valueAsNumber;
          setColor((previous) => ({
            hue,
            saturation: previous.saturation || 0.75,
            brightness: previous.brightness || 0.85,
          }));
          setHexDraft(undefined);
        }}
      />
      <div className="color-dialog-actions">
        <label className="hex-chip">
          <span aria-hidden="true" style={{ backgroundColor: hex }} />
          <input
            aria-label="HEX"
            autoComplete="off"
            spellCheck={false}
            maxLength={7}
            value={hexDraft ?? hex}
            aria-invalid={!valid}
            onChange={(event) => {
              const value = '#' + event.currentTarget.value.replace(/^#/, '');
              setHexDraft(value);
              if (hexPattern.test(value)) setColor((previous) => fromHex(value, previous.hue));
            }}
            onKeyDown={(event) => {
              if (event.key === 'Enter' && !event.nativeEvent.isComposing) {
                event.preventDefault();
                apply();
              }
            }}
          />
        </label>
        <button className="pill primary" type="button" disabled={!valid} onClick={apply}>
          Применить
        </button>
      </div>
    </Dialog>
  );
}
