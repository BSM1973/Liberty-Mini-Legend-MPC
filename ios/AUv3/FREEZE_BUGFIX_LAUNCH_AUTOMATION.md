# Feature freeze — launch and editor state defects
Baseline 213ef417f1df531bfdd7a2db3856ade2e4fb8d12; run 48628724648
all seven jobs green (native, multi, device, three iPhone, iPad).
Commercial app no longer exposes registration test screen at startup:
uses existing bounded out-of-process registration and opens existing
standalone instrument, with audio stopped until explicit start.
Failure remains visible with retry; diagnostics accessible on landing,
existing tests opt into -MLDiagnostics. Local project actions retained.
New UI test exercises normal launch and reopen without diagnostics.
Editor now polls visible AU parameter readback at 4 Hz while running,
avoids overwriting the actively dragged rotary control, refreshes after
page/module change. This fixes stale displayed values; does not change
host automation timing or engine implementation. Manual validation in
real hosts still required; no new feature or DSP change.
