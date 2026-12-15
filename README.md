# Seneschal — Workshop-native restart

Status: **blocked on a supported in-game execution entry point. No playable release.**

Seneschal is a Darkest Dungeon I Steam Workshop mod, not a companion application. The only player workflow is subscribe, enable, play. Everything executes within the game, with no third-party loader, separate executable, installer, external service, additional runtime installation, game-root DLL copy, or dependent library installation. Do not use a vulnerability or security bypass to obtain execution.

Required experience: autonomous campaign play, continuously updated decisions and observations, separate operator chat and manual takeover, narrator speech bubble in Blackcraft with fade in/out, operator text in system font. Text only; TTS deferred. Offline, combined neural weights below 1,000,000,000 bytes. Physical Core30 gameplay proof.

The preceding work is preserved at 415ef40e76d68535118dac6dad4d08c3701181f7 on main; its binaries and test harnesses are not part of this restart's deliverable. Do not distribute or deploy them as a playable mod.

## First gate — stock activation

Identify a documented supported code or script entry point on retail Steam build 27064903. Demonstrate one harmless visible message produced by the mod's own running logic in a disposable campaign, without any extra installation or process. Show enabled/disabled control results and verify the package is the only added content. Then implement observation, legal action dispatch, manual takeover, UI, and embedded policy, in that order. Until this passes, stop further standalone runtime or model development.

The official guide describes data overrides, not general code execution. The December 1 2026 Mod Manager documentation describes mod management, not a native scripting API. The November 4 update links a detailed feature list; its body could not be read in this session. Existing community native mods require separate installation and are not compliant. No supported runtime entry point has been verified; absence of documentation alone is not proof that no such entry point exists.

Sources:
- https://steamcommunity.com/sharedfiles/filedetails/?id=819597757
- https://steamcommunity.com/sharedfiles/filedetails/?id=3823164126
- https://www.darkestdungeon.com/news/darkest-dungeon-ode-to-mods-update/
- https://github.com/Vicorin/Blindest-Dungeon
- https://github.com/InuiDame/Darkest-Dungeon-DLL-Mod-Loader

No release, deployment, or execution is claimed by this restart.

## Active development plan

[Workshop-native master plan](DEVELOPMENT_PLAN.md) and [machine-readable acceptance gates](acceptance.json) supersede the previous runtime-first roadmap. Only SEN-W00 is active until supported stock execution is verified.
