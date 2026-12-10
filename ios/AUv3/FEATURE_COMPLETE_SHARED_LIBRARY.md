# Feature Complete First — shared preset library and settings recovery
Run 48600540560: native green; both Xcode builds failed with Section generic
inference at NativeEditor.swift:76. Replace host settings Form/Section
with explicit ScrollView/VStack/typed rows; import AVFoundation for format.
No host audio session mutation. Add app-group entitlements to both targets
and a shared JSON file protected by a stable separate cross-process lock,
atomic replacement and read-modify-write. Preserve local legacy library
during migration and reject invalid data. Fallback to local defaults when
group unavailable (e.g. unsigned development); show storage mode and reload
on browser opening or explicit refresh. Test storage helper on temporary
directory; this is not proof of actual signed app group IPC.
The proposed group identifier must be registered for both App IDs and
provisioning profiles in Apple Developer before signed device validation.
No new branch or DSP changes. Feature complete candidate after build
and review, not certification. Remaining physical audio, host and
iPad layout, automation refresh, MIDI timing and signed storage tests
are final qualification issues.
