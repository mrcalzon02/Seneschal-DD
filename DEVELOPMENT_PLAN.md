# Seneschal Workshop-native development master plan
Revision W-0.1 | Builder SEN-B01 | Target retail Steam build 27064903

## Product contract
Subscribe through Steam Workshop, enable in the stock mod menu, load a campaign, press Play. Seneschal runs exclusively in the game process via supported mod functionality. One Workshop item; no extra executable, external service, installer, loader, third-party dependency, root DLL copy or game executable modification. No security bypass. Offline after subscription download. No TTS. All assets, model data if feasible, and required notices included in the mod. Aggregate neural weights strictly below 1,000,000,000 bytes. No public Workshop publication without explicit user approval.

## Architectural ordering
Proven stock mod lifecycle -> authentic observations -> legal action execution/receipts -> integrated UI -> embedded cognition -> memory and skills -> gameplay domains -> campaign/evolution -> Workshop qualification.
Do not build or test another independent decision engine before supported in-game execution. Earlier native binaries, Python simulator and discovery-only package are historical references, not shipping components. Reuse concepts or code only after the actual mod mechanism supports them and licenses are verified.

## W00 feasibility decision
Inspect the exact supported API of the current retail game and official mod documentation, including current update notes. A data override, visible static asset, game process, mod listed in menu or DLL sitting in a folder is not proof of execution. Prove mod-owned runtime behavior through ordinary enable/disable. If no supported mechanism is identified after bounded source and documentation audit, record exact evidence, distinguish unverified from demonstrably unsupported, and inspect the installed retail game and shipped modding tools; do not contact developers. Stop downstream implementation while blocked; do not silently redesign into a companion application, loader, injection or exploit. A data-only approximation is not equivalent to the requested product and requires explicit user agreement. No arbitrary deadline or promise of a working mod before feasibility is established.

## Implementation milestones
### SEN-W00 — Workshop execution compatibility

**Prerequisites:** None.

**Implementation:** Audit retail build 27064903 and official mod interfaces; identify supported runtime lifecycle or scripting API. Build smallest harmless Workshop-only execution probe using that API. No speculative native payload, exploit, root changes or loader.

**Exit evidence:** Enabled probe generates changing runtime text in game; disabled control does not; clean stock installation and only mod-folder additions verified; supported API documented.

**Current status:** blocked_unverified_supported_entrypoint.

### SEN-W01 — Integrated mod foundation

**Prerequisites:** SEN-W00.

**Implementation:** Build actual stock mod layout, project metadata, lifecycle, version checks, per-campaign initialization, paused startup, teardown and resource ownership. Keep all required assets in one Workshop item.

**Exit evidence:** Subscribe/enable/load/disable/reload works on retail build without other installations or processes. Unsupported build safely refuses automation.

**Current status:** not_started.

### SEN-W02 — Authentic game observation

**Prerequisites:** SEN-W01.

**Implementation:** Use supported game interface to read scene, active hero, visible opponents, HP/stress/status, positions, resources, menus and legal actions. Versioned snapshots, revision/turn and capability identity. No hidden-state advantage.

**Exit evidence:** Record live combat and town observations; compare to actual visible UI. Unknown or stale state holds. No mutation.

**Current status:** not_started.

### SEN-W03 — Verified gameplay execution

**Prerequisites:** SEN-W02.

**Implementation:** Bind legal capabilities to supported in-game actions. Exclusive ownership, pause, manual takeover, explicit handback, fresh-state revalidation, pending intent and verified receipts. Stop on uncertain action.

**Exit evidence:** One real legal action in disposable campaign, observed effect and receipt, no duplicate action; manual takeover prevents next automatic action.

**Current status:** not_started.

### SEN-W04 — Integrated narration and operator chat

**Prerequisites:** SEN-W03.

**Implementation:** Render narrator speech bubble with supplied Blackcraft font and OFL notice; operator chat in built-in system font. Observation/decision/next action/result, adjustable preview dwell, fade in/hold/fade out; persistent bounded chat, keyboard focus, send, play/pause/takeover/handback. Speech synthesis deferred.

**Exit evidence:** Actual game screenshots/video show fonts, separate channels, transitions, responsive render and input; operator guidance safely alters or holds next decision; no external window.

**Current status:** not_started.

### SEN-W05 — Embedded cognition

**Prerequisites:** SEN-W04.

**Implementation:** Only implement within proven supported game runtime. Small offline policy with legal action mask, HOLD and uncertainty, compact features, bounded inference; assess feasibility of embedded trainable neural model/tokenizer under runtime constraints. No third-party runtime dependency or model downloads.

**Exit evidence:** Real observed decisions produce legal verified actions; measured latency, RAM and aggregate neural weights strictly below 1e9 bytes. No fabricated trained model claim.

**Current status:** not_started.

### SEN-W06 — Memory and micro-skills

**Prerequisites:** SEN-W05.

**Implementation:** Two completed decision turns in active context, short/long-term consolidation, campaign-specific state, journal and recovery using supported mod persistence. Catalogue of verified micro-skills; compose macro-skills from legal actions; separate human vs model actions.

**Exit evidence:** Restart/rollover/recovery on actual test campaign; no uncertain action replay; reusable skill tested; unsupported instruction holds.

**Current status:** not_started.

### SEN-W07 — Combat intelligence

**Prerequisites:** SEN-W06.

