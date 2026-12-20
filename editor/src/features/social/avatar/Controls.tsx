import { useId, useState, type ReactNode } from 'react';
import { Avatar, Face } from './Avatar';
import {
  faces,
  faceColor,
  faceRange,
  finishes,
  hexPattern,
  keys,
  palette,
  customShapes,
  shapes,
  widthRange,
  type Appearance,
} from './appearance';
import { outlines } from './shapes';
import { Icon } from '../icons/Icon';
import { Slider } from '../photo-editor/Slider';
import { ColorPicker } from './ColorPicker';

export const appearanceSections = {
  shape: 'Форма',
  color: 'Цвет',
  face: 'Глаза',
  details: 'Фактура',
  motion: 'Анимации',
} as const;

export type AppearanceSection = keyof typeof appearanceSections;

interface Props {
  look: Appearance;
  onUpdate: (patch: Partial<Appearance>, group?: keyof Appearance) => void;
  onCommit: () => void;
}

function Choices<T extends string>({
  options,
  value,
  onChange,
  children,
}: {
  options: Record<T, string>;
  value: string;
  onChange: (choice: T) => void;
  children: (choice: T) => ReactNode;
}) {
  return keys(options).map((key) => (
    <button
      type="button"
      key={key}
      className="choice"
      aria-pressed={key === value}
      aria-label={options[key]}
      title={options[key]}
      onClick={() => {
        if (key !== value) onChange(key);
      }}
    >
      {children(key)}
    </button>
  ));
}

function Gallery<T extends string>({
  options,
  label,
  value,
  onChange,
  children,
  expanded,
  toggle,
}: {
  options: Partial<Record<T, string>>;
  label: string;
  value: T;
  onChange: (choice: T) => void;
  children: (choice: T) => ReactNode;
  expanded: boolean;
  toggle: () => void;
}) {
  const id = useId();
  const all = keys(options);
  const quick: T[] = all.slice(0, 5);
  if (!expanded && !quick.includes(value)) quick[4] = value;
  function option(key: T) {
    return (
      <button
        type="button"
        className="choice"
        key={key}
        aria-pressed={key === value}
        title={options[key]}
        aria-label={options[key]}
        onClick={() => {
          if (key !== value) onChange(key);
        }}
      >
        {children(key)}
      </button>
    );
  }
  const title = expanded ? 'Свернуть' : label;
  return (
    <div className="gallery" data-open={expanded} data-count={all.length}>
      <div className="choices">
        {quick.map(option)}
        <button
          type="button"
          className="choice more-choices"
          title={title}
          aria-label={title}
          aria-expanded={expanded}
          aria-controls={id}
          onClick={toggle}
        >
          <Icon name={expanded ? 'chevron' : 'more'} size={21} />
        </button>
      </div>
      <div className="gallery-extra" id={id} inert={!expanded}>
        <div>{expanded && all.slice(5).map(option)}</div>
      </div>
    </div>
  );
}

function Scale({
  label,
  field,
  look,
  onUpdate,
  onCommit,
}: Props & {
  label: string;
  field: 'faceSize' | 'width';
}) {
  const range = field === 'width' ? widthRange : faceRange;
  return (
    <label className="control-line slider">
      {label}
      <Slider
        aria-label={label}
        {...range}
        value={look[field]}
        onChange={(event) => onUpdate({ [field]: event.target.valueAsNumber }, field)}
        onPointerUp={onCommit}
        onKeyUp={onCommit}
        onBlur={onCommit}
      />
      <output>{look[field]}%</output>
    </label>
  );
}

