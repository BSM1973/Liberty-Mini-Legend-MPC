# Preset browser recovery
Run 48311588496: 7/9 passed; both simulator jobs fail at selection of
02 Walnut Lead after search. Result count is correct, current preset stays
Init, and selection-status text is absent. This suggests the touch action
did not execute, but the root cause is not proven until retest.
Candidate replaces the sheet with full-screen presentation, uses explicit
search focus and dismissal, scroll view with full-width hit targets, and
displays the actual AU preset readback. UI test requires a hittable result,
real AU preset selection and persistence after reopening. No relaxed
assertions or fake selection. All nine jobs retained. DSP unchanged.
