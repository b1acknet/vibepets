import { useState } from 'react';

interface Props {
  label: string;
  compact?: boolean;
  onShuffle: () => void;
}

export function ShuffleButton({ label, compact = false, onShuffle }: Props) {
  const [turns, setTurns] = useState(0);
  return (
    <button
      type="button"
      className={compact ? 'shuffle compact' : 'shuffle surface'}
      aria-label={label}
      title={compact ? label : undefined}
      onClick={() => {
        onShuffle();
        setTurns((count) => count + 1);
      }}
    >
      <svg
        aria-hidden="true"
        className="shuffle-icon"
        viewBox="0 0 24 24"
        width={compact ? 23 : 19}
        fill="currentColor"
      >
        <g style={{ transform: `rotate(${turns * 90 - 12}deg)` }}>
          <rect
            x="3"
            y="3"
            width="18"
            height="18"
            rx="5.3"
            fill="none"
            stroke="currentColor"
            strokeWidth="1.8"
          />
          <circle cx="8" cy="8" r="1.35" />
          <circle cx="16" cy="8" r="1.35" />
          <circle cx="12" cy="12" r="1.35" />
          <circle cx="8" cy="16" r="1.35" />
          <circle cx="16" cy="16" r="1.35" />
        </g>
      </svg>
      {!compact && label}
    </button>
  );
}