function Colors({ look: { color }, onUpdate, onCommit }: Props) {
  const [hex, setHex] = useState<string>();
  const [picker, setPicker] = useState(false);
  return (
    <>
      <div className="choices colors">
        <Choices options={palette} value={color} onChange={(color) => onUpdate({ color })}>
          {(swatch) => (
            <span className="swatch" style={{ background: swatch, color: faceColor(swatch) }}>
              {color === swatch && <Icon name="check" size={22} />}
            </span>
          )}
        </Choices>
        <button
          type="button"
          className="choice custom-color"
          title="Свой цвет"
          aria-label="Свой цвет"
          aria-haspopup="dialog"
          aria-expanded={picker}
          onClick={() => setPicker(true)}
        >
          {!Object.hasOwn(palette, color) ? (
            <span className="swatch" style={{ background: color, color: faceColor(color) }}>
              <Icon name="palette" size={17} />
            </span>
          ) : (
            <Icon name="palette" size={19} />
          )}
        </button>
      </div>
      <label className="control-line color-field">
        Код цвета
        <input
          type="text"
          aria-label="Код цвета"
          spellCheck={false}
          autoComplete="off"
          maxLength={7}
          value={hex ?? color}
          aria-invalid={hex !== undefined && !hexPattern.test(hex)}
          onFocus={(e) => e.currentTarget.select()}
          onChange={(e) => {
            const value = e.target.value.replace(/^#?/, '#').toLowerCase();
            setHex(value);
            if (hexPattern.test(value)) onUpdate({ color: value }, 'color');
          }}
          onBlur={() => {
            setHex(undefined);
            onCommit();
          }}
          onKeyDown={(e) => {
            if (e.key === 'Enter') {
              e.preventDefault();
              e.currentTarget.blur();
            }
          }}
        />
      </label>
      {picker && (
        <ColorPicker
          initial={color}
          onDismiss={() => setPicker(false)}
          onApply={(value) => {
            if (value !== color) onUpdate({ color: value });
            setPicker(false);
          }}
        />
      )}
    </>
  );
}

const materials = keys(finishes);

function Details({ look, onUpdate }: Props) {
  return (
    <>
      <div className="material-options" role="group" aria-label="Поверхность">
        <span
          className="material-cursor"
          aria-hidden="true"
          style={{
            translate: `${(materials.indexOf(look.finish) % 3) * 100}% ${Math.floor(materials.indexOf(look.finish) / 3) * 100}%`,
          }}
        />
        {materials.map((finish) => (
          <button
            key={finish}
            type="button"
            className="material-option"
            aria-pressed={look.finish === finish}
            onClick={() => {
              if (look.finish !== finish) onUpdate({ finish });
            }}
          >
            <Avatar still look={{ ...look, shape: 'round', width: 100, finish }} swatch />
            <span>{finishes[finish]}</span>
          </button>
        ))}
      </div>
    </>
  );
}

export function Controls({
  section,
  legacyArch,
  expanded,
  toggle,
  ...props
}: Props & {
  section: AppearanceSection;
  legacyArch: boolean;
  expanded: boolean;
  toggle: () => void;
}) {
  const { look, onUpdate } = props;
  switch (section) {
    case 'shape':
      return (
        <>
          <Gallery<Appearance['shape']>
            options={legacyArch ? shapes : customShapes}
            label="Больше форм"
            expanded={expanded}
            toggle={toggle}
            value={look.shape}
            onChange={(shape) => onUpdate({ shape })}
          >
            {(shape) => (
              <svg viewBox="0 0 320 300" aria-hidden="true">
                <path
                  d={outlines[shape]}
                  fill={shape === look.shape ? look.color : 'currentColor'}
                />
              </svg>
            )}
          </Gallery>
          <Scale {...props} field="width" label="Ширина" />
        </>
      );
    case 'face':
      return (
        <>
          <Gallery
            options={faces}
            value={look.face}
            onChange={(face) => onUpdate({ face })}
            label="Больше глаз"
            expanded={expanded}
            toggle={toggle}
          >
            {(face) => (
              <svg viewBox="47 26 226 226" aria-hidden="true">
                <Face face={face} />
              </svg>
            )}
          </Gallery>
          <Scale {...props} field="faceSize" label="Размер" />
        </>
      );
    case 'color':
      return <Colors {...props} />;
    case 'details':
      return <Details {...props} />;
  }
}