**Implementation:** Use supported game definitions and actual legal targets; damage/heal/support, stress, affliction, statuses, positioning and risk; retreat and survival policy. Unknown mechanics remain unsupported.

**Exit evidence:** Several real encounters from start to verified outcome; legal-action, survival and performance metrics; uninterrupted pause/takeover proof.

**Current status:** not_started.

### SEN-W08 — Expedition intelligence

**Prerequisites:** SEN-W07.

**Implementation:** Room/corridor travel, exploration, quest goals, curios, supplies, torchlight, hunger, camp, inventory and loot; retreat thresholds. Observe actual state between every action.

**Exit evidence:** One complete live expedition including supply use, loot, quest resolution or justified retreat, with verified receipts.

**Current status:** not_started.

### SEN-W09 — Hamlet intelligence

**Prerequisites:** SEN-W08.

**Implementation:** Recruit, manage roster/stress/disease, treatment, trinkets, gold/heirlooms, upgrades, party formation, provisions and quest selection.

**Exit evidence:** Return from expedition and prepare next party and mission without human gameplay input; preserve budget and legal choices.

**Current status:** not_started.

### SEN-W10 — Campaign intelligence

**Prerequisites:** SEN-W09.

**Implementation:** Integrate Hamlet/expedition loop, estate objectives, progression, replacement roster, boss preparation, recovery from setbacks, long-horizon planning.

**Exit evidence:** Successive autonomous expeditions with return to Hamlet, restart continuity and eventual complete campaign validation.

**Current status:** not_started.

### SEN-W11 — Evolutionary improvement

**Prerequisites:** SEN-W10.

**Implementation:** Record evidence-backed outcome metrics; evaluate skill/policy changes on controlled scenarios and held-out cases. Promote only verified improvements, rollback failed changes; never edit live game or create external dependency.

**Exit evidence:** Reproducible improvement over frozen baseline, no legality/recovery regressions, promotion and rollback proven; training method must fit supported in-game execution constraints if performed in game.

**Current status:** not_started.

### SEN-W12 — Workshop qualification

**Prerequisites:** SEN-W11.

**Implementation:** Package exact assets and notices, validate no exe/installer/loader/extra dependency, clean subscription/enable/play, offline launch after download, safe disable/unsubscribe. Use disposable campaign and physical Core30 proof; no public upload without approval.

**Exit evidence:** Single Workshop item works on clean stock game; full acceptance and game-only evidence, no extra setup; package hash, build ID and tested revision recorded.

**Current status:** not_started.

## In-game interaction and pacing
Separate narrator bubble and persistent operator console. Narrator uses original Blackcraft font supplied by user, preserving copyright and SIL OFL 1.1 notice; privately load through supported mod resource interface without OS font install. Operator uses ordinary system font or game-supported equivalent if exact system font cannot be accessed (disclose limitation, obtain acceptance before substitution). Text only; do not add speech dependencies. Display observed state, concise decision rationale, planned action and verified result; distinguish planned from executed. Provisional fade-in 250 ms, fade-out 300 ms and adjustable read dwell 0-5 seconds; defaults are design choices pending physical UI testing. No render-thread blocking. Text must remain readable in history. Allow operator focus without forwarding typed input to gameplay; pause and manual takeover outrank automation. Unsupported free-text instruction must hold or request clarification, never be silently ignored.

## Testing architecture — eliminate screenshot-per-step orchestration
Core30 already has Steam and Darkest Dungeon installed; user completed first-time launcher selection. No repeated setup, no fresh installer, no on-runner recompilation merely to deploy known binaries, no resetting Steam or modifying unrelated tasks. Only deploy compliant mod assets after W00 mechanism exists. Use a single bounded, locally executed qualification sequence per milestone: verify exact game build and mod manifest; stage only approved files without overwriting unrelated mods; use existing game session when appropriate; select an explicitly disposable campaign; exercise all supported cases via the mod's own test mode or developer-only local test automation; record structured observation, intent, effect, ownership and timings; collect game-only screenshot/video at milestones and failure; report one consolidated artifact and outcome. Developer automation is not a player runtime and never ships. No arbitrary desktop clicks, credential changes, unrestricted remote command agent or unnecessary screenshots. A direct authorized local control interface may replace CI transport if available; do not assume one exists or provision a new service without approval. GitHub is source/build/artifact transport, not the game decision loop. Do not dispatch duplicate jobs, stop unrelated processes, or treat queued work as tested. Preserve user saves and running sessions; do not use a live campaign for destructive tests.

## Evidence and release controls
Track planned, implemented, built, installed, activated, live verified and blocked separately. A passing portable fixture or CI build is not game acceptance. For every milestone record builder, source commit, build ID, exact package hashes, actual test counts, runner identity/session, relevant receipts and limitations. Verify commit and artifact readback. Release blocking: build/launch/run failures, required integration and all explicit product constraints. No release until W00-W12 requirements are met. No public release merely because a ZIP validates. Keep old main untouched during restart and use non-force branch updates. Reconcile concurrent work and preserve previous history. No scheduled task disabled. Report blockers with evidence and a corrective direction, not endless duplicate jobs.

## Current starting position
W00 blocked, all downstream stages not started. Previous Windows DLL builds and discovery folder installation did not demonstrate a supported in-game runtime. The user resolved first-launch selection; do not revisit it. This plan establishes order and acceptance, not implementation progress or evidence of a new executable interface.
