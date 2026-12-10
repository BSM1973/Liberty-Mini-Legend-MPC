# Liberty Mini Legend iOS — Feature Freeze
Date: 2026-12-10. Baseline 802aa46226d1448ca3eaa3d174a337c9ad95e96a,
run 48618798093: native regression, unsigned ARM64 build and simulator green.
Freeze applies to current implemented scope, not a claim of commercial completeness.
No new synthesis or UI modules; only defects, integration gaps, compatibility,
performance, accessibility, ergonomics and distribution preparation.

## Qualification
- Full native regression, 201 presets, MIDI, transport, 451 persistent parameters,
  storage transactions and preferences.
- Automation quanta 1/4/8/16 and transitions 2/5/10 ms: comparison evidence,
  not automatic change to default settings (16 and 5 ms).
- Multi-instance 2/4/8/16, serial/concurrent isolation.
- Unsigned device ARM64 compilation; iPhone simulator default plus two
  alternatives, iPad simulator default. Preserve all UI tests and log artifacts.
- Record actual failures and fix without weakening tests. Use one branch.
- Final manual tests: physical iPhone/iPad layout, real audio and MIDI,
  latency/CPU at hardware-supported rates and buffers, real AUv3 hosts,
  host automation refresh and project recall, shared library on signed app group,
  simultaneous keyboard/external MIDI and timing. Verify every exposed control
  maps to its true parameter kind, range and display; audit native UI rendering
  beyond nonnil controller. Check app launch experience and release metadata.
- App group identifier registration and provisioning remain unverified.
- Do not claim Gold Master or create a release/installable archive until
  outstanding release gates are satisfied. iOS uses signing and TestFlight;
  macOS notarization does not apply.
- No changes to original MPC main or commercial product.

Full matrix runs on normal branch pushes during bug fixing; no Autopilot,
no extra branches. Compare metrics on same runner class; shared runners do
not certify physical realtime performance. No version number change yet.
