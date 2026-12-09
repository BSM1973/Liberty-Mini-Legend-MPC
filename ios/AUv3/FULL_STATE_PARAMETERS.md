# v0.1.2.5.7.1 candidate
Green baseline 799a522671f961e559b68dae4113d2ae3252a37a, run 48388739619.
Version 2 of native fullState includes all automatable sound parameters and
nonautomatable engine preferences VcoEngine through Count. Meters, momentary
commands, derived readouts and MPC browser UI state are deliberately excluded.
Version 1 remains accepted; absent internal preferences are preserved.
Completed audio-block snapshot published via preallocated three-slot queue;
reader caches latest coherent publication under control lifecycle mutex.
Before allocation read engine plus pending exposed mailbox edits. During
render, fullState returns last completed block, not unprocessed manual edits.
No audio-thread lock or new allocation in publisher. Native parameter
roundtrip and actual AU host live restore, legacy compatibility tests.
Not final fullState: original MPC extra A/B state, iOS library A/B and DAW
project reopen qualification remain open. No live DSP histories/tails saved.
No changes to MPC main. Default fade 5ms, experimental 10ms.
