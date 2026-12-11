# Feature freeze — low latency AU state publication
Baseline 92c86f0f3ab46443036e1f46ed32b9b5738eb60e, run 48757464037 7/7 green.
Avoid identical clean atomic mailbox CAS. Use one persistent parameter scan
for exposed mailbox readback and full-state snapshot; publish a new coherent
snapshot only after value/base change. Invalidate after allocation discards
publication queue; retain pending-change flag if submit fails. Consumer
continues retaining the last completed capture. No change to normalized
parameter values, DSP, automation quantum or fade duration. No added render
allocations or locks. New regression verifies suppression, manual edit
precedence, internal/base changes, invalidation and latest-wins behavior.
Comparison measures two-scan versus combined wrapper (both use optimized
mailbox) plus actual native DSP, 32/64 at 44.1/48/96/192 kHz; 1000 timed
blocks each after warmup. Shared runner timings are exploratory, not physical
iOS realtime certification. Actual hosted AUv3 regression remains enabled.
No claim of a measured CPU gain before CI completes.
