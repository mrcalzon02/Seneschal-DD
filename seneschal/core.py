from __future__ import annotations
import json
import sqlite3
from dataclasses import asdict, dataclass
from typing import Protocol

@dataclass(frozen=True)
class Observation:
    revision: int
    phase: str
    gold: int
    hp: int
    enemy_hp: int
    expeditions: int
    legal: tuple[str, ...]

    @classmethod
    def from_json(cls, raw: str) -> Observation:
        data = json.loads(raw)
        data['legal'] = tuple(data['legal'])
        return cls(**data)

@dataclass(frozen=True)
class Decision:
    action: str
    rationale: str
    intention: str

class Bridge(Protocol):
    def observe(self) -> Observation: ...
    def execute(self, action: str, expected_revision: int) -> Observation: ...

class Policy(Protocol):
    def decide(self, state: Observation, recent: list[dict], recalled: list[dict]) -> Decision: ...

class Memory:
    def __init__(self, path: str):
        self.db = sqlite3.connect(path)
        self.db.execute('PRAGMA journal_mode=WAL')
        self.db.execute('PRAGMA synchronous=FULL')
        self.db.executescript('''
        CREATE TABLE IF NOT EXISTS decisions (
            id INTEGER PRIMARY KEY, before_state TEXT NOT NULL, decision TEXT NOT NULL,
            after_state TEXT, status TEXT NOT NULL CHECK(status IN ('pending','verified')));
        CREATE TABLE IF NOT EXISTS lessons (
            id INTEGER PRIMARY KEY, phase TEXT NOT NULL, text TEXT NOT NULL,
            source_id INTEGER NOT NULL UNIQUE REFERENCES decisions(id));
        ''')

    def pending(self) -> bool:
        return bool(self.db.execute("SELECT 1 FROM decisions WHERE status='pending' LIMIT 1").fetchone())

    def recent(self) -> list[dict]:
        rows = self.db.execute("SELECT id, decision, after_state FROM decisions WHERE status='verified' ORDER BY id DESC LIMIT 2").fetchall()
        return [{'id': r[0], 'decision': json.loads(r[1]), 'result': json.loads(r[2])} for r in reversed(rows)]

    def recall(self, phase: str, limit: int = 4) -> list[dict]:
        rows = self.db.execute('SELECT source_id,text FROM lessons WHERE phase=? ORDER BY id DESC LIMIT ?', (phase, limit)).fetchall()
        return [{'source_id': r[0], 'lesson': r[1]} for r in rows]

    def latest(self) -> Observation | None:
        row = self.db.execute("SELECT after_state FROM decisions WHERE status='verified' ORDER BY id DESC LIMIT 1").fetchone()
        return Observation.from_json(row[0]) if row else None

    def begin(self, before: Observation, decision: Decision) -> int:
        with self.db:
            self.db.execute('BEGIN IMMEDIATE')
            if self.pending():
                raise RuntimeError('Unreconciled action; automatic execution stopped')
            cur = self.db.execute("INSERT INTO decisions(before_state,decision,status) VALUES(?,?,'pending')", (json.dumps(asdict(before)),json.dumps(asdict(decision))))
            return int(cur.lastrowid)

    def finish(self, id: int, before: Observation, decision: Decision, after: Observation):
        if after.revision != before.revision + 1:
            raise RuntimeError('Action outcome not verified; reconcile pending action')
        with self.db:
            cur = self.db.execute("UPDATE decisions SET after_state=?,status='verified' WHERE id=? AND status='pending'", (json.dumps(asdict(after)),id))
            if cur.rowcount != 1:
                raise RuntimeError('Missing pending action')
            # Initial deterministic retention rule. No learned consolidation yet.
            if before.phase != after.phase or after.hp < before.hp:
                lesson = f'{decision.action}: phase {before.phase}->{after.phase}; HP {before.hp}->{after.hp}; gold {before.gold}->{after.gold}'
                self.db.execute('INSERT INTO lessons(phase,text,source_id) VALUES(?,?,?)', (before.phase,lesson,id))

    def close(self):
        self.db.close()

class Runtime:
    def __init__(self, bridge: Bridge, policy: Policy, memory: Memory, emit):
        self.bridge, self.policy, self.memory, self.emit = bridge, policy, memory, emit

    def step(self) -> Observation:
        if self.memory.pending():
            raise RuntimeError('Unreconciled action; automatic execution stopped')
        state = self.bridge.observe()
        last = self.memory.latest()
        if last is not None and last != state:
            raise RuntimeError('Live state differs from last verified state; reconcile before continuing')
        self.emit({'type':'observation', 'state':asdict(state)})
        decision = self.policy.decide(state,self.memory.recent(),self.memory.recall(state.phase))
        if decision.action not in state.legal:
            raise ValueError('Illegal action rejected before execution')
        self.emit({'type':'deliberation','summary':decision.rationale,'intention':decision.intention})
        id = self.memory.begin(state,decision)
        self.emit({'type':'action','id':id,'action':decision.action,'revision':state.revision})
        result = self.bridge.execute(decision.action,state.revision)
        if self.bridge.observe() != result:
            raise RuntimeError('Readback mismatch; reconcile pending action')
        self.memory.finish(id,state,decision,result)
        self.emit({'type':'result','id':id,'state':asdict(result)})
        return result
