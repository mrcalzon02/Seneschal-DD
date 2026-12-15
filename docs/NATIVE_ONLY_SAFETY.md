# Native-only safety boundary — SEN-B01 / 0.1.33

User-reported near-thermal-overload on Core30 stopped when Darkest Dungeon was closed. Exact cause and deployed binary remain unverified. Do not interpret previous hosted builds as live safety evidence.

## Non-negotiable player execution contract

- Normal Steam Workshop data resources and documented game-owned activation only. No custom DLL, injected hook, external launcher, custom executable, external inference, screenshot sampler, polling thread, timer, worker or frame callback.
- Base menu, disabled mod, loading, unknown state and campaign exit: zero Seneschal decision work, no sampling, no queued retries. Only stock metadata discovery/loading is permitted. A future verified native gameplay callback must be disabled by default and may act only on an enabled, active campaign.
- For any supported future native action: game-thread ownership, one decision per distinct actionable state, at most one in-flight command, no recursive dispatch or retry loop; unknown/failed/duplicate/stale observations stop. Leaving gameplay invalidates pending work; never replay across sessions. Require explicit native evidence before implementing a binding.
- No Core30 launch, installation, sampling or stress test until the existing installation is reconciled and separately authorized. Preserve incident evidence; do not delete unknown game files or disable shared accessibility components blindly. Hosted fixture tests only.
- Current stock preview is inert data: metadata, icon, manifest and uncompiled localization. No autoplay or live narration. Red Hook's official guide (https://steamcommunity.com/sharedfiles/filedetails/?id=819597757) documents data-driven resources; it does not establish a player autonomy interface. Next development: identify actual supported data/event bindings from the installed build using existing read-only evidence, then bind one bounded native text event if supported. No custom execution fallback.

## Enforcement

Static fixture header rejects non-fixture compilation or legacy runtime export macro. CMake rejects shared-library mode. Hosted test execution has per-test timeout and no runner deployment. Exact stock preview source/archive allowlist, XML validation, fixed metadata/activation policy, size caps and post-build verification; extras fail closed. These checks do not certify game compatibility, Windows filesystem adversarial races, existing installed files or thermal behavior. Legacy structural candidate checker is development-only, not a player release route.
