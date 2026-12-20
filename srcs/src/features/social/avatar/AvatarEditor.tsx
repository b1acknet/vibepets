import { MotionControls } from './MotionControls';
import { usePetReaction } from './usePetReaction';
import { useReducer, useState } from 'react';
import { IconButton } from '../icons/Icon';
import { editHistory } from '../photo-editor/history';
import { Avatar } from './Avatar';
import { Controls, appearanceSections, type AppearanceSection } from './Controls';
import { Dialog } from '../ui/Dialog';
import { ShuffleButton } from './ShuffleButton';
import { keys, randomLook, type Appearance } from './appearance';
import './choices.css';
import './editor.css';

interface Props {
  initial: Appearance;
  onSave: (look: Appearance) => void;
  onClose: () => void;
}

export default function AvatarEditor({ initial, onSave, onClose }: Props) {
  const [{ current, past, future }, dispatch] = useReducer(editHistory<Appearance>, {
    current: initial,
    past: [],
    future: [],
  });
  const {mood, play, reset} = usePetReaction();
  const [section, select] = useState<AppearanceSection>('shape');
  const [expanded, expand] = useState(false);
  return (
    <Dialog title="Аватар" className="look-editor" onDismiss={onClose}>
      <div className="preview">
        <button type="button" className="portrait" aria-label="Проверить реакцию" onClick={()=>play(current.reaction)}>
          <Avatar look={current} mood={mood} />
        </button>
        <ShuffleButton
          compact
          label="Случайный аватар"
          onShuffle={() => dispatch({ type: 'update', value: randomLook(current, past.slice(-3)) })}
        />
      </div>
      <div className="look-tabs" role="group" aria-label="Внешность">
        <span
          aria-hidden="true"
          style={{ translate: keys(appearanceSections).indexOf(section) * 100 + '%' }}
        />
        {keys(appearanceSections).map((key) => (
          <button
            type="button"
            key={key}
            aria-pressed={section === key}
            onClick={() => {
              if (section !== key) {
                reset();
                select(key);
                expand(false);
              }
            }}
          >
            {appearanceSections[key]}
          </button>
        ))}
      </div>
      <div className="look-tools" key={section}>
        {section === 'motion' ? <MotionControls look={current} onUpdate={value => {
          dispatch({type:'update',value});
          if(value.reaction) play(value.reaction);
          else reset();
        }}/> : <Controls
          section={section}
          legacyArch={false}
          expanded={expanded}
          toggle={() => expand(!expanded)}
          look={current}
          onUpdate={(value, group) => dispatch({ type: 'update', value, group })}
          onCommit={() => dispatch({ type: 'commit' })}
        />}
      </div>
      <footer>
        <IconButton
          label="Отменить изменение"
          icon="undo"
          disabled={!past.length}
          onClick={() => dispatch({ type: 'undo' })}
        />
        <IconButton
          label="Повторить изменение"
          icon="redo"
          disabled={!future.length}
          onClick={() => dispatch({ type: 'redo' })}
        />
        <button type="button" className="primary" onClick={() => onSave(current)}>
          Готово
        </button>
      </footer>
    </Dialog>
  );
}
