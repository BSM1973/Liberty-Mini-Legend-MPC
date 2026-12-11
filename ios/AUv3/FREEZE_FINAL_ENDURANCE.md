# Feature freeze — final native endurance
Baseline e878abd12cc219f62e4641cb8afcc0d3aebe88db, run 48765071150: seven green.
Publication comparison: mean improved in 7/8 scenarios; 48 kHz/32 regressed
(20.788 to 27.105 us); deadline overruns remain in some scenarios. Combined
publication emitted 1 snapshot rather than 1100 in each unchanged scenario.
These measurements used one shared macOS runner and both comparison modes
used the optimized mailbox; no hardware realtime claim.

Add 60 seconds of sample-clock render per configuration, 44.1/48/96/192
kHz x 32/64 samples, 480 seconds total. Exercise the bridge, timeline,
mailbox, preset queue, fade and coherent state publication, 14 live preset
requests per configuration (factory and custom), 60 note/automation cycles,
finite stereo samples, nonzero energy, exact snapshot readback and completion
counts. Record p95/max block duration, budget overruns, peak and energy.
The harness renders offline, does not measure physical device scheduling
or true continuous wall-clock endurance, and does not instantiate AUv3.
Existing hosted simulator AUv3 tests and seven CI jobs retained.
No production DSP or feature changes. Remaining release gates: signed
iPhone/iPad trials, real AUv3 hosts, App Group registration, release signing.
