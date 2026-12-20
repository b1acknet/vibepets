import { keys, rests, reactions, reactionChoices, type Appearance } from './appearance';
import { Face } from './Avatar';
import { moodFaces } from './moods';
import './motion-controls.css';

type Props = {look: Appearance; onUpdate: (value: Partial<Appearance>)=>void};

export function MotionControls({look,onUpdate}:Props){
  const selected=look.reaction??'joy';
  return (
    <div className="pet-motions">
      <div role="group" aria-label="В покое">
        <h3>В покое</h3>
        <div className="pet-rest">
          {keys(rests).map(rest=><button type="button" key={rest} aria-pressed={(look.rest??'calm')===rest} onClick={()=>onUpdate({rest})}>{rests[rest]}</button>)}
        </div>
      </div>
      <div role="group" aria-label="По нажатию">
        <div className="reaction-heading">
          <h3>По нажатию</h3>
          <button type="button" aria-pressed={selected==='random'} onClick={()=>onUpdate({reaction:'random'})}>
            <svg width="16" height="16" viewBox="0 0 24 24" fill="none" stroke="currentColor" strokeWidth="2" strokeLinecap="round" strokeLinejoin="round" aria-hidden="true">
              <path d="M3 6h2c6 0 7 12 13 12h3m-3-3 3 3-3 3M3 18h2q3 0 5-3m4-6q2-3 4-3h3m-3-3 3 3-3 3"/>
            </svg>{reactionChoices.random}
          </button>
        </div>
        <div className="pet-reactions">
          {keys(reactions).map(reaction=><button type="button" key={reaction} aria-pressed={selected===reaction} onClick={()=>onUpdate({reaction})}>
            <svg viewBox="48 64 224 145" aria-hidden="true"><Face face={moodFaces[reaction]??'curious'}/></svg>
            {reactions[reaction]}
          </button>)}
        </div>
      </div>
    </div>
  )
}
