# Native installation evidence — W-0.5

Physical runner OLD-CORE30-homebrew; stock Steam game executable hash verified before scan. Run [49606017110](https://github.com/mrcalzon02/Dens-Mortis/actions/runs/49606017110), job 152762038706, completed successfully; artifact 16910438307 downloaded and inspected. JSON SHA256 0080c197e8103bc7bdb1e395260c0629c613346ec2472687826351b6787027c8. Scan started 17:44:08 UTC, ended 17:44:19 UTC. No game restart, writes, saves, installed user mods or credentials inspected.

10,950 ordinary files, 138 candidate paths, 12 keyword-hit text files. 984 .darkest, 259 .json, 24 .xml, 30 .fnt, 29 .dll, 13 .exe, 6 .js, 6 .vbs, no .lua/.luac/.wasm. The six .js paths are named Darkest_1600x900.js, Darkest_1920x1080.js and Darkest_nomusic.js in win32 Steam and non-Steam directories; they require content inspection to classify. Native mod manager has Godot extensions in its tool directories; their presence does not establish a game runtime extension API.

Targeted native leads:
- scripts/ contains 52 files, not inventoried individually by the initial output. Inspect filenames, text schemas and event/action vocabulary.
- dlc/1117860_arena_mp/raid/bots/arena.tutorial_bots.json, 1792 bytes: investigate built-in bot definitions without touching multiplayer or automating it.
- shared/compromised.json: 80 matches for scripts; examine whether they refer to predefined act-out scripts.
- fonts/fonts.darkest and 30 .fnt resources: inspect supported bitmap font formats and bark font mapping.
- _windows/sample_project.xml and _windows/win32/sample_project.xml: stock mod metadata examples.
- effects/base.effects.darkest and raid_results/raid_results.anim.darkest: targeted event/text definitions.
- Read PE import library metadata only from verified Steam x64 binary, not memory or executable patching. No inference from names alone.

The broad scan does not prove absence of a supported runtime, and the keyword set misses declarative identifiers containing underscores or paths outside selected extensions. Next perform a single targeted read-only pass with structured samples and exact provenance. No external contact. No runtime, gameplay, mod activation or release verified.
