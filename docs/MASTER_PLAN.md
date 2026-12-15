# SEN-DEV master plan — 0.1.1

## Mission and scope
Seneschal is a local autonomous Darkest Dungeon I specialist. The human launches the game, chooses an authorized campaign, presses Play, and watches or intervenes. Preserve gameplay rules; do not edit saves to win, access PvP, or automate unrelated applications. All neural weights combined must be strictly below 1,000,000,000 bytes for the baseline configuration; report peak RAM, KV cache, latency and disk separately. The sub-1 GB target is not yet proven. Windows x64 first, base game English first; DLC and localization follow verified coverage. Offline operation is mandatory; LCI is not a player dependency.

## Mandatory distribution contract
One release ZIP containing one complete Seneschal folder. On a clean supported Darkest Dungeon I installation, the user extracts the folder into mods/, enables it in the game's ordinary mod selection, loads a campaign and presses Play in the integrated interface. No separate installer, loader, launcher, manual root-folder DLL placement, external inference server, Ollama, llama.cpp installation, Python, API key, model download, network access or LCI dependency. Bundle licensed neural weights, tokenizer, native inference implementation, bridge, memory, skills, UI, and required dependencies. Development-only tooling may remain separate but must not be required by players. Any native inference library used internally must ship in the archive and be invoked directly, without a separate service or user configuration. No silent installation, exploitation of game vulnerabilities, security bypass or modification outside the mod folder to achieve this goal.

SEN-02A is a P0 release-blocking feasibility gate: demonstrate supported native code initialization from the ordinary enabled mod folder on a clean Windows installation, and non-execution when disabled. Research official mod hooks and supported game build changes first. Existing Blindest Dungeon requires Version.dll beside Darkest.exe; community DLL loaders require a separate mechanism. Neither is proof of the required loading path. If the stock game cannot support the requested activation, mark the gate blocked and report the limitation; do not substitute a separate loader or installer without explicit user approval. Continue independent simulation/model/memory development while blocked.

SEN-03 must embed inference in the native runtime (no external process/service dependency), bundle all model assets, and measure total weights strictly below 1,000,000,000 bytes. The ZIP size and peak RAM are separately measured. SEN-12 must verify the complete ZIP on a clean offline Windows game installation, including ordinary activation, integrated controls and narration, restart and removal, no separately installed runtime, and no hidden network calls. All of these are release blockers. No production artifact may be advertised as ready until these gates pass.

## Adjustable stage manifest
Stages are stable identifiers, not a fixed schedule. `stages.json` records dependencies, status and acceptance. A stage can be partial, verified in simulation, verified live, or blocked. Split work into smaller issues without renumbering stages. A change to a gate or dependency requires a ledger entry with rationale, affected tests, and rollback plan. Re-run affected regression tests after changes. Main is the integration branch; major experiments use isolated branches. Use one builder identity and task lease per workstream, reconcile remote changes before publishing, verify commit readback and artifacts. Do not retag releases or claim deployment without evidence.

| Stage | Work and integration surface | Gate |
|---|---|---|
| SEN-01 | Runtime contracts, reproducible tests, simulation, journal, config, CI | Offline smoke test and invalid-command/restart tests pass |
| SEN-02 | Prove ordinary mod-folder native activation (SEN-02A); audit and pin Blindest Dungeon; bridge and game guards | SEN-02A passes; disposable campaign verifies real action and accessibility |
| SEN-03 | Embedded native inference, bundled weights/tokenizer, constrained output, budgets and fallback | Offline embedded model measured <1 GB; benchmark legal decisions and latency |
| SEN-04 | Two completed decisions active, STM episode summaries, LTM facts and lessons with provenance; bounded recall and consolidation | Restart and recall test; delayed consequence and false-memory regression |
| SEN-05 | Versioned skills: typed args, prerequisites, side effects, action checks, verification and composition | A validated composite skill succeeds; invalid and stale preconditions halt |
| SEN-06 | Combat actor/target/skill, turn order, ranks, effects, risk and retreat | Tutorial and controlled encounters; survival/legality recorded; no blind retries |
| SEN-07 | Navigation, room/map state, curios, traps, torch/food, camping, quest end | Autonomous real expedition completes or retreats appropriately; returns to Hamlet |
| SEN-08 | Inventory, supplies, loot, trinkets, heirlooms and economics | Multiple expeditions preserve provisioning and obey resource constraints |
| SEN-09 | Roster, stress, quirks, diseases, upgrades, recruitment, party selection | Prepares and launches a second mission with no intervention |
| SEN-10 | Campaign goals, week progression, regions, bosses, roster sustainability | Multi-week run with checkpoints; ultimately complete base campaign at selected difficulty |
| SEN-11 | Replay corpus, controlled evolutionary experiments, offline training and promotion gates | Repeatable comparison against frozen baseline on held-out scenarios; no regressions beyond agreed limits |
| SEN-12 | Integrated observer controls, single mod ZIP, crash recovery and offline activation | Clean stock Windows game, ordinary mod activation, no external dependencies, headed autonomous session and recovery |

