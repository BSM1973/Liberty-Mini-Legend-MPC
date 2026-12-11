# TestFlight preparation — 2026-12-11

No upload performed. No Apple account access, signing identities or provisioning
profiles verified. Existing privacy run 48803165085 still not complete when this
change was prepared. Do not equate unsigned CI with TestFlight availability.

Apple requires Xcode 26 or newer for iOS uploads at this date:
https://developer.apple.com/help/app-store-connect/manage-builds/upload-builds/
Use macos-26 for Xcode device/simulator builds, check Xcode and iOS SDK >=26.
Native benchmarks remain on macos-15 for comparability. Requalify all seven
jobs on this change. Provisional icon generated from checked-in Swift source
(opaque, no pre-rounded corners), not official Liberty artwork. Owner may
replace the source artwork before final distribution. No network data collection
declarations changed; audit required before distribution.

## Owner-side prerequisites
1. At https://developer.apple.com/account/resources/identifiers/list register
   explicit app IDs com.libertymusicsoftware.minilegend and
   com.libertymusicsoftware.minilegend.auv3 if absent. Enable App Groups for both;
   register and associate group.com.libertymusicsoftware.minilegend.
2. In https://appstoreconnect.apple.com/apps create the iOS app record
   Liberty Mini Legend for the containing app's bundle ID, if absent.
3. On the Mac with Xcode 26+, XcodeGen and Git, clone/check out this iOS branch.
   From repo root run bash ios/scripts/prepare_testflight.sh.
   Open ios/LibertyMiniLegend.xcodeproj. In Signing & Capabilities choose the
   owner's team on BOTH targets and enable automatic signing; confirm the
   shared group and matching identifiers. No credentials in Git/chat.
4. Choose Any iOS Device and Product > Archive. Inspect signing, app icon,
   privacy report and versions. In Organizer choose Distribute App >
   TestFlight Internal Only (for a private test candidate). Verify the intended
   version/build has not previously been uploaded; increment both build numbers
   together if needed. No automatic App Store publication.
5. After Apple processes the build, select the internal tester group in
   App Store Connect and add the owner's Apple account as tester.
   TestFlight on iPhone can then install the invited build.
6. Run physical acceptance checklist in RELEASE_CANDIDATE_VALIDATION.md.
   Test signed app-group sharing, real AUv3 host, audio/MIDI, latency and UI.

References:
https://developer.apple.com/help/account/identifiers/register-an-app-group/
https://developer.apple.com/documentation/xcode/distributing-your-app-for-beta-testing-and-releases/
No archive, signing or upload performed by this commit.
