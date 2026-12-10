# Feature Complete First — editor integration
Prior candidate 9cd25c09e42f4e5501535ba6cf8271808c6b7644 passed three CI jobs.
Replace provisional twelve sliders with five pages in containing app:
PRINCIPAL, LABO, MODULATION, ARPEGIATEUR, EFFETS. Classify every exposed
AU parameter by stable identifier; select module groups, use named choices
for known discrete values, normalized sliders for continuous values.
All 27 internal preferences editable via validated V2 state when audio
is stopped, including five arpeggiator preferences. Apply and verify
readback; no control-thread direct DSP access. Existing standalone keyboard
and preset menu retained. UI is a functional candidate, not pixel-perfect
vintage or embedded AU view. MIDI external, preset browser integration,
responsive polish and physical testing remain open. No new branch, three
normal development jobs, full qualification retained for freeze.