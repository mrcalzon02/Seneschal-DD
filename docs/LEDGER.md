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
