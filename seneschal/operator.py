"""Single-threaded operator-control prototype; no native game input or UI."""
from dataclasses import asdict, dataclass, replace
from enum import Enum
import json
from .core import Decision, Memory, Runtime, Observation


class Mode(str, Enum):
    PAUSED = 'paused'
    AUTO = 'auto'
    MANUAL = 'manual'


@dataclass(frozen=True)
class Guidance:
    objective: str = ''
    preferred: str = ''
    forbidden: tuple[str, ...] = ()

    def __post_init__(self):
        if type(self.objective) is not str or len(self.objective) > 500:
            raise ValueError('Objective must be text of at most 500 characters')
        if type(self.preferred) is not str or len(self.preferred) > 80:
            raise ValueError('Invalid preferred action')
        if type(self.forbidden) is not tuple or len(self.forbidden) > 32 or any(type(a) is not str or not a or len(a) > 80 for a in self.forbidden):
            raise ValueError('Invalid forbidden action list')
        if self.preferred and self.preferred in self.forbidden:
            raise ValueError('Preferred action is forbidden')


class OperatorMemory(Memory):
    """Human handoffs are observations, not successful AI actions or lessons."""
    def __init__(self, path):
        super().__init__(path)
        self.db.executescript('''
        CREATE TABLE IF NOT EXISTS operator_handoffs (
            id INTEGER PRIMARY KEY, after_id INTEGER NOT NULL,
            previous_state TEXT, observed_state TEXT NOT NULL);
        CREATE TABLE IF NOT EXISTS operator_guidance (
            id INTEGER PRIMARY KEY CHECK(id=1), value TEXT NOT NULL);
        ''')

    def latest(self):
        row = self.db.execute('SELECT after_id, observed_state FROM operator_handoffs ORDER BY id DESC LIMIT 1').fetchone()
        last_id = self.db.execute("SELECT COALESCE(MAX(id),0) FROM decisions WHERE status='verified'").fetchone()[0]
        return Observation.from_json(row[1]) if row and row[0] >= last_id else super().latest()

    def adopt(self, observed):
        with self.db:
            self.db.execute('BEGIN IMMEDIATE')
            if self.pending():
                raise RuntimeError('Pending action requires separate reconciliation')
            previous = self.latest()
            if previous and (observed.revision < previous.revision or (observed.revision == previous.revision and observed != previous)):
                raise RuntimeError('Invalid handoff revision')
            last_id = self.db.execute("SELECT COALESCE(MAX(id),0) FROM decisions WHERE status='verified'").fetchone()[0]
            self.db.execute('INSERT INTO operator_handoffs(after_id,previous_state,observed_state) VALUES(?,?,?)',
                            (last_id, json.dumps(asdict(previous)) if previous else None, json.dumps(asdict(observed))))

    def guidance(self):
        row = self.db.execute('SELECT value FROM operator_guidance WHERE id=1').fetchone()
        if not row:
            return Guidance()
        value = json.loads(row[0])
        value['forbidden'] = tuple(value['forbidden'])
        return Guidance(**value)

    def save_guidance(self, guidance):
        with self.db:
            self.db.execute('INSERT OR REPLACE INTO operator_guidance(id,value) VALUES(1,?)', (json.dumps(asdict(guidance)),))


class ControlHold(RuntimeError):
    pass


class Operator:
    """Call from one event-loop thread, between atomic game actions.

    Native integration must implement a game-thread input ownership barrier.
    This prototype cannot interrupt an already dispatched action.
    """
    def __init__(self, bridge, policy, memory, emit):
        self.bridge, self.policy, self.memory, self.emit = bridge, policy, memory, emit
        self.mode = Mode.PAUSED
        self.guidance = memory.guidance()
        self._busy = False

    def _idle(self):
        if self._busy:
            raise ControlHold('Action in flight; wait for verified boundary')

    def _mode(self, mode):
        self.mode = mode
        self.emit({'type': 'control', 'mode': mode.value})

    def guide(self, guidance):
        self._idle()
        if not isinstance(guidance, Guidance):
            raise TypeError('Expected Guidance')
        self.memory.save_guidance(guidance)
        self.guidance = guidance
        self.emit({'type': 'guidance', 'guidance': asdict(guidance),
                   'objective_supported': callable(getattr(self.policy, 'decide_guided', None))})

    def pause(self):
        self._idle()
        if self.mode == Mode.MANUAL:
            raise ControlHold('Manual ownership requires explicit handback')
        self._mode(Mode.PAUSED)

    def takeover(self):
        self._idle()
        # Human ownership is never denied because an AI outcome is uncertain.
        self._mode(Mode.MANUAL)

    def handback(self):
        self._idle()
        if self.mode != Mode.MANUAL:
            raise ControlHold('Only manual mode may hand back control')
        observed = self.bridge.observe()
        if self.bridge.observe() != observed:
            raise ControlHold('Game state is changing; handback refused')
        self.memory.adopt(observed)
        self._mode(Mode.PAUSED)
        self.emit({'type': 'handoff', 'source': 'human', 'state': asdict(observed)})

    def play(self):
        self._idle()
        if self.mode == Mode.MANUAL:
            raise ControlHold('Explicit handback required')
        if self.memory.pending():
            raise ControlHold('Uncertain action; reconcile before play')
        last = self.memory.latest()
        if last is not None and last != self.bridge.observe():
            raise ControlHold('State changed; take over and hand back explicitly')
        self._mode(Mode.AUTO)

    def decide(self, state, recent, recalled):
        g = self.guidance
        legal = tuple(a for a in state.legal if a not in g.forbidden)
        if g.preferred:
            if g.preferred not in legal:
                raise ControlHold('Preferred action unavailable; revise steering')
            # Consume before dispatch: a crash must never repeat a one-shot directive.
            cleared = replace(g, preferred='')
            self.memory.save_guidance(cleared)
            self.guidance = cleared
            self.emit({'type': 'steering_consumed'})
            return Decision(g.preferred, 'Following explicit operator steering.', 'Execute the selected legal action.')
        guided = getattr(self.policy, 'decide_guided', None)
        if g.objective and not callable(guided):
            raise ControlHold('Current policy cannot interpret objective guidance')
        decision = guided(state, recent, recalled, g) if callable(guided) else self.policy.decide(state, recent, recalled)
        if decision.action not in legal:
            raise ControlHold('Proposed action disallowed; revise steering')
        return decision

    def step(self):
        self._idle()
        if self.mode != Mode.AUTO:
            raise ControlHold('Automation does not own controls')
        self._busy = True
        try:
            return Runtime(self.bridge, self, self.memory, self.emit).step()
        except Exception:
            self._mode(Mode.PAUSED)
            raise
        finally:
            self._busy = False
