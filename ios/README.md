# LIBERTY MINI LEGEND — iOS EDITION | v0.1.1 foundation
Source baseline: MPC main 1c36d7ca930053262ca7a4df06b7471f641fe155 (manifest 1.0.0).
This branch does not ship an iOS application yet. It embeds the original
monophonic DSP in a C ABI, with the original MIT framework pinned as an
internal build dependency. No VST2 entry point is exported by the embedded
translation unit. The original source is unchanged except for the entry
guard. Calibration must be generated offline by the existing tool.
The C ABI is a development interface, not a released ABI. Prepare/reset,
preset selection and destruction require rendering to be stopped.
No Audio Unit, MIDI queue, audio session, UI, state serialization bridge,
code signing or physical iOS qualification has been implemented yet.
The render adapter accepts bounded sorted MIDI 1.0 events and optional
tempo/PPQ/playing information; transport mapping and overflow recovery
must be qualified in the native AUv3 wrapper. Automation event timing,
state snapshots, preset transitions and real-time safety of all original
DSP paths require separate tests. Minimum target iOS 16 is provisional.
Next: native AUAudioUnit instrument and containing application, host
state and MIDI scheduling, standalone AVAudioEngine, adaptive FR/EN
interface with seven original sections, touch keyboard and 201 sounds.
No edits to main, no merge into MPC release.