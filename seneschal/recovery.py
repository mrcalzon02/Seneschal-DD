"""Advisory and uncertain-action recovery for the development simulator."""
import json
from dataclasses import asdict
from .core import Decision, Observation
from .operator import ControlHold, Mode, Operator, OperatorMemory


class RecoveryMemory(OperatorMemory):
    def __init__(self, path):
        super().__init__(path)
        self.db.execute('''CREATE TABLE IF NOT EXISTS uncertain_resolutions (
            decision_id INTEGER PRIMARY KEY REFERENCES decisions(id),
            observed_state TEXT NOT NULL, note TEXT NOT NULL)''')

    def pending_records(self):
        rows = self.db.execute('''SELECT d.id,d.before_state,d.decision FROM decisions d
            LEFT JOIN uncertain_resolutions r ON d.id=r.decision_id
            WHERE d.status='pending' AND r.decision_id IS NULL ORDER BY d.id''').fetchall()
        return [{'id': i, 'before': json.loads(b), 'decision': json.loads(d)} for i,b,d in rows]

    def pending(self):
        return bool(self.pending_records())

    def resolve_uncertain(self, decision_id, observed, note):
        if type(note) is not str or not note.strip() or len(note) > 500:
            raise ValueError('Provide a recovery note of 1..500 characters')
        if type(decision_id) is not int:
            raise ValueError('Expected pending decision ID')
        with self.db:
            self.db.execute('BEGIN IMMEDIATE')
            pending = self.pending_records()
            if len(pending) != 1 or pending[0]['id'] != decision_id:
                raise ControlHold('Pending decision changed; inspect again')
            before = Observation.from_json(json.dumps(pending[0]['before']))
            previous = self.latest()
            for state in (before, previous):
                if state and (observed.revision < state.revision or
                              (observed.revision == state.revision and observed != state)):
                    raise ControlHold('Recovery observation conflicts with recorded state')
            raw = json.dumps(asdict(observed))
            self.db.execute('INSERT INTO uncertain_resolutions VALUES(?,?,?)', (decision_id, raw, note.strip()))
            last_id = self.db.execute("SELECT COALESCE(MAX(id),0) FROM decisions WHERE status='verified'").fetchone()[0]
            self.db.execute('INSERT INTO operator_handoffs(after_id,previous_state,observed_state) VALUES(?,?,?)',
                            (last_id, json.dumps(asdict(previous)) if previous else None, raw))


class RecoveryOperator(Operator):
    def advise(self):
        """Propose a legal action without consuming steering or dispatching input."""
        self._idle()
        if self.mode == Mode.AUTO:
            raise ControlHold('Advice is available while paused or manual')
        if self.memory.pending():
            raise ControlHold('Resolve uncertain outcome before advice')
        self._busy = True
        try:
            state = self.bridge.observe()
            g = self.guidance
            legal = tuple(a for a in state.legal if a not in g.forbidden)
            if g.preferred:
                decision = Decision(g.preferred, 'Operator preferred action.', 'Suggested next action only.')
            else:
                guided = getattr(self.policy, 'decide_guided', None)
                if g.objective and not callable(guided):
                    raise ControlHold('Current policy cannot interpret objective guidance')
                recent, recalled = self.memory.recent(), self.memory.recall(state.phase)
                decision = guided(state, recent, recalled, g) if callable(guided) else self.policy.decide(state, recent, recalled)
            if not isinstance(decision, Decision) or decision.action not in legal:
                raise ControlHold('No legal advice under current restrictions')
            if self.bridge.observe() != state:
                raise ControlHold('State changed; advice discarded')
            self.emit({'type': 'advice', 'revision': state.revision, 'decision': asdict(decision), 'executed': False})
            return decision
        finally:
            self._busy = False

    def reconcile(self, decision_id, note):
        self._idle()
        if self.mode != Mode.MANUAL:
            raise ControlHold('Manual ownership required for recovery')
        observed = self.bridge.observe()
        if self.bridge.observe() != observed:
            raise ControlHold('State is changing; recovery refused')
        self.memory.resolve_uncertain(decision_id, observed, note)
        self.emit({'type': 'recovery', 'decision_id': decision_id, 'outcome': 'unknown',
                   'state': asdict(observed), 'note': note.strip()})
