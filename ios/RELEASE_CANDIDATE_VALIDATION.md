# Release Candidate — CI baseline and device qualification

Date: 2026-12-11.
Baseline b1cf4d2d0a13ea5891c1cd072edd9918b29cb17a.
GitHub Actions 48796030082: 7/7 successful. Device job 150021302157
confirmed Release compilation, metadata and ARM64 app/extension verification.
No signed package or physical qualification.

## Distribution preflight
- Add PrivacyInfo.xcprivacy explicitly as resources to both targets and validate
  built resources. CA92.1 covers local preferences in each app/extension
  defaults domain. Shared preset files use a group container; not shared defaults.
- Preliminary declarations: no tracking or collected data declared for the local
  instrument. Before distribution audit the final dependency/binary privacy report,
  all required-reason APIs, and actual data flows. App Store Connect declarations
  and public privacy policy require owner verification.
- App icon asset catalog is absent: commercial artwork, asset compilation and
  App Store metadata remain outstanding. Do not invent a brand logo.
- IDs com.libertymusicsoftware.minilegend and .auv3 and group
  group.com.libertymusicsoftware.minilegend must be provisioned by owner.
- Keep marketing version 0.1.2/build 1 pending owner release decision.
- Check current Apple SDK submission requirements before upload.
Apple reference:
https://developer.apple.com/documentation/technotes/tn3183-adding-required-reason-api-entries-to-your-privacy-manifest

## Physical qualification (not yet executed)
Record device, OS, host/version, output route, actual sample rate, actual buffer,
build SHA, expected and actual results; mark PASS/FAIL only with evidence.

| ID | Procedure | Acceptance | Status |
| --- | --- | --- | --- |
| P01 | Launch signed app; start audio; play 13 keys; octave, hold, pitch/mod, panic | audible notes, correct pitch, no stuck notes | NOT RUN |
| P02 | Portrait/landscape, all five synth pages; change values and VoiceOver | readable controls, reachable actions, correct units | NOT RUN |
| P03 | Connect USB/Bluetooth MIDI if available; notes/CC/channel filter | correct routing and clean disconnect | NOT RUN |
| P04 | Try 44.1/48 kHz, requested 32/64/128/256; record negotiated format | no unsupported-setting crash; report actual settings | NOT RUN |
| P05 | In a compatible AUv3 host load instrument, play, automate cutoff, save/reopen project | correct sound/recall, live parameter display | NOT RUN |
| P06 | Create preset in standalone; access in AUv3; reverse direction, favorites | same library on signed app group; no data loss | NOT RUN |
| P07 | Interrupt audio, change audio route, background/foreground | controlled stop/recovery and no stuck notes | NOT RUN |
| P08 | 30 min continuous audio at 48 kHz, smallest supported stable buffer, 1 and multiple instances | no audible dropout, crash, freeze or stuck notes; log CPU/thermal issues | NOT RUN |
| P09 | On physical iPad repeat layout, host and preset tests | no inaccessible controls or clipping | NOT RUN |

CI accelerated endurance previously passed 480 audio seconds. Shared runner
deadline overruns are unresolved as physical performance evidence. Do not claim
zero dropouts. Start P08 at negotiated 128/64 before trying 32 if supported.
No new synthesis, feature expansion, installer, signing or upload. No changes
to MPC main. Gold Master requires successful signed-device qualification.
