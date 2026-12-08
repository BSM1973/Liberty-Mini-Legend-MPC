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
    @State private var midiStatus = "Not tested"
    var body: some View {
        VStack(spacing: 20) {
            Text("LIBERTY MINI LEGEND").font(.title2.bold())
            Text("iOS AUv3 — registration diagnostic")
            Text(status).accessibilityIdentifier("registrationStatus")
            Button("Verify Audio Unit") { verify() }
                .accessibilityIdentifier("verifyAudioUnit")
                .disabled(busy)
            Text(midiStatus).accessibilityIdentifier("midiStatus")
            Button("Verify MIDI Audio") { verifyMIDI() }
                .accessibilityIdentifier("verifyMIDI")
                .disabled(busy || instrument == nil)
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

    private func verifyMIDI() {
        guard let unit = instrument else { return }
        busy = true
        midiStatus = "Rendering"
        DispatchQueue.global(qos: .userInitiated).async {
            let result = Self.renderMIDITest(unit)
            DispatchQueue.main.async {
                midiStatus = result
                busy = false
            }
        }
    }

    private static func renderMIDITest(_ unit: AVAudioUnit) -> String {
        let engine = AVAudioEngine()
        guard let format = AVAudioFormat(standardFormatWithSampleRate: 44100, channels: 2),
              let buffer = AVAudioPCMBuffer(pcmFormat: format, frameCapacity: 512) else {
            return "FAIL format"
        }
        engine.attach(unit)
        engine.connect(unit, to: engine.mainMixerNode, format: format)
        defer { engine.stop(); engine.disableManualRenderingMode(); engine.detach(unit) }
        do {
            try engine.enableManualRenderingMode(.offline, format: format, maximumFrameCount: 512)
            try engine.start()
            guard let midi = unit.auAudioUnit.scheduleMIDIEventBlock else {
                return "FAIL MIDI schedule block"
            }
            func send(_ bytes: [UInt8]) {
                bytes.withUnsafeBufferPointer {
                    midi(AUEventSampleTimeImmediate, 0, $0.count, $0.baseAddress!)
                }
            }
            func energy() throws -> Double {
                let status = try engine.renderOffline(512, to: buffer)
                guard status == .success, buffer.frameLength == 512,
                      let channels = buffer.floatChannelData else {
                    throw NSError(domain: "MiniLegendMIDI", code: 1)
                }
                var e = 0.0
                for c in 0..<2 {
                    for i in 0..<Int(buffer.frameLength) {
                        let x = channels[c][i]
                        guard x.isFinite else { throw NSError(domain: "MiniLegendMIDI", code: 2) }
                        e += Double(x) * Double(x)
                    }
                }
                return e
            }
            let baseline = try energy()
            guard baseline < 1e-8 else { return "FAIL initial silence: \(baseline)" }
            send([0x90, 48, 100])
            var noteEnergy = 0.0
            for _ in 0..<16 { noteEnergy += try energy() }
            guard noteEnergy > 0.001 else { return "FAIL note audio: \(noteEnergy)" }
            send([0x80, 48, 0])
            var tail = 0.0
            for i in 0..<350 {
                let e = try energy()
                if i >= 340 { tail += e }
            }
            guard tail < 0.001 else { return "FAIL note release: \(tail)" }
            send([0x90, 60, 100])
            var second = 0.0
            for _ in 0..<8 { second += try energy() }
            guard second > 0.001 else { return "FAIL second note" }
            send([0xB0, 123, 0])
            var panicTail = 0.0
            for i in 0..<350 {
                let e = try energy()
                if i >= 340 { panicTail += e }
            }
            guard panicTail < 0.001 else { return "FAIL all notes off: \(panicTail)" }
            return "PASS AUv3 MIDI audio"
        } catch {
            return "FAIL render: \(error.localizedDescription)"
        }
    }
}
