# v0.1.2.5.4 — candidate
Green baseline 7c6d3f31cf2ff4a7e1825a6f7813693c7fb4ec6a, run 48324262092.
Containing app persists favorites and named user snapshots in versioned
UserDefaults JSON. Original IDs unchanged. Snapshot includes base factory
index and all exposed AU parameter identifiers/normalized values. Restore
requires unallocated resources and exact parameter schema; verifies AU
readback. Pending parameter mailbox values are applied on subsequent render.
Not a full DSP state, not AU userPresets/fullState, not shared across hosts.
Nonexposed engine preferences, A/B snapshots and live program switching remain
open. User storage limit provisionally 1000; name length 80. Invalid library
is preserved and writes blocked. UI test uses isolated test suite and checks
favorites and user snapshot after app relaunch. Nine CI jobs, default quantum
16, experimental 8. No MPC source edits.
