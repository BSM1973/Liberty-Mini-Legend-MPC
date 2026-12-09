# v0.1.2.4.3 automation precision candidates
Green base 99e27653d18f3d632c3f813ce6901f12e89ee6e7, run 48267779704.
Replace full parameter scan by preallocated sorted active-index list.
Compare quantum 16 (reference), 8, 4 and 1 (experimental); default remains 16.
Each candidate: deterministic randomized oracle, original ramp tests and
45 DSP measurement configurations (3 rates, 5 buffers, 1/8/32 active ramps).
CSV records mean, p95, max, deadline overruns and theoretical hold error.
Timing on a shared macOS runner is not a physical iOS deadline qualification;
no timing claims or automatic candidate selection from these measurements.
Device and simulator use default 16 and existing actual AU host tests.
No concurrent manual-write solution in this phase. No MPC main changes.
