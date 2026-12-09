# v0.1.2.5.6 — candidate
Green baseline 4458c1f4491d4bf1cbaec7267b3d795c46b66c59, run 48352691940.
When allocated, native currentPreset setter publishes a pending factory
index atomically. Audio thread fades output down over 5 ms, updates program
parameters at next valid block boundary, and fades up over 5 ms. The pinned
SDK setProgram iterates existing plain values; bridge does not call reset,
preserving held notes and effect state. Latest request wins. Scheduled host
events and pending manual edits override preset parameters. No new render
allocations. An extra silent interval up to one host block is possible.
This is fade-through-zero, not seamless dual-engine crossfade. No claim
of inaudibility, no live A/B/user snapshot restoration yet. Native matrix
15 rate/buffer configurations, plus actual out-of-process AU host test
with 128-frame buffers, held notes and latest-request selection. Ten CI
jobs. Physical-device CPU and acoustic validation remain open. MPC main
unchanged.
