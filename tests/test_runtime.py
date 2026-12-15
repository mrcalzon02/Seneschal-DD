import tempfile
import unittest
from dataclasses import replace
from pathlib import Path
from seneschal.core import Decision, Memory, Runtime
from seneschal.sim import Simulator, ReferencePolicy

class RuntimeTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.path = str(Path(self.temp.name)/'state.db')
        self.mem = Memory(self.path)
        self.sim = Simulator()
        self.events = []
        self.runtime = Runtime(self.sim,ReferencePolicy(),self.mem,self.events.append)
    def tearDown(self):
        self.mem.close(); self.temp.cleanup()
    def test_complete_expedition(self):
        for _ in range(4): self.runtime.step()
        self.assertEqual(self.sim.state.expeditions,1)
        self.assertEqual(self.sim.state.gold,115)
        self.assertEqual([x['type'] for x in self.events[:4]],['observation','deliberation','action','result'])
    def test_context_and_restart(self):
        for _ in range(5): self.runtime.step()
        self.assertEqual(len(self.mem.recent()),2)
        self.assertTrue(self.mem.recall('combat'))
        expected = self.sim.state
        self.mem.close(); self.mem=Memory(self.path)
        self.assertEqual(self.mem.latest(),expected)
        resumed = Runtime(Simulator(self.mem.latest()),ReferencePolicy(),self.mem,self.events.append)
        self.assertEqual(resumed.step().revision,expected.revision+1)
    def test_stale_command(self):
        with self.assertRaises(ValueError): self.sim.execute('embark',99)
        self.assertEqual(self.sim.state.revision,0)
    def test_illegal_policy(self):
        class Bad:
            def decide(self,*args): return Decision('delete_save','bad','bad')
        self.runtime.policy=Bad()
        with self.assertRaises(ValueError): self.runtime.step()
        self.assertFalse(self.mem.pending())
        self.assertEqual(self.sim.state.revision,0)
    def test_pending_blocks_restart(self):
        self.mem.begin(self.sim.observe(),Decision('embark','test','test'))
        self.mem.close(); self.mem=Memory(self.path)
        r=Runtime(self.sim,ReferencePolicy(),self.mem,self.events.append)
        with self.assertRaises(RuntimeError): r.step()
    def test_failed_execution_pending(self):
        class Broken(Simulator):
            def execute(self,*args): raise OSError('uncertain outcome')
        self.runtime.bridge=Broken()
        with self.assertRaises(OSError): self.runtime.step()
        self.assertTrue(self.mem.pending())
    def test_readback_mismatch(self):
        class Broken(Simulator):
            def execute(self,*args): return replace(self.state,revision=1)
        self.runtime.bridge=Broken()
        with self.assertRaises(RuntimeError): self.runtime.step()
        self.assertTrue(self.mem.pending())
    def test_external_change_stops(self):
        self.runtime.step()
        self.sim.execute('attack',1)
        with self.assertRaises(RuntimeError): self.runtime.step()
    def test_retreat(self):
        self.sim.state=replace(self.sim.state,phase='combat',hp=3,enemy_hp=12,legal=('attack','retreat'))
        self.assertEqual(self.runtime.step().phase,'hamlet')
