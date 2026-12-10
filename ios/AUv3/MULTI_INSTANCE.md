# v0.1.2.6 native multi-instance qualification candidate
Green baseline 316e9eb3b1beac86b4ce30fb672ecef16e723bcf, run 48498065082.
Reuse the existing iOS integration branch and workflow. Four native jobs
for 2, 4, 8 and 16 live instruments. Each covers 44.1/48/96 kHz and
32/64/128/256/512 frames. Independent sounds, MIDI, internal preferences,
mailboxes, automation timelines, preset requests and transition envelopes.
Compare each sample against an isolated reference in serial host processing
and concurrent per-instance threads, assert finite output and maximum
absolute error < 1e-5, compare 451 persistent parameters after serial render.
Report aggregate serial P95, maximum and overruns; timing is observational
on shared CI, not an iPhone realtime certification. Actual native AU
extension simultaneous rendering remains a subsequent qualification; the
existing two-instance document isolation test and 15 regression jobs retained.
No DSP or MPC main changes. No change to synth monophonic design.
