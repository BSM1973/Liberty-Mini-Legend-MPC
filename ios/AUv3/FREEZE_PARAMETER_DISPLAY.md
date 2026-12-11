# Feature freeze — parameter display correction
Baseline 65969a0c36c031166db7709895816fa3244b8f37, run 48639098332 seven green.
AU host normalized 0..1 addresses and state format unchanged. Original pinned
MPC SDK Param::toPlain and Param::display format user-facing values including
logarithmic cutoffs/time constants, dB, Hz, ms, choice labels and integer values.
Add AU implementorStringFromValueCallback backed by immutable metadata.
Rotary readout and accessibility value use actual AU formatted string.
Six continuous internal laboratory ranges corrected from normalized percent
to their original units. Existing menu labels remain; no control-range,
automation, preset or DSP behavior changes. New native test covers five
normalized points across all 451 persistent parameters, 2255 format checks,
cutoff log midpoint and endpoints, volume, integer and choice references,
invalid arguments and nonmutation. Pending CI and physical visual checks.
