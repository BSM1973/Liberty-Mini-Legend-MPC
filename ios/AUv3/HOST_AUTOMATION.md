# v0.1.2.4.2 host automation qualification
Green baseline a925c3bf2415ea635c4cf16714db29c5d46a3357, run 48249088130.
Adds an out-of-process AUv3 AVAudioEngine offline test using the real
scheduleParameterBlock. Checks continuous/discrete capability metadata,
two simultaneous ramps spanning callback boundaries, audio energy response,
immediate event cancellation and restored audio. Existing registration and
MIDI tests unchanged. Energy thresholds are candidate test criteria, not
measurements from physical devices. No change to production DSP or automation
quantum. Exact host ramp onset and concurrent manual writes still open.
Six parallel jobs, no promotion until all pass.
