# v0.1.2.5.6.2 transition qualification
Green baseline 6e9ff12e9baf123e600c6f2f2dc32851bff38dbc, run 48358747618.
Keep the existing 5 ms production fade; 2 and 10 ms are test-only candidates.
Three native jobs cover 15 rate/buffer configurations each and nine
program switches per configuration (405 transitions total). Record boundary
jump, raw boundary jump, estimated gain-envelope contribution, peak and slope,
program update time, block time, overruns, mute interval and transition length.
Assertions check finite output, gain-envelope agreement, exact zero before
switch, bounded first post-switch sample, parameter equality, and bounded
transition duration. No claim of audible transparency: musical slopes are
not click counts and shared runner timing is not device realtime certification.
Existing held-note, host and all other ten jobs retained. Live A/B/user
snapshots are still open. No original DSP edits or MPC main changes.
