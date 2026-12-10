# Feature Complete First — native host editor
Green baseline 0ad745bd8aeac5a8eb3e6f6bc9e8d8284f3994c7 (48585309197).
Convert existing principal class to AUViewController + AUAudioUnitFactory,
com.apple.AudioUnit-UI. Preserve component identity and DSP implementation.
Embed the shared SwiftUI SynthEditor, VintageControls, FactoryPresetBrowser,
PresetLibrary and PresetComparison in the extension target. Per-factory unit
creation synchronized; connect view when both unit and view loaded, on main.
Host requests actual remote view via AUAudioUnit.requestViewController,
presents it and tests nonnil controller. Embedded editor uses host audio
resources, no standalone engine or AVAudioSession control. Factory presets
available live; advanced browser and internal preferences stopped only.
Extension and containing app user defaults are separate without an app
group; shared user library and host automation refresh for individual
parameters are not yet qualified. No physical DAW host testing. No new
branch, no production DSP changes, 3 development jobs retained.
Reference: https://developer.apple.com/documentation/CoreAudioKit/AUViewController
