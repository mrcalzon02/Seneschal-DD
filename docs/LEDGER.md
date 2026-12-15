# Development ledger

## Checkpoint 0.1.0 — local foundation
- SEN-01: implemented Python standard-library simulation, decision/bridge contracts, SQLite pending/verified journal, bounded CLI, unit tests. Config/CI and real integration remain incomplete.
- SEN-02: upstream documentation reviewed, source audit and compilation pending.
- SEN-03: policy interface only; reference policy is deterministic, no neural inference.
- SEN-04: recent two verified decisions and phase-indexed durable lessons; restart tests passed. No semantic retrieval, learned consolidation or episode summarization. Reference policy receives recall but does not consume it.
- SEN-12: JSONL operational narration prototype; no GUI or installer.
- Other stages: planned, not implemented. Simulator deliberately does not reproduce real game mechanics.
- Tests: 9/9 passed locally; 12-step simulation recorded in demo-journal.jsonl. Real game, model size and latency untested. Pending transactions stop on ambiguous execution; operator reconciliation interface not yet built. Current postcondition check is only revision/readback equality; live integration requires action-specific verification.
- Next: pin and audit upstream source, inspect state/keyboard dispatch, implement simulator contract expansion and model adapter; then test real bridge in disposable Windows campaign. Decide model, target game build and supported DLC from measured baseline.
- Repository destination not confirmed; local-only checkpoint. No remote push or deployment.

## Plan revision 0.1.1 — distribution requirement
User requires one drag-and-drop mod archive, normal in-game activation and fully bundled native inference; no external runtime or setup. SEN-02A added as a P0 blocking feasibility gate; SEN-03 and SEN-12 acceptance strengthened. Existing Python simulator retained for development only. Existing upstream DLL placement is incompatible with requested UX; no verified native stock mod activation path yet. No fallback loader, installer or security bypass authorized. Independent model/memory work may proceed. Plan-only change; no runtime code changed and no new runtime tests claimed. Rollback by normal revert if user explicitly changes distribution requirements. Prior baseline publication and upstream audit verified in GitHub commits 551e5e2e0ae0faf2b482470da3e6e25bfe2deaf4 and b4193e86ecb5ac8faecbdd85a770a4b1590b530c; previous local-only note is historical.

## Checkpoint 0.1.2 — operator steering and manual diversion
Builder: SEN-B01 (single workstream; reconciled main at b094cbc253fd4ac50e2bb4ae4d06e63ffb515aca). Added Operator/OperatorMemory/Guidance, CLI integration, durable guidance and human-state handoff, twelve operator tests, SEN-12A gate. 21/21 local regression tests passed and interactive smoke completed a simulated expedition after manual intervention. No native bridge, LLM, or in-game UI verified; single-threaded boundary-only control, unresolved pending reconciliation and manual-mode exit limitations documented. Existing distribution requirement retained unchanged. Next: native game-thread ownership and activation feasibility, then model-driven objectives and integrated UI. Rollback via ordinary revert; additive database tables do not alter existing decisions.

## Checkpoint 0.1.3 — advisory and uncertain-action recovery
Builder SEN-B01 continued from main a8cfffc711df4875ff3183de3b036e608dc0478b. Added RecoveryOperator and RecoveryMemory, revision-bound non-dispatching advice and explicit manual recovery with an append-only resolution record. 28/28 local regression tests passed (7 new). Interactive smoke completed one simulated expedition, revision 4, 115 gold. No native or neural implementation verified. Existing mods-folder-only distribution gate unchanged. Recovery does not prove whether the original action succeeded; no AI credit is assigned. The original pending row is retained; older clients fail closed. Next: native activation feasibility, native input ownership and embedded model; automatic advisory refresh deferred until native integration. Rollback via ordinary revert; preserve databases before reverting, as old clients cannot interpret resolved pending rows.

## Checkpoint 0.1.4 — portable native ownership foundation
Builder SEN-B01 reconciled main at d26f6c690beda8b352decf5822f275240a4df02e. Added C++17 native control state machine, CMake build and native tests. Local Linux build and 1/1 CTest passed; 28/28 Python baseline tests passed. Adapter must serialize calls and enforce actual game input ownership; no live Windows/game test. No external player dependency introduced. Next: inspect upstream event-pump ownership and supported activation; native model adapter remains outstanding. Rollback by ordinary revert; no Python or database changes.

## Checkpoint 0.1.5 — typed native bridge contract
Builder SEN-B01 reconciled main at f7e76085cfcfe0303eeda290df129f3e2743e319. Added BridgeGate for session-bound typed capabilities, action receipts and fixture-specific postconditions; compiled on Linux, CTest 2/2 and Python 28/28 passed. No game hook, actual game-state verification or Windows build. SEN-02B tracks adapter contract and live verification separately; SEN-02A and embedded cognition remain blocking. Next: upstream scene adapters and native inference. Rollback via ordinary revert; no database changes.
