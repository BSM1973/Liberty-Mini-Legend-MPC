# v0.1.2 NATIVE AUv3 INSTRUMENT — draft
Depends on v0.1.1 DSP Bridge Foundation at 59268bcc55180326a95c17c10ee3fbade6161b40.
No build dispatch or release until that foundation is green.
First source candidate: native AUAudioUnit subclass, factory, zero input and
planar stereo output, preallocated buffer fallback, host tempo/transport,
MIDI 1.0 and normalized immediate parameter events at sample boundaries.
The AU parameter addresses are the original parameter indexes; no renumbering.
Non-automatable controls are intentionally not exposed in this initial tree.
This is not yet a registered app extension or an installable iOS app.
No Xcode project, extension Info.plist, AU state restoration, factory preset
selection, parameter ramps, MIDI 2.0, UI, or signing is delivered in this draft.
Unsupported event types, event overflow, host transport, note release,
thread safety, parameter segmentation and actual AU host behavior require tests.
The native source is uncompiled as of the initial commit.
After the base build succeeds: review/rebase onto its validated head, compile
against actual iOS SDK, add containing app and extension target, test AU
registration and instantiation, verify MIDI and automation in an iOS host.
No change to MPC main.
