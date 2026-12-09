# v0.1.2.3 — host synchronization candidate
Green baseline: 1cc5c76a98420926c08c730263478141c51c4360, run 48180435142.
Separates successful transport-state callback from musical-context callback.
Explicit Stop stops the host-synced arpeggiator; missing transport falls back
to its internal clock, while valid tempo remains usable by synced LFO/echo.
Invalid or out-of-range values are sanitized (1..1000 BPM, abs PPQ < 1e10).
Parameter event segments advance PPQ only during known playback.
Seek/loop relies on the original engine's PPQ discontinuity handling.
The development-only C ABI adds transportValid; all consumers rebuilt together.
Five CI jobs: native MIDI regression, bridge transport grid, original DSP
arp/LFO/effects regression, unsigned device build, simulator registration/audio.
No native host-context injection test or physical DAW test yet. No claims of
certified sync across commercial DAWs, no tempo-ramp interpolation yet.
No edits to MPC main.