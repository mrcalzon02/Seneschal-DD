# SEN-12A — Native ownership foundation (0.1.4)

Builder SEN-B01. Portable C++17 ownership state machine, designed for serialization on the game thread. No external runtime or service required by this component; CMake and the compiler are developer tools only.

A proposal carries a revision and epoch; a guidance change, observed revision change or owner request invalidates old tickets. Only one dispatched action may be in flight. A human takeover request prevents further dispatch immediately, and actual human ownership is acknowledged after the adapter settles the in-flight action. Uncertain outcomes block automation, but not subsequent human ownership after settlement. Reconciliation must precede handback; handback enters paused and requires explicit Play. No actual keyboard, mouse, game memory or SDL events are emitted here.

Adapter obligations remain: call on one serialized game thread, validate session/campaign identity and freshness, snapshot legality, drain/cancel synthetic events before settlement, verify action-specific outcomes, persist pending intents and recovery, enforce input ownership in the actual game and provide emergency release. Revision numbers alone do not prove outcomes. A separate process restart/session needs fresh identity and durable reconciliation; this class only tracks state in memory. Do not deploy as a live mod or treat the simulated ownership test as native game integration.

## Reproducible tests
- cmake -S native -B build/native
- cmake --build build/native
- ctest --test-dir build/native --output-on-failure
- python -m unittest discover -s tests -q

Local Linux build: 1/1 native CTest passed, covering stale tickets, ownership requests, duplicate dispatch prevention, mismatched settlement, uncertain outcome, recovery and explicit handback. Python baseline: 28/28 passed. Windows compilation and actual game integration not tested. No neural inference, player ZIP or mod-folder activation proof. SEN-02A remains a P0 release blocker.
