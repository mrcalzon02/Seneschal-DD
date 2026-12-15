import tempfile
import unittest
from dataclasses import replace
from pathlib import Path
from seneschal.core import Decision
from seneschal.operator import ControlHold, Guidance, Mode
from seneschal.recovery import RecoveryMemory, RecoveryOperator
from seneschal.sim import Simulator, ReferencePolicy


class RecoveryTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.path = str(Path(self.tmp.name) / 'state.db')
        self.mem = RecoveryMemory(self.path)
        self.sim = Simulator()
        self.events = []
        self.op = RecoveryOperator(self.sim, ReferencePolicy(), self.mem, self.events.append)

    def tearDown(self):
        self.mem.close()
        self.tmp.cleanup()

    def pending(self):
        return self.mem.begin(self.sim.observe(), Decision('embark', 'test', 'test'))

    def test_advice_no_dispatch_or_consumption(self):
        self.op.guide(Guidance(preferred='rest'))
        self.op.takeover()
        self.assertEqual(self.op.advise().action, 'rest')
        self.assertEqual(self.op.guidance.preferred, 'rest')
        self.assertEqual(self.mem.guidance().preferred, 'rest')
        self.assertEqual(self.sim.state.revision, 0)
        self.assertEqual(self.mem.recent(), [])
        self.assertFalse(self.events[-1]['executed'])

    def test_advice_respects_restrictions(self):
        self.op.guide(Guidance(forbidden=('embark',)))
        with self.assertRaises(ControlHold): self.op.advise()
        self.op.play()
        with self.assertRaises(ControlHold): self.op.advise()

    def test_advice_rejects_stale_observation(self):
        sim = self.sim
        class Moving:
            def decide(self, *args):
                sim.execute('rest', 0)
                return Decision('embark', 'test', 'test')
        self.op.policy = Moving()
        with self.assertRaises(ControlHold): self.op.advise()
        self.assertFalse(any(e['type'] == 'advice' for e in self.events))

    def test_recovery_unknown_no_replay(self):
        i = self.pending()
        self.sim.execute('embark', 0)
        self.op.takeover(); self.op.reconcile(i, 'Inspected combat state')
        self.assertEqual(self.op.mode, Mode.MANUAL)
        self.assertFalse(self.mem.pending())
        self.assertEqual(self.mem.recent(), [])
        self.assertEqual(self.mem.recall('hamlet'), [])
        self.assertEqual(self.mem.latest(), self.sim.state)
        self.assertEqual(self.events[-1]['outcome'], 'unknown')
        self.op.handback(); self.op.play(); self.op.step()
        self.assertEqual(self.sim.state.revision, 2)
        self.assertEqual(self.mem.recent()[0]['decision']['action'], 'attack')

    def test_recovery_durable_and_duplicate_rejected(self):
        i = self.pending()
        self.op.takeover(); self.op.reconcile(i, 'No change observed')
        self.mem.close(); self.mem = RecoveryMemory(self.path)
        self.op = RecoveryOperator(self.sim, ReferencePolicy(), self.mem, self.events.append)
        self.assertFalse(self.mem.pending())
        self.assertEqual(self.op.mode, Mode.PAUSED)
        self.op.takeover()
        with self.assertRaises(ControlHold): self.op.reconcile(i, 'Again')
        self.op.handback(); self.op.play(); self.op.step()
        self.assertEqual(self.sim.state.revision, 1)

    def test_recovery_requires_manual_and_exact_id_and_note(self):
        i = self.pending()
        with self.assertRaises(ControlHold): self.op.reconcile(i, 'test')
        self.op.takeover()
        with self.assertRaises(ControlHold): self.op.reconcile(i+1, 'test')
        with self.assertRaises(ValueError): self.op.reconcile(i, ' ')
        self.assertTrue(self.mem.pending())
        with self.assertRaises(ControlHold): self.op.advise()

    def test_recovery_rejects_inconsistent_revision(self):
        i = self.pending()
        self.sim.state = replace(self.sim.state, gold=1)
        self.op.takeover()
        with self.assertRaises(ControlHold): self.op.reconcile(i, 'Inconsistent')
        self.assertTrue(self.mem.pending())
