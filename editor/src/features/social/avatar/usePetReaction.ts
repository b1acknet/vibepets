import { useEffect, useRef, useState } from 'react';
import { keys, reactions, type Appearance } from './appearance';
import type { Mood } from './moods';

const duration: Partial<Record<Mood,number>> = {working:2450, sleeping:3800, curious:4200, dance:1850, joy:1710, love:1710};

export function usePetReaction(){
  const [mood, setMood] = useState<Mood>('idle');
  const last = useRef<Mood>('idle');
  const timer = useRef<number>(0);
  const frame = useRef<number>(0);
  function cancel(){
    window.clearTimeout(timer.current);
    window.cancelAnimationFrame(frame.current);
  }
  useEffect(()=>cancel, []);
  function reset(){
    cancel();
    setMood('idle');
  }
  function play(choice: Appearance['reaction']='joy'){
    cancel();
    const available=keys(reactions).filter(key=>key!==last.current);
    const next=choice==='random' ? available[Math.floor(Math.random()*available.length)] : choice;
    last.current=next;
    function start(){
      setMood(next);
      timer.current=window.setTimeout(()=>setMood('idle'),duration[next]??1500);
    }
    if(mood===next){
      setMood('idle');
      frame.current=requestAnimationFrame(()=>{frame.current=requestAnimationFrame(start)});
    } else start();
  }
  return {mood,play,reset};
}
