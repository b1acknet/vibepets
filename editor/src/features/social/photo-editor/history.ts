export interface History<T> {
  past: T[];
  current: T;
  future: T[];
  group?: keyof T;
}

type Change<T> =
  | { type: 'update'; value: Partial<T>; group?: keyof T }
  | { type: 'undo' | 'redo' | 'commit' };

export function editHistory<T>(state: History<T>, action: Change<T>): History<T> {
  const { current, past, future } = state;
  switch (action.type) {
    case 'undo':
      return past.length
        ? { past: past.slice(0, -1), current: past.at(-1)!, future: [current, ...future] }
        : state;
    case 'redo':
      return future.length
        ? { past: [...past, current], current: future[0]!, future: future.slice(1) }
        : state;
    case 'commit':
      return { ...state, group: undefined };
    case 'update': {
      const fields = Object.keys(action.value) as (keyof T)[];
      if (fields.every((key) => current[key] === action.value[key])) return state;
      // Dragging a slider should create just one undo step.
      const merge = action.group && action.group === state.group;
      return {
        past: merge ? past : [...past.slice(-39), current],
        current: { ...current, ...action.value },
        future: [],
        group: action.group,
      };
    }
  }
}
