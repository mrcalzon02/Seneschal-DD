# Seneschal — Darkest Dungeon I

**0.1.32: stock data-only preview.** The player package is a normal mod folder, not an application or runtime. Build in a developer checkout with `python -m tools.build_stock_mod Seneschal.stock-preview.zip`. The archive contains project metadata, preview icon, mod file listing and original English tactical localization source. The strings are not compiled or bound to game events. This is not an autonomous gameplay release.

No DLL, EXE, model binary, custom script, installer, external process, screenshot loop, memory scanner or separate dependency is allowed in the player package. Automatic installation has been retired. Core30 must not receive builds or game launches from this change. Historical C++ and Python decision fixtures are developer-only; C++ linkage is static and CI uploads only receipts and the data-only preview. Previous runtime packaging directions are superseded.

The stock game's player-control and model-execution interfaces are not established. Do not invent an executable workaround or claim autoplay, live narration or thermal qualification.

See [stage manifest](docs/stages.json) and [ledger](docs/LEDGER.md).
