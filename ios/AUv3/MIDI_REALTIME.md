# v0.1.2.2 candidate — MIDI realtime
Based on registration candidate dcd018a944173217e0e7fdd420bca50cb0ce2c42.
Preserves MIDI offsets in one DSP call unless an immediate parameter event
requires a segment boundary. Validates the whole event list before changing
DSP state, limits MIDI events to 1024 per callback, and flags recovery on
the next valid callback after invalid input. Recovery resets voices and FX
tails: an intentional failure-mode tradeoff, not a normal playback action.
MIDI 1.0 channel messages only; MIDI 2.0, SysEx, sustain, ramp automation
and real host scheduling qualification remain open. No new allocations in
the adapter callback. Original DSP realtime behavior still needs profiling.
Native bridge regression source tests offsets, multichannel note input,
pitch bend, channel pressure, zero-velocity note-off, overflow, invalid
events and explicit reset. AUv3 wrapper behavior needs separate native
host tests; these bridge tests alone are insufficient.
Do not promote before registration and this candidate are both green.

Consolidated with validated registration commit 84d89ca4ba2253af0d97e6129e7604f559fda4df.
Three parallel jobs: bridge MIDI matrix, device build, simulator discovery and MIDI rendering in AVAudioEngine offline host. No physical device or realtime deadline claim. Simulator test requires actual note energy and silence after release and all-notes-off; not a substitute for precise host offset qualification.