Narration, tests, state validation and operator control are cross-cutting from SEN-01; SEN-12 finishes UX, not the first appearance of narration. Do not enable unattended live operation until manual pause, focus and save-slot safeguards are verified.

## Cognitive loop
1. Observe an authoritative, versioned game-state snapshot with capability list.
2. Recall up to two most recent verified decisions, relevant episode summary and provenance-bearing long-term memories. Keep raw history out of the prompt.
3. Propose one typed skill/action, concise decision summary, and next intention. Reject invalid schema or unsupported actions; don't issue arbitrary shell/keyboard commands from model text.
4. Validate legality, campaign authorization, game build, current scene/focus, state revision and action ID.
5. Persist pending intent before dispatch. Execute one bounded action. Observe again; verify action-specific postconditions, not just a revision increment. Halt on unknown outcome and require reconciliation rather than replaying blindly.
6. Commit observation, decision and outcome atomically; update memory. Emit live journal. Keep immediate decision summaries truthful and distinct from confirmed events.

STM: current expedition, roster state, in-progress objectives, recent outcomes; archive older context continuously. LTM: stable game knowledge, hero histories, learned tactics, failures; each memory has provenance, scope, confidence and retention rules. Keep game facts distinct from hypotheses. Consolidate during safe idle windows; no prompt-state changes mid-action. Durable memory writes need not wait for a model training run. Initial SQLite retention is deliberately simple; episode summaries, semantic retrieval and consolidation remain to implement.

## Skill and model contracts
Bridge observation fields will expand to scene, actor/target IDs, legal commands, roster, effects, supplies, quest and map data with known/unknown markers. Actions carry typed args, expected revision and transaction ID. Bridge publishes only player-visible information; do not exploit hidden game state. Model output is a structured decision with a skill ID, bounded parameters, rationale summary and next objective. Reasoning model is replaceable; deterministic helpers handle parsing, arithmetic, legality, and execution. A skill never silently assumes success. MSDB export/import and LCI interoperability are optional future adapters.

## Benchmark and evolutionary governance
Freeze test fixtures and seeds where controllable. Track campaign and mission completion, hero deaths, gold and resources, stress, avoidable retreats, repeated errors, legality, intervention frequency, response latency, neural size, RAM, and recovery failures. Compare policies against a baseline at identical scenario settings; document uncontrolled randomness and report uncertainty. Separate training, validation and held-out evaluation. Candidates run in isolated saves or simulators; no unreviewed live weight mutation. Promote only with documented evidence, rollback and retained previous model. No target performance threshold beyond size is claimed until baseline data exists.

## Release readiness
Blocking failures: build/launch/runtime failure, broken core supported game integration, corrupting or uncontrolled input, installer/updater failure when included, and failed campaign safety gates. Other defects are tracked with severity and explicitly disclosed. No claim of full gameplay until end-to-end proof. Use headed screenshots/video for live UI and integration; publish test commands, hashes and reproducible artifacts. No game binaries or proprietary game assets in repo.

## SEN-12A — Cross-cutting operator guidance and manual ownership
Add an integrated operator control panel and narration from the foundation onward. Guidance includes persistent strategic objectives and constraints, one-shot legal action steering, and visible rejection of conflicting or unsupported instructions. Automation is optional; human takeover suspends automated input at a safe boundary, and handback requires a fresh reconciled state plus explicit Play. Maintain separate provenance for human interventions. Native implementation must guarantee exclusive input ownership, cancellation of stale queued actions, focus/scene guards and manual recovery. No external UI or player dependency. See SEN-12-operator-control.md for staged acceptance and simulator limits. Treat live manual ownership and safe handback as release blockers under SEN-12.

## SEN-03B/05A — Structured state and bounded policy
Prefer typed scene-relevant features, explicit unknowns and legal action masks rather than serialized prose as the model's primary input. Use verified deterministic skills for routine operations; favor a single forward action-ranking policy with HOLD for tactical decisions and a bounded branch selector as compatibility fallback. Narration must not delay execution. Preserve the embedded sub-1 GB budget and all player control guarantees. Provisional performance targets and evidence requirements are specified in SEN-03-bounded-policy.md. No real latency claimed until measured on reference hardware.

## SEN-05B — Dynamic mod content and effective localization
Build a read-only campaign-specific catalogue from the active base/DLC/mod providers and their effective precedence. Use stable definition IDs, mechanics from files and actual live values, and names/descriptions resolved in the active game language. Refresh on content or language changes; cache by provenance. Never require per-mod retraining for supported mechanics, but hold on unsupported essential effects rather than guess. Test vanilla plus modded campaigns and conflicting overrides before advertising compatibility. See SEN-05-content-catalog.md. No external player setup.

## Baseline narration clarification (0.1.24)
Use integrated visible text narration, with adjustable nonblocking action preview pacing and physically headed interface proof on OLD-CORE30-homebrew. TTS is deferred; neither an audio engine nor audio-completion barrier is a baseline release dependency. Do not add a separate player installation. Preserve manual takeover and fresh-state revalidation.
