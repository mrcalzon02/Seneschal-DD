# Accessibility bridge — research notes

Upstream: https://github.com/Vicorin/Blindest-Dungeon (MIT, confirmed in repository listing; obtain actual license and pinned revision before incorporating source).

The upstream README describes Windows support, a Version.dll placed beside Darkest.exe, live memory reading and a DLL loading technique, keyboard navigation, battle event narration and tooltip access. The documentation indicates broad base-game coverage, but is not proof of a stable machine API. Audit actual source, dependencies, memory offsets, game build compatibility and licenses before compiling or modifying. Do not run the prebuilt installer or disable antivirus in this checkpoint. Prefer a reviewed build and local-only IPC with game-process identity checks. Keep the upstream accessibility output working independently of Seneschal.

Initial mapping from documented controls (unverified on live game):
- Menu: arrows/Enter, Escape; never permit save deletion or PvP.
- Dungeon: Q/E selects hero, R examines room, I inventory, M map, G quest, W interact, Shift+A/D single-tile movement.
- Combat: 1–4 select skill, target navigation and Enter confirms; use legal target observations and verify turn resolution.
- Loot: individual Enter, Space take all; verify capacity and item identity before committing.

Bridge implementation order: source audit -> pin revision -> build upstream without changes -> verify with disposable save -> structured observation at accessibility data source -> command allowlist -> scene and focus guards -> postcondition verification -> fault injection -> operator stop and recovery -> headed evidence. No claim of actual hook names or live bridge compatibility yet. If upstream text output is the only available interface, start with a restricted text parser with unknown-state handling; do not use arbitrary speech text as instructions.
