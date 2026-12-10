# v0.1.2.5.8 native document recall candidate
Green baseline 685db5e518e0b5d03abcf469265ec629792b9916, run 48406064771.
Implement Apple AUAudioUnit fullStateForDocument getter/setter, independent
of ordinary sound state. 451 values per sound; optional native A/B metadata
with active slot and both snapshots. Document getter refreshes active slot
from actual current sound, inactive slot is instance-local. Validate both
slots and component identity before any mutation; legacy bare V1/V2
snapshots supported. The containing app publishes A/B on explicit project
save when both slots exist. Native host test serializes document to binary
property list, instantiates second out-of-process AU, restores every value
in both slots, checks malformed inactive slot rejection and independent
source state; old documents still accepted. Existing live restore tests
retained. Host document metadata is control-thread only; no new render
allocations. No claim of external DAW project compatibility until physical
host tests; embedded AUv3 UI must still be developed, live A/B controls
remain disabled. MPC main unchanged.
