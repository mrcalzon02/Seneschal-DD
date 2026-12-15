# SEN-02 — First upstream source audit

Status: partial source inspection; no native build or live game test.

## Baseline reconciliation
- GitHub baseline: 551e5e2e0ae0faf2b482470da3e6e25bfe2deaf4 on main; existing test commit preserved.
- All 13 imported Git blobs matched local checkpoint 4f0271b5fc6d043306af168bb686b5ce2b08e6f4.
- Nine local Python tests rerun successfully. Archived journal and test report included; hosted CI not run.

## Pinned upstream
Repository: https://github.com/Vicorin/Blindest-Dungeon
Revision: 85ed4563a1c6bb47414db63125a9b4d28dcd3bd5
License: MIT, copyright 2026 Vicorin, read from LICENSE at this revision. Preserve full notice when incorporating code; separately review bundled third-party notices, including Prism and its dependencies. No upstream source or binary is incorporated in this checkpoint.

## Confirmed first-pass integration surfaces
- [core/gameread.cpp](https://github.com/Vicorin/Blindest-Dungeon/blob/85ed4563a1c6bb47414db63125a9b4d28dcd3bd5/Source/Mod/src/core/gameread.cpp): guarded reads, widget text extraction and focus lookup. Prefer typed player-visible observations from existing scene modules rather than arbitrary memory access.
- [input/synth.cpp](https://github.com/Vicorin/Blindest-Dungeon/blob/85ed4563a1c6bb47414db63125a9b4d28dcd3bd5/Source/Mod/src/input/synth.cpp): bounded 16-event synthesized input queue, enqueue and emit functions. Queue overflow currently logs and drops events; adapter must detect refusal or uncertain completion, not silently retry.
- [core/hooks.cpp](https://github.com/Vicorin/Blindest-Dungeon/blob/85ed4563a1c6bb47414db63125a9b4d28dcd3bd5/Source/Mod/src/core/hooks.cpp): SDL event polling hook and verified vtable patch checks. Candidate game-thread command-dispatch boundary; thread ownership still needs audit.
- [core/speech.cpp](https://github.com/Vicorin/Blindest-Dungeon/blob/85ed4563a1c6bb47414db63125a9b4d28dcd3bd5/Source/Mod/src/core/speech.cpp): debug log off by default, 64 MiB cap and settings including update checks. Text log is diagnostic, not an authoritative complete state snapshot.
- Tree contains raid/actionbar, inventory, dungeonview, quest, loot, camp and town/estate, party, provision, buildings and trinkets source modules. Their contents have not yet been audited.

## Integration decisions and risks
1. Start with a read-only snapshot adapter, then typed allowlisted commands dispatched on the appropriate game thread. Never expose arbitrary memory addresses, writes or unrestricted key injection to the model.
2. Keep human accessibility independent and preserve manual control; game build mismatch, unknown scene, disconnect or uncertain action result must stop automation.
3. Prefer local named-pipe IPC with current-user access control, bounded messages, session and revision checks; this is a proposal, not an existing upstream interface.
4. Upstream tree contains both SOURCE and Source spellings; check case-insensitive Windows checkout and build layout before importing. Review build.ps1, gamebuild and resolver sources next. Do not run upstream installer or prebuilt DLL as part of this audit.
5. Offline Seneschal mode must not require the upstream update checker or network. Review settings and update code before integration.

## Next acceptance checkpoint
Pin reviewed source and dependency notices, establish clean Windows build, capture read-only snapshots in a disposable single-player save, then prove one verified action with manual pause and headed evidence. No change to SEN-02 acceptance gate. No claims of live compatibility, neural inference, CI or deployable mod.
