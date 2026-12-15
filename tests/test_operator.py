import tempfile
import unittest
from pathlib import Path
from seneschal.core import Decision
from seneschal.operator import ControlHold, Guidance, Mode, Operator, OperatorMemory
from seneschal.sim import Simulator, ReferencePolicy


class OperatorTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.path = str(Path(self.tmp.name) / 'control.db')
        self.mem = OperatorMemory(self.path)
        self.sim = Simulator()
        self.events = []
        self.op = Operator(self.sim, ReferencePolicy(), self.mem, self.events.append)

    def tearDown(self):
        self.mem.close()
        self.tmp.cleanup()

    def test_start_paused_and_manual_excludes_auto(self):
        with self.assertRaises(ControlHold): self.op.step()
        self.op.play(); self.op.step(); self.op.takeover()
        with self.assertRaises(ControlHold): self.op.step()
        with self.assertRaises(ControlHold): self.op.play()
        self.assertEqual(self.sim.state.revision, 1)
        with self.assertRaises(ControlHold): self.op.pause()

    def test_handoff_adopts_human_state_without_ai_lesson(self):
        self.op.play(); self.op.step(); self.op.takeover()
        self.sim.execute('attack', 1)
        self.sim.execute('attack', 2)
        self.op.handback()
        self.assertEqual(self.op.mode, Mode.PAUSED)
        self.assertEqual(self.mem.latest(), self.sim.state)
        self.assertEqual(len(self.mem.recent()), 1)
        self.assertEqual(self.mem.recall('combat'), [])
        self.mem.close(); self.mem = OperatorMemory(self.path)
        self.op = Operator(self.sim, ReferencePolicy(), self.mem, self.events.append)
        self.assertEqual(self.op.mode, Mode.PAUSED)
        self.op.play(); self.op.step()
        self.assertEqual(self.sim.state.expeditions, 1)
        self.assertEqual(self.mem.latest(), self.sim.state)

    def test_preferred_action_and_clear(self):
        self.op.guide(Guidance(preferred='rest')); self.op.play(); self.op.step()
        self.assertEqual(self.sim.state.gold, 95)
        self.assertEqual(self.op.guidance.preferred, '')
        self.op.step()
        self.assertEqual(self.sim.state.phase, 'combat')

    def test_illegal_preference_holds_before_dispatch(self):
        self.op.guide(Guidance(preferred='attack')); self.op.play()
        with self.assertRaises(ControlHold): self.op.step()
        self.assertEqual(self.op.mode, Mode.PAUSED)
        self.assertEqual(self.sim.state.revision, 0)
        self.assertFalse(self.mem.pending())

    def test_forbidden_action_holds(self):
        self.op.guide(Guidance(forbidden=('embark',))); self.op.play()
        with self.assertRaises(ControlHold): self.op.step()
        self.assertEqual(self.sim.state.revision, 0)

    def test_objective_reaches_guided_policy(self):
        class Guided:
            def decide_guided(self, state, recent, recalled, guidance):
                self.received = guidance.objective
                return Decision('rest', 'Operator prioritizes recovery', 'Recover')
        policy = Guided(); self.op.policy = policy
        self.op.guide(Guidance(objective='Recover first')); self.op.play(); self.op.step()
        self.assertEqual(policy.received, 'Recover first')

    def test_unsupported_objective_does_not_silently_run(self):
        self.op.guide(Guidance(objective='Protect the roster')); self.op.play()
        with self.assertRaises(ControlHold): self.op.step()
        self.assertEqual(self.sim.state.revision, 0)

    def test_guidance_persists_but_play_does_not(self):
        self.op.guide(Guidance(preferred='rest')); self.op.play()
        self.mem.close(); self.mem = OperatorMemory(self.path)
        self.op = Operator(self.sim, ReferencePolicy(), self.mem, self.events.append)
        self.assertEqual(self.op.guidance.preferred, 'rest')
        self.assertEqual(self.op.mode, Mode.PAUSED)

    def test_pending_allows_manual_but_blocks_handback(self):
        self.mem.begin(self.sim.observe(), Decision('embark', 'test', 'test'))
        self.op.takeover()
        self.assertEqual(self.op.mode, Mode.MANUAL)
        with self.assertRaises(RuntimeError): self.op.handback()
        with self.assertRaises(ControlHold): self.op.play()

    def test_external_change_requires_explicit_handback(self):
        self.op.play(); self.op.step(); self.op.pause()
        self.sim.execute('attack', 1)
        with self.assertRaises(ControlHold): self.op.play()
        self.op.takeover(); self.op.handback(); self.op.play(); self.op.step()
        self.assertEqual(self.sim.state.phase, 'loot')

    def test_reentrant_takeover_refuses_during_action(self):
        def emit(event):
            if event['type'] == 'action':
                with self.assertRaises(ControlHold): self.op.takeover()
        self.op.emit = emit
        self.op.play(); self.op.step()
        self.op.takeover()
        self.assertEqual(self.op.mode, Mode.MANUAL)

    def test_conflicting_guidance_rejected(self):
        with self.assertRaises(ValueError): Guidance(preferred='attack', forbidden=('attack',))
