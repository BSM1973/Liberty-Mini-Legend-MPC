# Feature Complete First — settings and adaptive keyboard
Baseline 373e9d6be0b9280d2e6341615f138131b0ed690a (48592129092 green).
Standalone preferences request 6 sample rates, 6 buffers, tactile velocity,
MIDI channel and automatic keyboard visibility. Display negotiated sample
rate and duration; sample count estimated from session duration. Audio
settings change only while stopped, persisted in local defaults with
validation and reset. AUv3 settings show host-owned format and maximum
block, never modify audio session. Keyboard heights adapt to compact
vertical and regular horizontal size class. Native persistence test and
simulator settings screen smoke added. Shared app/extension preset storage
requires app group entitlement and coordinated migration, not done here.
No hardware negotiation, tablet layout, real DAW or physical MIDI claims.
No new branch or DSP changes.