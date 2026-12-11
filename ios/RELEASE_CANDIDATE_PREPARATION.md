# Release candidate preparation — 2026-12-11

Frozen baseline d9277766e048f670287967a2d46d1388f0ca3b8c.
Run 48780771566 completed 7/7 successfully.
Eight native accelerated endurance configurations passed: 480 audio seconds,
112 preset changes, 480 automation cycles. State coherence and finite stereo
output passed. Timing overruns remain: 472 total across 1,069,032 rendered
blocks (includes partial final blocks); no physical realtime qualification.
P95 microseconds / overruns by rate and buffer:
44100/32 43.708/15, 44100/64 83.500/2, 48000/32 46.542/21,
48000/64 89.292/1, 96000/32 45.041/27, 96000/64 80.541/35,
192000/32 45.625/255, 192000/64 80.500/116.
These are shared macOS runner observations, not proof of device scheduling.
Retain existing defaults (automation quantum 16, fade 5ms) and all tests.

## This commit
- Compile device app and extension in unsigned optimized Release configuration.
- Run all four simulator test suites in Release configuration, retaining variants.
- Inspect actual built plists, ARM64 binaries, AU identity, app/extension version
  alignment, device families, minimum iOS and matching source entitlements.
- Preserve seven-job matrix and native tests; no new features, DSP changes,
  build number changes, branch, installer, archive, signing or publishing.
- Remove unsigned device zip creation from CI during freeze; no distribution package.

## Release blockers
- All seven Release qualification jobs must pass on this commit.
- Verify signed standalone and hosted AU on physical iPhone and iPad; exercise
  MIDI, notes, automation, preset and project recall, interruption/route changes,
  layout, touch controls and sustained realtime audio at negotiated rates/buffers.
- Register and provision both bundle IDs and the App Group under the owner's
  Apple Developer team; test cross-process storage on signed device.
- Audit production icon, store metadata, privacy declarations and signing.
- Do not claim Gold Master, installable iOS build or App Store readiness from CI alone.
