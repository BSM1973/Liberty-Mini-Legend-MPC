# v0.1.2.4 automation foundation candidate
Baseline 50a0db3706edced308e78c9e0a348ad61c1fa130, green run 48245702495.
Expose CanRamp only for automatable continuous float controls.
Immediate events keep sample offsets and cancel active ramps on that address.
Continuous ramps use a 16-sample zero-order hold with exact start and endpoint;
the quantum is preserved across callback boundaries. This is not per-sample
interpolation. Discrete and nonautomatable controls do not accept ramps.
Ramp replacements start at the last applied value; event order is preserved.
Render storage allocated before audio; no new allocation in timeline operations.
Transport positions and MIDI offsets are adjusted for render subsegments.
Clear pending ramps on reset, resource deallocation and rejected event recovery.
Concurrent out-of-band parameter tree writes are not yet coordinated with
active ramps. AU host ramp delivery and CPU/deadline behavior require separate
qualification, including native iOS host tests. Existing simulator MIDI test
does not exercise ramps. Six CI jobs; original MPC main untouched.
