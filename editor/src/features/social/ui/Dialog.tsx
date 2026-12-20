import { useLayoutEffect, useRef, type ReactNode } from 'react';
import { IconButton } from '../icons/Icon';

type Props = {
  title: string;
  children: ReactNode;
  onDismiss: () => void;
  className?: string;
  busy?: boolean;
};

export function Dialog({ title, children, onDismiss, className, busy }: Props) {
  const ref = useRef<HTMLDialogElement>(null);
  useLayoutEffect(() => {
    const node = ref.current!;
    node.showModal();
    return () => node.close();
  }, []);
  return (
    <dialog
      ref={ref}
      aria-label={title}
      className={'social-dialog ' + (className ?? '')}
      aria-busy={busy}
      onCancel={(e) => {
        if (busy) e.preventDefault();
        else onDismiss();
      }}
      onClick={(e) => {
        if (!busy && e.target === e.currentTarget) onDismiss();
      }}
    >
      <div className="dialog-content">
        <header>
          <h2>{title}</h2>
          <IconButton icon="close" label="Закрыть" disabled={busy} onClick={onDismiss} />
        </header>
        {children}
      </div>
    </dialog>
  );
}
