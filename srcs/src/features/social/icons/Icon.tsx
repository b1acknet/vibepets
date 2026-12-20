import type { ButtonHTMLAttributes } from 'react';

const icons = import.meta.glob<string>('./*.svg', {
  eager: true,
  import: 'default',
  query: '?url',
});
export type IconName =
  | 'feed'
  | 'notifications'
  | 'search'
  | 'menu'
  | 'more'
  | 'pen'
  | 'exit'
  | 'close'
  | 'chevron'
  | 'images'
  | 'newChat'
  | 'arrowUp'
  | 'copy'
  | 'messages'
  | 'undo'
  | 'redo'
  | 'rotate'
  | 'flip'
  | 'plus'
  | 'trash'
  | 'marker'
  | 'drawArrow'
  | 'eraser'
  | 'check'
  | 'imageEditing'
  | 'download'
  | 'heart'
  | 'heartFilled'
  | 'share'
  | 'play'
  | 'palette'
  | 'zoom'
  | 'minus'
  | 'settings'
  | 'admin'
  | 'flag';

export function Icon({ name, size }: { name: IconName; size?: number }) {
  return (
    <span
      aria-hidden="true"
      className="social-icon"
      style={{ width: size, height: size, maskImage: `url("${icons['./' + name + '.svg']}")` }}
    />
  );
}

type IconButtonProps = ButtonHTMLAttributes<HTMLButtonElement> & {
  label: string;
  icon: IconName;
  size?: number;
};
export function IconButton({ label, icon, size, className = '', ...props }: IconButtonProps) {
  return (
    <button
      type="button"
      className={`circle ${className}`}
      aria-label={label}
      title={label}
      {...props}
    >
      <Icon name={icon} size={size} />
    </button>
  );
}
