# Feature Complete First — v0.1.3 standalone integration candidate
User-approved development policy: implement independent functional blocks on
the existing iOS integration branch, defer exhaustive qualification to freeze,
never certify a pending or failed test. Prior queued consolidated build
48525058769 is not replaced or cancelled.
This commit adds a containing-app standalone AVAudioEngine host using the
installed AUv3, explicit playback session start/stop, preferred 48 kHz and
128-frame duration (actual session values displayed), touch keyboard, octave,
hold, panic, pitch and modulation, factory menu and 12 principal controls.
Stop on app inactivity/interruption. Initial diagnostic screen remains.
UI smoke verifies navigation and initial stopped state; actual hardware audio,
touch gestures, latency, external CoreMIDI and the final graphical interface
remain to qualify. No claim of full standalone completion.
Push: three jobs (native-regression, device, standard simulator).
Full six-job qualification still available via workflow_dispatch or
ios-feature-freeze-* tag. No existing test deleted. No new branch, no MPC
engine change. Freeze only after complete planned UI/modules and integration.
