# v0.1.2.5.7.3 candidate
Green baseline 79e8ae10fc2cdc05e36d96ec85d675fd5537fbcf, run 48403088966.
Verified previous native state coverage: 424 exposed + 27 internal parameters.
UserSound adds optional internalValues, backward compatible with existing
library JSON. New snapshots include all 451 sound/preference values and
factory base. A/B uses V2 fullState with actual AU readback. Legacy user
sounds still restore through the previous parameter-only path.
Explicit local project save/restore stores active slot, both memories and
current sound in versioned binary plist in app preferences (one local
project, save replaces prior archive). Validation occurs before applying,
restore verifies live AU readback while resources unallocated. UI test
terminates app, instantiates a fresh out-of-process AU, restores project,
then switches both saved slots. Existing tests retained. This is the
containing app's project archive, not DAW document storage or the original
MPC extra A/B state; live UI switching and native host A/B persistence
remain open. No audio tails saved. No production MPC edits.
