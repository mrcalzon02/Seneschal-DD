# SEN-03 — Native model decision boundary (0.1.6)

Builder SEN-B01. Added C++17 bounded output parser and game-thread acceptance interface. Model output consists of a decimal capability ID followed by LF and a single printable ASCII summary of up to 400 bytes. No unrestricted commands; reject overflow, malformed output, unknown/duplicate capabilities, stale ownership/guidance revisions and foreign snapshots. The game adapter must create immutable trusted request snapshots; this parser does not authenticate game data or validate truth of narration. All dispatch remains through BridgeGate. No actual model inference or concurrency implementation yet.

Candidate baseline for benchmarking (not selected for release): Qwen3-0.6B, Apache-2.0, https://huggingface.co/Qwen/Qwen3-0.6B. A third-party Q4_K_M conversion is listed as approximately 484 MB at https://huggingface.co/tensorblock/Qwen_Qwen3-0.6B-GGUF. That is a published file size, not a measured local result. Pin exact revision and digest, verify redistribution notices and quantization provenance, evaluate latency, peak RAM and legal choices before promotion. No weights downloaded or bundled. No external llama/Ollama process or installation authorized; any inference implementation must be embedded and distributed in the mod.

## Upstream source audit extension
Pinned Blindest Dungeon revision 85ed4563a1c6bb47414db63125a9b4d28dcd3bd5. Inspected the source files below, with first-pass function inventory:
- Source/Mod/src/raid/actionbar.cpp: abBuildBar, abSelectedHero, abSkillList, skillUnavailable, abSkillName and abBuildSkillLines. These are candidate sources for visible skill state and availability; target legality and dispatch still require detailed audit.
- Source/Mod/src/raid/loot.cpp: lootLiveItems, lootSlotText, lootTakeItem, checkLootOverlay and routeLootKey. Item index is not a stable transaction ID; capture identity and actual inventory transfer before crediting collection.
- Source/Mod/src/raid/raidmap.cpp: mapRoot, mapAreaById, tileContentsVisible, roomExits, mapTravelAvailable, attemptRoomMove and serviceMapMove. Use visible/reachable state only, never hidden tile content; actual traversal and arrival remain to be verified.
- Source/Mod/build.ps1: MSVC x64 C++17 native DLL build with static CRT and Prism. Case-sensitive SOURCE/Source checkout issue remains unresolved. This builds version.dll, not an ordinary game-activated data mod.

Activation evidence: official data mod guide https://steamcommunity.com/sharedfiles/filedetails/?id=819597757 and upstream README https://github.com/Vicorin/Blindest-Dungeon describe different installation models. Upstream requires DLL beside game executable and explicitly notes lack of official script modding support. No documented supported native entry point in the ordinary mods folder was found. SEN-02A remains blocked pending clean-game proof; no hidden bootstrap, executable modification, exploit, external loader or fallback installer introduced. Do not conflate an installable archive with successful activation.

## Verification
Local Linux CMake build and CTest 3/3 passed; Python regression 28/28 passed. Tests use synthetic snapshots and model-output strings, not an actual neural model or game. Windows compilation, native live adapter, real inference and mod activation remain unverified.
