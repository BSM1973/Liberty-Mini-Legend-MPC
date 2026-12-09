# v0.1.2.5.5 — candidate
Green baseline e9b0b797481c64c418690da6d6027302c957554d, run 48337765865.
Per-instance containing-app A/B snapshots of original factory base and exposed
AU parameters. Outgoing edits captured before switch, initial empty slot
cloned, copy in either direction, real AU readback via PresetLibrary.restore.
The slots survive reopening the browser but are not persisted across app
relaunch or included in DAW fullState yet. Comparison is disabled while
render resources are allocated. Not an audio crossfade or live switching.
UI test selects two real factory sounds, switches, copies, reopens and
checks the returned names after successful parameter readback.
Nine existing jobs retained. Original MPC DSP and main unchanged.
