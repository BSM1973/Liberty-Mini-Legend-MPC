# v0.1.2.5.6.4 candidate
Green baseline db582c6ea79cfe6b6b09fdf7e21e342dcbe6b7db, run 48375976853.
15 configurations per fade. Max boundary jump / overruns / max mute ms:
2 ms: .001235923 / 5 / 9.6372
5 ms: .000493693 / 1 / 6.6213
10 ms: .000212124 / 0 / 1.6327
Keep default 5; qualify 10 in actual AU simulator.
Preallocated three-slot request queue with exclusive ownership, serialized
control writers, latest pending request wins, no render locks or allocation.
Factory and custom snapshots share the queue. Versioned partial fullState
dictionary carries original factory base and all exposed parameter values.
Invalid states rejected before submission. Live snapshot capture is a
per-parameter mailbox read, not yet a coherent single-buffer capture.
Host test restores two snapshots during a held note and checks every
exposed parameter, then verifies rejection of invalid input. Native queue
stress sends 100000 requests. UI live A/B remains disabled pending async
acknowledgment and full state integration. No final DAW state contract,
internal nonexposed state, or physical device certification. MPC main
unchanged.
