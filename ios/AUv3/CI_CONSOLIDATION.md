# CI consolidation and A/B recall recovery
Run 48517082455 had extensive macOS runner queue time and one UI failure:
testProjectABRecallAfterRelaunch expected B, received A; expected Walnut,
received Copper. Exact underlying cause is not established; initial B tap
was not asserted before selecting Copper. Make A/B targets larger, capture
the selected slot synchronously after every load and before explicit close,
remove late onDisappear capture, isolate/reset project test storage only on
first launch, assert B selection before saving and after reopening. No
relaxed sound assertions. Matrix reduced from 19 to six jobs: all original
11 non-multi native configurations grouped in native-regression; four
multi counts grouped in native-multi; unchanged device and three simulator
configurations. Same macOS runner label and sample-rate/buffer tests.
No DSP changes, no MPC main modifications, no new branch. Existing run
left intact; no guaranteed queue availability.