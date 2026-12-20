import { useState } from 'react';
import { createRoot } from 'react-dom/client';
import '@fontsource-variable/inter';
import './demo.css';
import AvatarEditor from './features/social/avatar/AvatarEditor';
import { Avatar } from './features/social/avatar/Avatar';
import { usePetReaction } from './features/social/avatar/usePetReaction';
import { defaultLook, demoFrom, type Appearance } from './pets';

function Demo() {
  const [look, setLook] = useState<Appearance>(defaultLook);
  const [editing, setEditing] = useState(false);
  const { mood, play, reset } = usePetReaction();
  function assign(next: Appearance) { reset(); setLook(next); }
  return <main className="social-app pet-demo">
    <h1>Питомцы Vibe</h1>
    <p>Нажми на питомца, чтобы увидеть реакцию.</p>
    <button className="demo-pet" aria-label="Реакция питомца" onClick={() => play(look.reaction)}>
      <Avatar look={look} mood={mood} />
    </button>
    <div className="demo-actions">
      <button onClick={() => assign(demoFrom(look))}>Случайный облик</button>
      <button onClick={() => setEditing(true)}>Редактор</button>
    </div>
    <details><summary>Конфигурация питомца</summary><pre>{JSON.stringify(look, null, 2)}</pre></details>
    {editing && <AvatarEditor initial={look} onSave={next => { assign(next); setEditing(false); }} onClose={() => setEditing(false)} />}
  </main>;
}
createRoot(document.getElementById('root')!).render(<Demo />);