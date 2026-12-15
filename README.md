# Seneschal
Autonomous Estate & Expedition Intelligence for Darkest Dungeon I.

**Checkpoint 0.1.0 — simulation only.** No game DLL, game input, neural model or LCI connection is included. The deterministic reference policy is a test double, not an LLM. Python 3.11+; standard library only.

```sh
python -m unittest discover -s tests -v
python -m seneschal --db demo.sqlite3 --steps 12
```
Use a new database for a fresh demo. Reopening a database resumes its simulated campaign from the last committed observation; a pending action blocks automatic continuation until reconciled. JSON lines are emitted to stdout as a live operational journal. No network or game installation is needed. The simulator does not reproduce Darkest Dungeon's real mechanics.

See [master plan](docs/MASTER_PLAN.md), [integration notes](docs/BRIDGE.md), [ledger](docs/LEDGER.md), and [stage manifest](docs/stages.json). The runtime's two-decision context is separate from durable SQLite memory. No third-party source is bundled. Actual game integration must preserve upstream licensing and accessibility behavior.
