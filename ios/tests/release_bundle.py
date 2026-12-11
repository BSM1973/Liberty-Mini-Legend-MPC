"""Inspect the actual built unsigned app and extension, not just source plists."""
import plistlib
import sys
from pathlib import Path

app = Path(sys.argv[1])
ext = app / "PlugIns" / "MiniLegendAU.appex"
def load(path):
    with path.open("rb") as f:
        return plistlib.load(f)

a = load(app / "Info.plist")
e = load(ext / "Info.plist")
assert a["CFBundleIdentifier"] == "com.libertymusicsoftware.minilegend"
assert e["CFBundleIdentifier"] == "com.libertymusicsoftware.minilegend.auv3"
assert a["CFBundleShortVersionString"] == e["CFBundleShortVersionString"] == "0.1.2"
assert a["CFBundleVersion"] == e["CFBundleVersion"] == "1"
assert a["MinimumOSVersion"] == e["MinimumOSVersion"] == "16.0"
assert set(a["UIDeviceFamily"]) == {1, 2}
assert set(e["UIDeviceFamily"]) == {1, 2}
assert (app / a["CFBundleExecutable"]).is_file()
assert (ext / e["CFBundleExecutable"]).is_file()
extension = e["NSExtension"]
assert extension["NSExtensionPointIdentifier"] == "com.apple.AudioUnit-UI"
assert extension["NSExtensionPrincipalClass"] == "MiniLegendFactory"
components = extension["NSExtensionAttributes"]["AudioComponents"]
assert len(components) == 1
component = components[0]
assert (component["type"], component["subtype"], component["manufacturer"]) == ("aumu", "LMlg", "LbMS")
assert component["version"] == 258 and component["sandboxSafe"] is True
assert not list(app.rglob("embedded.mobileprovision")), "This is unsigned CI, not a distribution artifact"
root = Path(__file__).resolve().parents[1]
for path in ("App/SharedPresets.entitlements", "AUv3/SharedPresets.entitlements"):
    ent = load(root / path)
    assert ent["com.apple.security.application-groups"] == ["group.com.libertymusicsoftware.minilegend"]
print("PASS Release bundle: identities, versions, device families, minimum OS, AU registration, matching source app group entitlements")
print("Provisioning, signed entitlements and installability NOT validated.")

# Each target uses its own UserDefaults domain. App-group preset data is
# stored in the shared file, not a shared UserDefaults suite.
for bundle in (app, ext):
    manifest = load(bundle / "PrivacyInfo.xcprivacy")
    assert manifest["NSPrivacyTracking"] is False
    assert manifest["NSPrivacyTrackingDomains"] == []
    assert manifest["NSPrivacyCollectedDataTypes"] == []
    reasons = {entry["NSPrivacyAccessedAPIType"]: entry["NSPrivacyAccessedAPITypeReasons"]
               for entry in manifest["NSPrivacyAccessedAPITypes"]}
    assert reasons["NSPrivacyAccessedAPICategoryUserDefaults"] == ["CA92.1"]
print("PASS privacy manifest resources in app and AUv3")
print("Source declarations only; final SDK/privacy report audit remains required.")

# Confirm asset compilation in the actual app, not merely the source catalog.
assert (app / "Assets.car").is_file(), "Missing compiled app icon assets"
icons = a.get("CFBundleIcons", {}).get("CFBundlePrimaryIcon", {})
assert icons.get("CFBundleIconName") == "AppIcon" or icons.get("CFBundleIconFiles"), "Missing primary app icon metadata"
print("PASS compiled app icon")

# Apple upload validation 90474: require real arrays in the built plist.
orientations = {"UIInterfaceOrientationPortrait", "UIInterfaceOrientationPortraitUpsideDown",
                "UIInterfaceOrientationLandscapeLeft", "UIInterfaceOrientationLandscapeRight"}
for key in ("UISupportedInterfaceOrientations", "UISupportedInterfaceOrientations~ipad"):
    assert isinstance(a.get(key), list) and set(a[key]) == orientations, "Missing iPad multitasking orientations: " + key
print("PASS iPhone/iPad orientations (Apple upload preflight 90474)")
