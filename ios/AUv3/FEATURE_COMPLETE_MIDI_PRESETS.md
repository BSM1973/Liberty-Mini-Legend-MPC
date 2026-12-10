# Feature Complete First — external MIDI and integrated preset browser
Green editor baseline 6467fe0cc53033b2c97a90b5a1c0a6dd5665433b, run 48535150565.
Standalone connects the existing factory/favorite/user browser and shared
A/B comparison model. Browser requires stopped audio; quick factory
selection remains available during playback. Custom edited sound base
is recovered from AU state. CoreMIDI MIDI 1 input port discovers endpoints
and refreshes on setup changes; source and channel filter, packet-fragment
and running-status parser, ignores system/SysEx and realtime bytes.
UI test opens both browser and MIDI settings. Native Swift parser tests
added to existing three-job development workflow. Source disconnection
and filter change issue panic; audio callback continues owned by AU.
MIDI forwarded on UI queue immediately, not timestamp-accurate; physical
USB/Bluetooth devices, mixed keyboard/external note ownership, external
clock and MIDI 2.0 remain unqualified or unsupported. No permission or
Bluetooth-specific connection UI added. No MPC changes or new branch.
