# SEN-03/05 — Bounded state and action policy, checkpoint 0.1.10

Builder SEN-B01. Design directive: a specialized game agent should not generate a paragraph of language to decide each turn. Prefer deterministic micro-skills, followed by a compact trained action-ranking policy. Retain the LLM for ambiguous strategic decisions, operator language interpretation and optional commentary. All player components must remain embedded and offline in the single-mod distribution.

## State contract to implement
Use typed player-visible values, stable identifiers, explicit unknown masks and versioned units. Keep static skill/enemy/item definitions in a bundled catalogue; reference IDs rather than repeat descriptions. Observe on game events and reuse unchanged features. Store campaign-wide details outside the immediate combat input. Include only relevant memory and standing guidance. State is finite in representation, but combined possibilities, hidden information, random outcomes and long-term tradeoffs are substantial.

- Shared: campaign/session/revision, scene, objective, difficulty, current ownership, legal capabilities and typed restrictions.
- Combat: active actor, heroes and enemies, rank/size, health/max health, stress, status effects and durations, skill availability, legal targets, turn/round, visible encounter risks.
- Expedition: current room/tile, visited/scouted map graph, reachable exits, quest progress, light, supplies, inventory capacity, visible hazards and camping eligibility.
- Hamlet: roster/availability, equipment, learned skills, recovery needs, gold/heirlooms, mission requirements, upgrades and costs.
- Persistent guidance: priorities, protected heroes, resource limits and mission intent. Translate natural language to inspectable constraints; never assume unrecognized instructions were applied.

The existing Snapshot only carries minimal scene/turn/room/action information. The expanded feature encoder and live readers are NOT implemented by this commit. Missing critical features must not be treated as zero or guessed.

## Execution paths
1. No permitted action: HOLD. Trusted deterministic rule may authorize a singleton; mere legality does not prove desirability. No neural call in this path.
2. Preferred performance path: a single action-scoring forward evaluation over current legal action features, with an explicit HOLD score. Native select_scores validates score count, finite values and unique nonzero IDs, then selects argmax. HOLD wins ties; other ties follow supplied menu order. submit_scores binds the score ordering to the immutable request menu and sends the result through the existing acceptance contract. No neural text generation required. Actual inference head, weights and feature encoder are outstanding.
3. Compatibility path: seven branch choices plus HOLD at each node, at most three selections for a menu of 256. Balanced groups preserve reachability but are not semantic skill groups; semantic grouping, request-bound tree construction and real tokenizer/logit constraints still need implementation. The host must bind each tree and output to the original request and cancel expired work. A one-character response does not imply one tokenizer token without testing.
4. Narration is separate from the critical decision path; deterministic source-labelled text now, richer state-based explanation later. Do not fabricate reasoning or wait for commentary before acting.

## Performance gates
Provisional engineering targets, subject to hardware benchmarks: ordinary tactical decision P95 <=500 ms, strategic decision P95 <=2 s, hard per-decision timeout 5 s including prefill, scoring and decode (not animations). No infinite retries or blind fallback. On timeout hold and allow human control; the backend must actually support cancellation. Measure prefill, scoring/decode, end-to-end latency, memory, CPU/GPU load, choice accuracy, mission completion and regressions against full-menu baselines. Count actual neural calls and generated tokens; do not substitute routing tests for neural benchmarks. Prefer one-pass ranking over multi-call branching when faster. Targets are not measured results.

## Validation
Standalone local Linux C++17 build with -O2 -Wall -Wextra -Werror passed. Exhaustively checked 32,896 target paths across menu sizes 1–256, at most three selections; tested deterministic singleton, hold, timeout, malformed choices, duplicate IDs, score validation, nonfinite values, request ordering and acceptance stubs. Previous full native and Python suites not rerun in this iteration. CMake registration added. No real model, inference speed, feature acquisition, game, Windows build or ordinary mod activation verified. No extra player dependency. This is a routing prototype, not a deployable mod.
