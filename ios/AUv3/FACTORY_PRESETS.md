# v0.1.2.5.1 candidate
Green baseline 697e03e8ff8dce83a35dad9046c191a22508430f, run 48286502382.
Native AU factoryPresets catalogue with original names and indices 0..200.
Initial preset 0. Selection while resources are unallocated applies the
original program and updates the parameter mailbox. When allocated, the
request is deferred until the next allocation; currentPreset reports applied
rather than pending selection. No program loads on audio thread. Live
switching, observer notifications, state persistence and user presets remain
open. Manual edits mark current preset custom; original bank unchanged.
Native test verifies 201 unique names, exposed parameter signatures and
finite nonzero audio. Host test selects every preset out of process before
allocation, verifies distinct exposed values and reports result. Default
automation quantum 16 remains; 8 experimental. No physical device or DAW
certification. No changes to MPC main.
