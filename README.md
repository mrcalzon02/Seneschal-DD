# Seneschal
Autonomous Estate & Expedition Intelligence for Darkest Dungeon I.

**Checkpoint 0.1.0 — simulation only.** No game DLL, game input, neural model or LCI connection is included. The deterministic reference policy is a test double, not an LLM. Python 3.11+; standard library only for this development simulator. This is not the player installation path.

```sh
python -m unittest discover -s tests -v
python -m seneschal --db demo.sqlite3 --steps 12
```
Use a new database for a fresh demo. Reopening a database resumes its simulated campaign from the last committed observation; a pending action blocks automatic continuation until reconciled. JSON lines are emitted to stdout as a live operational journal. No network or game installation is needed. The simulator does not reproduce Darkest Dungeon's real mechanics.

See [master plan](docs/MASTER_PLAN.md), [integration notes](docs/BRIDGE.md), [ledger](docs/LEDGER.md), and [stage manifest](docs/stages.json). The runtime's two-decision context is separate from durable SQLite memory. No third-party source is bundled. Actual game integration must preserve upstream licensing and accessibility behavior.

## Mandatory player installation
One self-contained ZIP, one folder in `DarkestDungeon/mods/`, enable in the ordinary game mod menu, load campaign and Play. All native inference code, neural weights (<1 GB), tokenizer, accessibility bridge, memory, skills and narration ship together. No extra installer, runtime, model download, launcher, server or LCI dependency. Native loading from the stock mod folder is a P0 unverified feasibility gate (SEN-02A); no distributable mod yet. See the master plan.

## Development-only operator control
Run `python -m seneschal --interactive --db control-demo.sqlite3` to exercise Play/Pause, manual takeover, human actions, explicit handback and steering in the simulator. Type `status` for state. The reference policy cannot interpret free-text objectives; it holds rather than pretending to follow them. See [SEN-12A](docs/SEN-12-operator-control.md). No additional player installation is introduced.

Development simulator also supports `advise`, `pending` and `reconcile ID NOTE` while interacting manually; recovery retains uncertain outcomes as unknown. See SEN-12A for details. No live game mod yet.

Native C++17 development foundation: see [native control specification](docs/SEN-12-native-control.md). Build/test with CMake and CTest as described there. This is a portable control-state component, not an installable DLL or game mod.

The [typed native bridge](docs/SEN-02-native-bridge.md) validates session-bound capabilities and receipts against synthetic combat, navigation and loot fixtures. No live game adapter yet.

The [native decision boundary](docs/SEN-03-decision-boundary.md) accepts bounded capability selections and short summaries. It is not an inference implementation. Stock mod-folder native activation remains blocked pending proof.

[Native rolling context](docs/SEN-04-native-context.md) builds bounded decision requests and tracks verified experience separately from manual and uncertain outcomes. Session-local prototype only.

[Native episode archive](docs/SEN-04-native-archive.md) adds normal-restart persistence and bounded scene recall to the cognitive fixture. Not a live-game or crash-safe save implementation.

[Native intent journal](docs/SEN-04-native-journal.md) adds pre-dispatch persistence and explicit recovery after interrupted sessions; rotation and OS-level durable sync remain outstanding.

[Bounded policy](docs/SEN-03-bounded-policy.md) adds a native branch selector and direct action-score selection. Structured state encoding, trained inference and measured model latency remain outstanding.

[Structured combat features](docs/SEN-03-combat-features.md) add a native numerical encoder and untrained linear scoring probe. Synthetic fixture only, no model or live game integration.

[Dynamic content catalogue](docs/SEN-05-content-catalog.md): native hero-skill file reader and effective localization callback prototype. Active mod discovery and live localization remain unimplemented.

[Effect catalogue and dependency links](docs/SEN-05-effect-links.md) read supplied effect definitions and resolve skill references, retaining explicit numeric units. Full mechanic interpretation and live mod discovery are outstanding.

[Single-package preflight](docs/SEN-12-single-package.md) checks candidate ZIP structure and declared payload integrity. Developer-only tooling; no deployable package or native activation proof yet.

[Locked candidate assembly](docs/SEN-12-candidate-assembly.md) builds a structurally validated single-folder candidate from explicitly locked components. Developer-only, not deployment or release authorization.
