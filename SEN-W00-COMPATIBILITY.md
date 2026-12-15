# SEN-W00 compatibility determination — W-0.2

Builder SEN-B01. Reconciled 6731bfb07041bc1ae4d636465412d8c63cb12b6a. Target retail Steam build 27064903 (December 1, 2026). December 15, 2026 audit. No changes to game installation, no runner dispatch, no new runtime or executable.

## Sources inspected

1. Red Hook official modding guide, https://steamcommunity.com/sharedfiles/filedetails/?id=819597757 , originally December 21, 2016. Its capability summary restricts AI changes to existing mechanics; its monster brain section documents predefined skill and target selection desires. Existing affliction act-outs are not general player automation.
2. Red Hook November 4, 2026 Ode to Mods announcement, https://www.darkestdungeon.com/news/darkest-dungeon-ode-to-mods-update/ .
3. Linked primary feature list, https://docs.google.com/document/d/1zkAFFAiRS-q11wW06DiSHo5QSGyzACnXgr8CAxW1dfY/edit?tab=t.x0y9ern28ubv , titled Darkest Dungeon Modding Update | Feature List. Retrieved through Google Docs: one returned tab named Main Doc, 10,614 characters of text; also retrieved 175 paragraphs through the text endpoint. This resolves the previous inaccessible source. The document covers effects, buffs, dungeon/Hamlet additions, hero skills, trinkets and quirks. It adds declarative combat and quest event effects, conditional buff triggers and predefined mechanics. No general Lua, native module, arbitrary computation, player-command API or new custom UI callback interface documented. It contains examples of AI skill eligibility during act-outs/charm, not an autonomous player lifecycle.
4. December 1 retail mod manager release, https://steamdb.info/patchnotes/27064903 . Mod selection and launch management are not an executable mod API.
5. DD Mod Loader Workshop description, https://steamcommunity.com/sharedfiles/filedetails/?id=3837597206 . Requires manually installing a separate program even though distributed through Workshop. Lua described as future support in the description. Incompatible with product contract; do not install.
6. Black Reliquary public development logs, https://steamcommunity.com/app/2119270/announcements/ . Team describes its extended scripting tools as unofficial, patched into its own game, with base DD players likely needing a patch. Not evidence of stock DD scripting. Incompatible with current product contract.

## Capability findings

| Requirement | Documented native capability | Assessment |
| --- | --- | --- |
| Game event hooks | Predefined effect IDs at combat/quest/turn/round boundaries | Partial, declarative; not programmable callbacks |
| Conditional tactical behavior | Buff rules, existing AI desires, skill restrictions | Partial; no verified programmable player controller |
| Narrator text | Existing bark effect and localization | Partial; not an independently managed dialogue UI |
| Custom operator chat, focus, manual takeover | Not documented | Unverified |
| Full player action dispatch, exploration, Hamlet | Existing game mechanics and data modification only | No supported controller found |
| General model computation and memory | Not documented | No supported execution/persistence API found |
| Workshop-only autonomous runtime | No supported code loader identified | Blocked |

## Decision

The documented stock interfaces are insufficient for the full Seneschal requirements. No supported general execution entry point has been found. This is a documented capability gap, not a mathematical proof that no undocumented supported API exists. Do not claim that existing barks or combat triggers meet W00. Do not force act-outs/charm, alter saves, stage dummy DLLs, inject code, exploit asset parsing, or create an external controller as a workaround. A data-only rule-based combat prototype would be a different, reduced product and requires explicit approval. No W01-W12 work is authorized before the gate passes.

The only remaining compatible route is a supported stock interface confirmed by Red Hook or its official SDK/documentation. Request precise clarification about mod-owned callbacks, player action selection and dispatch across combat/exploration/Hamlet, custom UI and text input, bounded local computation, campaign persistence, and permitted Workshop packaging. Do not send external messages without approval. If Red Hook confirms no such interface, close W00 as infeasible under current constraints; do not repeatedly dispatch identical tests. If an interface is documented, implement the smallest in-game enabled/disabled proof against that interface. Previous build and discovery evidence does not qualify.

No new implementation or live verification occurred in this checkpoint. Release remains prohibited.

## W-0.3 — Additional native extension route excluded

Reviewed DDX (Darkest Dungeon Extender), source README at https://github.com/coderdifference/ddx/blob/6417ea9c36d8e48ebe0a70b3e42236aa656d81a3/README.md. It exposes native callbacks, saved data, combat services and custom UI, but its documented Windows entry path requires ddxlaunch.exe beside ddx.dll rather than ordinary stock game activation. Windows client discovery also does not currently filter by campaign. Workshop distribution does not eliminate the launcher requirement. No integration, installation or code from DDX is authorized under the current contract. This is a meaningful additional exclusion, not proof of impossibility across all unknown interfaces.

Official support route confirmed at https://www.darkestdungeon.com/contact/. Prepared SEN-W00-DEVELOPER-INQUIRY.md; not sent. No harmless declarative bark probe could prove the missing general-purpose execution capability, so none was dispatched. W00 remains blocked pending supported API confirmation. Do not repeat the same searches or staging tests absent new evidence. No source code, binary, game state or live runner changed.

## W-0.4 — User-directed investigation
No developer contact is authorized or desired; no message was sent. The unsent inquiry is retired. Inspect the native installed game and its shipped tools, schemas, metadata, examples and supported interfaces on Core30. Read-only inventory; no game modification, process injection, memory writes, launcher changes, save access or external dependency. Evidence from native resources supersedes speculation. If this reveals a supported execution mechanism, pursue its minimal stock activation proof.
