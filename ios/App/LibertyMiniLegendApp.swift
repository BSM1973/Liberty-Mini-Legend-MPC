import SwiftUI
import AVFoundation
import AudioToolbox

@main
struct LibertyMiniLegendApp: App {
    var body: some Scene { WindowGroup { RegistrationView() } }
}

struct RegistrationView: View {
    @State private var status = "Not tested"
    @State private var instrument: AVAudioUnit?
    @State private var busy = false
    var body: some View {
        VStack(spacing: 20) {
            Text("LIBERTY MINI LEGEND").font(.title2.bold())
            Text("iOS AUv3 — registration diagnostic")
            Text(status).accessibilityIdentifier("registrationStatus")
            Button("Verify Audio Unit") { verify() }
                .accessibilityIdentifier("verifyAudioUnit")
                .disabled(busy)
        }.padding()
    }
    private func verify() {
        busy = true
        status = "Searching"
        let desc = AudioComponentDescription(componentType: kAudioUnitType_MusicDevice,
            componentSubType: 0x4c4d6c67, componentManufacturer: 0x4c624d53,
            componentFlags: 0, componentFlagsMask: 0)
        let components = AVAudioUnitComponentManager.shared().components(matching: desc)
        guard components.count == 1 else {
            status = "FAIL discovery: \(components.count)"
            busy = false
            return
        }
        AVAudioUnit.instantiate(with: desc, options: [.loadOutOfProcess]) { unit, error in
            DispatchQueue.main.async {
                busy = false
                guard let unit = unit, error == nil else {
                    status = "FAIL instantiate: \(error?.localizedDescription ?? "no unit")"
                    return
                }
                let au = unit.auAudioUnit
                guard au.inputBusses.count == 0, au.outputBusses.count == 1,
                      au.outputBusses[0].format.channelCount == 2,
                      let tree = au.parameterTree, tree.allParameters.count > 30 else {
                    status = "FAIL buses or parameters"
                    return
                }
                instrument = unit
                status = "PASS AUv3 registration"
            }
        }
    }
}
