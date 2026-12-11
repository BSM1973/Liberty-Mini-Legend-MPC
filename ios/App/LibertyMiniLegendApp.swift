import SwiftUI
import AVFoundation
import AudioToolbox
import UIKit
import CoreAudioKit

@main
struct LibertyMiniLegendApp: App {
    var body: some Scene { WindowGroup { RegistrationView() } }
}

struct RegistrationView: View {
    @State private var status = "Not tested"
    @State private var registrationToken = UUID()
    @State private var instrument: AVAudioUnit?
    @State private var busy = false
    @State private var midiStatus = "Not tested"
    @State private var automationStatus = "Not tested"
    @State private var presetStatus = "Not tested"
    @State private var showPresets = false
    @State private var showStandalone = false
    @State private var nativeEditor: UIViewController?
    @State private var showNativeEditor = false
    @State private var nativeEditorStatus = "Non testé"
    @State private var nativeToken = UUID()
    @State private var projectStatus = "Projet local" 
    @StateObject private var comparison = PresetComparison()
    @State private var initialLaunchHandled = false
    @State private var showDiagnostics = false
    private var localTestMode: Bool {
        ProcessInfo.processInfo.arguments.contains("-MLLocalEngineDiagnostics")
    }
    private var diagnosticMode: Bool {
        showDiagnostics || localTestMode || ProcessInfo.processInfo.arguments.contains("-MLDiagnostics")
    }
    // A private, process-local component ID keeps the external AUv3 identity
    // unshadowed, so discovery tests still exercise the installed extension.
    private static let localDescription = AudioComponentDescription(
        componentType: kAudioUnitType_MusicDevice, componentSubType: 0x4c4d6c53,
        componentManufacturer: 0x4c624d53, componentFlags: 0, componentFlagsMask: 0)
    private static let localRegistration: Bool = {
        guard let cls = NSClassFromString("MiniLegendAudioUnit") as? AUAudioUnit.Type else { return false }
        AUAudioUnit.registerSubclass(cls, as: localDescription,
            name: "Liberty Music Software: Mini Legend Standalone", version: 258)
        return true
    }()
    private var launchPanel: some View {
        VStack(spacing:18) {
            Spacer()
            Text("LIBERTY").font(.system(.caption,design:.monospaced).weight(.heavy)).tracking(5).foregroundStyle(VintageTheme.amber)
            Text("MINI LEGEND").font(.system(.largeTitle,design:.serif).weight(.black))
                .foregroundStyle(VintageTheme.ivory).minimumScaleFactor(0.6).lineLimit(1)
            Text("ANALOG SYNTHESIZER • AUv3").font(.caption.monospaced()).foregroundStyle(.secondary)
            if busy { ProgressView("Chargement du synthétiseur…").tint(VintageTheme.amber) }
            else if instrument == nil {
                if status.hasPrefix("FAIL") { Text(status).font(.caption).foregroundStyle(.secondary).multilineTextAlignment(.center) }
                Button("Charger le synthétiseur") { verify() }.buttonStyle(.borderedProminent).tint(VintageTheme.amber)
                    .accessibilityIdentifier("launchRetry")
            } else {
                Button("JOUER") { showStandalone=true }.buttonStyle(.borderedProminent).tint(VintageTheme.amber)
                    .accessibilityIdentifier("launchPlay")
                HStack {
                    Button("Sauver projet") {
                        if let unit=instrument, comparison.saveProject(unit:unit.auAudioUnit) { projectStatus="Projet enregistré" }
                        else { projectStatus="Échec de sauvegarde" }
                    }.buttonStyle(.bordered)
                    Button("Rouvrir projet") {
                        if let unit=instrument, comparison.restoreProject(unit:unit.auAudioUnit) {
                            projectStatus="Projet restauré";showStandalone=true
                        } else { projectStatus="Échec de restauration" }
                    }.buttonStyle(.bordered)
                }.font(.caption)
                Text(projectStatus).font(.caption)
            }
            Spacer()
            Button("Diagnostics") { showDiagnostics=true; instrument=nil; status="Non testé"; comparison.reset() }.font(.caption).buttonStyle(.bordered).disabled(busy)
        }.padding(24).frame(maxWidth:.infinity,maxHeight:.infinity).background(VintageTheme.metal).preferredColorScheme(.dark)
    }
    private var diagnosticsPanel: some View {
        VStack(spacing: 12) {
            Text("LIBERTY MINI LEGEND").font(.title2.bold())
            Text(localTestMode ? "Moteur autonome — diagnostic" : "iOS AUv3 — registration diagnostic")
            Text(status).accessibilityIdentifier("registrationStatus")
            Button("Verify Audio Unit") { verify() }
                .accessibilityIdentifier("verifyAudioUnit")
                .disabled(busy)
            Text(midiStatus).accessibilityIdentifier("midiStatus")
            Button("Verify MIDI Audio") { verifyMIDI() }
                .accessibilityIdentifier("verifyMIDI")
                .disabled(busy || instrument == nil)
            Text(automationStatus).accessibilityIdentifier("automationStatus")
            Button("Verify Automation") { verifyAutomation() }
                .accessibilityIdentifier("verifyAutomation")
                .disabled(busy || instrument == nil)
            Text(presetStatus).accessibilityIdentifier("presetStatus")
            Button("Verify Factory Presets") { verifyPresets() }
                .accessibilityIdentifier("verifyPresets")
                .disabled(busy || instrument == nil)
            HStack {
                Button("PRÉRÉGLAGES — 201 sons") { showPresets = true }
                    .accessibilityIdentifier("openPresetBrowser")
                Button("JOUER") { showStandalone = true }
                    .accessibilityIdentifier("openStandalone")
            }.font(.subheadline).disabled(busy || instrument == nil)
            HStack {
                Button("Sauver projet") {
                    if let unit = instrument, comparison.saveProject(unit: unit.auAudioUnit) {
                        projectStatus = "Projet enregistré"
                    } else { projectStatus = "Échec de sauvegarde" }
                }.accessibilityIdentifier("saveLocalProject")
                Button("Rouvrir projet") {
                    if let unit = instrument, comparison.restoreProject(unit: unit.auAudioUnit) {
                        projectStatus = "Projet restauré"
                    } else { projectStatus = "Échec de restauration" }
                }.accessibilityIdentifier("restoreLocalProject")
            }.font(.caption).buttonStyle(.bordered)
             .disabled(busy || instrument == nil)
            Text(projectStatus).font(.caption).accessibilityIdentifier("projectStatus")
            HStack {
                Button("INTERFACE AUv3") { requestNativeEditor() }
                    .accessibilityIdentifier("requestNativeEditor").disabled(busy || instrument == nil)
                Text(nativeEditorStatus).font(.caption).accessibilityIdentifier("nativeEditorStatus")
            }
            if showDiagnostics {
                Button("Retour à l’instrument") { showDiagnostics=false; verify() }
                    .buttonStyle(.bordered).disabled(busy)
            }
        }.padding()
    }
    var body: some View {
        Group {
            if diagnosticMode { diagnosticsPanel }
            else { launchPanel }
        }
        .onAppear {
            guard !initialLaunchHandled else { return }
            initialLaunchHandled=true
            if !diagnosticMode { verify() }
        }
        .fullScreenCover(isPresented: $showPresets) {
            if let unit = instrument { FactoryPresetBrowser(audioUnit: unit.auAudioUnit, comparison: comparison) }
        }
        .fullScreenCover(isPresented: $showStandalone) {
            if let unit = instrument { StandaloneInstrumentView(unit: unit, comparison: comparison) }
        }
        .fullScreenCover(isPresented:$showNativeEditor,onDismiss:{nativeEditor=nil}) {
            VStack(spacing:0) {
                HStack {
                    Text("INTERFACE NATIVE AUv3").font(.caption.bold())
                    Spacer()
                    Button("Fermer") { showNativeEditor=false }.accessibilityIdentifier("closeNativeEditor")
                }.padding()
                if let controller = nativeEditor { RemoteAUView(controller:controller) }
            }
        }
    }
    private func requestNativeEditor() {
        guard let unit = instrument else { return }
        busy = true
        nativeEditorStatus = "Chargement"
        let token = UUID()
        nativeToken = token
        DispatchQueue.main.asyncAfter(deadline:.now()+20) {
            guard nativeToken == token, busy else { return }
            nativeToken = UUID(); busy = false
            nativeEditorStatus = "FAIL native editor timeout"
        }
        unit.auAudioUnit.requestViewController { controller in
            DispatchQueue.main.async {
                guard nativeToken == token, busy else { return }
                nativeToken = UUID(); busy = false
                guard let controller = controller else {
                    nativeEditorStatus = "FAIL native editor unavailable"; return
                }
                nativeEditor = controller
                nativeEditorStatus = "PASS native AUv3 editor"
                showNativeEditor = true
            }
        }
    }
    private func verify() {
        busy = true
        status = "Searching"
        instrument = nil
        registrationAttempt(1, local: !diagnosticMode || localTestMode)
    }

    // Some simulator launches have failed to deliver the asynchronous AU
    // completion. Do not treat a timeout as a successful registration.
    // One bounded retry uses the same out-of-process component and checks.
    private func registrationAttempt(_ attempt: Int, local: Bool) {
        let token = UUID()
        registrationToken = token
        let desc = local ? Self.localDescription : AudioComponentDescription(componentType: kAudioUnitType_MusicDevice,
            componentSubType: 0x4c4d6c67, componentManufacturer: 0x4c624d53,
            componentFlags: 0, componentFlagsMask: 0)
        if local && !Self.localRegistration {
            status = "FAIL moteur autonome non lié"; busy = false; return
        }
        DispatchQueue.main.asyncAfter(deadline: .now() + 18) {
            guard busy, registrationToken == token else { return }
            NSLog("MiniLegend registration attempt %d timed out", attempt)
            if attempt == 1 {
                status = local ? "Relance du moteur autonome" : "Retrying AUv3"
                registrationAttempt(2, local: local)
            } else {
                registrationToken = UUID()
                status = "FAIL instantiate: no callback after two attempts"
                busy = false
            }
        }
        // Keep discovery and host property queries off the UI thread so the
        // deadline can fire even if a system IPC request stalls.
        DispatchQueue.global(qos: .userInitiated).async {
            if !local {
                let components = AVAudioUnitComponentManager.shared().components(matching: desc)
                guard components.count == 1 else {
                    DispatchQueue.main.async {
                        guard registrationToken == token, busy else { return }
                        registrationToken = UUID()
                        if attempt == 1 {
                            status = "Recherche AUv3…"
                            DispatchQueue.main.asyncAfter(deadline: .now() + 1) {
                                guard busy else { return }
                                registrationAttempt(2, local: false)
                            }
                        } else {
                            status = "FAIL discovery: \(components.count)"
                            busy = false
                        }
                    }
                    return
                }
            }
            // Local registration is resolved by AudioToolbox, not the extension
            // discovery cache. No request to load an iOS extension in-process.
            AVAudioUnit.instantiate(with: desc, options: local ? [] : [.loadOutOfProcess]) { unit, error in
                var failure: String?
                if let unit = unit, error == nil {
                    let au = unit.auAudioUnit
                    if au.inputBusses.count != 0 || au.outputBusses.count != 1 ||
                        au.outputBusses[0].format.channelCount != 2 ||
                        (au.parameterTree?.allParameters.count ?? 0) != 424 ||
                        (au.factoryPresets?.count ?? 0) != 201 {
                        failure = "FAIL buses or parameters"
                    }
                } else {
                    failure = "FAIL instantiate: \(error?.localizedDescription ?? "no unit")"
                }
                let result = failure
                DispatchQueue.main.async {
                    guard registrationToken == token, busy else {
                        NSLog("MiniLegend ignored stale registration completion")
                        return
                    }
                    registrationToken = UUID()
                    busy = false
                    if let result = result { status = result; return }
                    guard let unit = unit else { status = "FAIL missing unit"; return }
                    comparison.reset()
                    instrument = unit
                    status = local ? "PASS standalone engine" : "PASS AUv3 registration"
                    if !diagnosticMode { showStandalone=true }
                }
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
        defer { engine.stop(); engine.disableManualRenderingMode(); engine.detach(unit); if unit.auAudioUnit.renderResourcesAllocated { unit.auAudioUnit.deallocateRenderResources() } }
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

    private func verifyAutomation() {
        guard let unit = instrument else { return }
        busy = true
        automationStatus = "Rendering"
        DispatchQueue.global(qos: .userInitiated).async {
            let result = Self.renderAutomationTest(unit)
            DispatchQueue.main.async {
                automationStatus = result
                busy = false
            }
        }
    }

    private static func renderAutomationTest(_ unit: AVAudioUnit) -> String {
        let engine = AVAudioEngine()
        let au = unit.auAudioUnit
        guard let tree = au.parameterTree,
              let volume = tree.allParameters.first(where: { $0.identifier == "volume" }),
              let cutoff = tree.allParameters.first(where: { $0.identifier == "cut" }),
              let arp = tree.allParameters.first(where: { $0.identifier == "arpon" }),
              volume.flags.contains(.flag_CanRamp), cutoff.flags.contains(.flag_CanRamp),
              !arp.flags.contains(.flag_CanRamp) else { return "FAIL automation metadata" }
        guard let format = AVAudioFormat(standardFormatWithSampleRate: 44100, channels: 2),
              let buffer = AVAudioPCMBuffer(pcmFormat: format, frameCapacity: 512)
              else { return "FAIL automation format" }
        engine.attach(unit)
        engine.connect(unit, to: engine.mainMixerNode, format: format)
        defer { engine.stop(); engine.disableManualRenderingMode(); engine.detach(unit); if unit.auAudioUnit.renderResourcesAllocated { unit.auAudioUnit.deallocateRenderResources() } }
        do {
            try engine.enableManualRenderingMode(.offline, format: format, maximumFrameCount: 512)
            try engine.start()
            let schedule = au.scheduleParameterBlock
            guard let midi = au.scheduleMIDIEventBlock else { return "FAIL MIDI block" }
            func send(_ bytes: [UInt8]) {
                bytes.withUnsafeBufferPointer {
                    midi(AUEventSampleTimeImmediate, 0, $0.count, $0.baseAddress!)
                }
            }
            func set(_ parameter: AUParameter, _ value: AUValue, _ duration: AUAudioFrameCount = 0) {
                schedule(AUEventSampleTimeImmediate, duration, parameter.address, value)
            }
            func energy(_ blocks: Int) throws -> Double {
                var e = 0.0
                for _ in 0..<blocks {
                    guard try engine.renderOffline(512, to: buffer) == .success,
                          buffer.frameLength == 512, let channels = buffer.floatChannelData
                          else { throw NSError(domain: "MiniLegendAutomation", code: 1) }
                    for c in 0..<2 {
                        for i in 0..<Int(buffer.frameLength) {
                            let x = channels[c][i]
                            guard x.isFinite else { throw NSError(domain: "MiniLegendAutomation", code: 2) }
                            e += Double(x) * Double(x)
                        }
                    }
                }
                return e / Double(blocks)
            }
            set(arp, 0)
            set(volume, 1)
            set(cutoff, 0.85)
            send([0x90, 48, 100])
            _ = try energy(32)
            let high = try energy(8)
            guard high > 0.001 else { return "FAIL automation reference audio: \(high)" }
            // Long enough to span 16 host blocks; two simultaneous ramps.
            set(volume, 0, 8192)
            set(cutoff, 0.65, 4096)
            let early = try energy(4)
            let middle = try energy(8)
            let late = try energy(4)
            _ = try energy(8)
            let low = try energy(8)
            guard early > late * 2, middle > late, low < high * 0.04
                else { return "FAIL ramp response: \(high),\(early),\(middle),\(late),\(low)" }
            // A new immediate event must cancel an in-flight ramp.
            set(volume, 1, 8192)
            _ = try energy(2)
            set(volume, 0)
            _ = try energy(24)
            let cancelled = try energy(8)
            guard cancelled < high * 0.04 else { return "FAIL ramp cancellation: \(cancelled)" }
            set(volume, 1)
            _ = try energy(8)
            let restored = try energy(8)
            guard restored > low * 4, restored > 0.001
                else { return "FAIL immediate parameter: \(restored)" }
            // Manual parameter tree write must cancel a scheduled ramp.
            set(volume, 0, 16384)
            _ = try energy(4)
            volume.value = 1
            _ = try energy(40)
            let manual = try energy(8)
            guard manual > low * 4, manual > 0.001
                else { return "FAIL manual override: \(manual)" }
            send([0x80, 48, 0])
            _ = try energy(350)
            return "PASS AUv3 automation audio"
        } catch { return "FAIL automation render: \(error.localizedDescription)" }
    }

    private func verifyPresets() {
        guard let au = instrument?.auAudioUnit,
              let presets = au.factoryPresets, presets.count == 201,
              Set(presets.map { $0.name }).count == 201,
              Set(presets.map { $0.number }) == Set(0..<201),
              let params = au.parameterTree?.allParameters else {
            presetStatus = "FAIL factory catalogue"; return
        }
        var signatures = Set<[UInt32]>()
        for preset in presets {
            au.currentPreset = preset
            guard au.currentPreset?.number == preset.number else {
                presetStatus = "FAIL preset selection \(preset.number)"; return
            }
            let values = params.map { $0.value }
            guard values.allSatisfy({ $0.isFinite && $0 >= 0 && $0 <= 1 }),
                  signatures.insert(values.map { $0.bitPattern }).inserted else {
                presetStatus = "FAIL preset values \(preset.number) allocated=\(au.renderResourcesAllocated) unique=\(signatures.count)"; return
            }
        }
        au.currentPreset = presets[0]
        guard let unit = instrument else { return }
        busy = true
        presetStatus = "Testing live presets"
        DispatchQueue.global(qos: .userInitiated).async {
            let result = Self.renderLivePresetTest(unit)
            DispatchQueue.main.async {
                guard result == "PASS 201 AUv3 factory presets" else {
                    presetStatus = result; busy = false; return
                }
                presetStatus = "Testing native document recall"
                verifyDocumentRecall(unit)
            }
        }
    }

    private func verifyDocumentRecall(_ source: AVAudioUnit) {
        let au = source.auAudioUnit
        guard !au.renderResourcesAllocated, let presets = au.factoryPresets, presets.count == 201 else {
            presetStatus = "FAIL document source resources"; busy = false; return
        }
        au.currentPreset = presets[2]
        guard let a = au.fullState, var b = au.fullState, a["MLInternal"] != nil,
              var values = b["MLValues"] as? [String: Float],
              var internalValues = b["MLInternal"] as? [String: Float] else {
            presetStatus = "FAIL document capture"; busy = false; return
        }
        values["volume"] = 0.73
        internalValues["analogage"] = 0.42
        b["MLValues"] = values; b["MLInternal"] = internalValues
        var doc = b
        doc["MLDocumentVersion"] = 1
        doc["MLDocumentAB"] = ["active": "B", "A": a, "B": b]
        au.fullStateForDocument = doc
        guard let saved = au.fullStateForDocument,
              let data = try? PropertyListSerialization.data(fromPropertyList: saved, format: .binary, options: 0),
              let decoded = (try? PropertyListSerialization.propertyList(from: data, options: [], format: nil)) as? [String: Any] else {
            presetStatus = "FAIL document serialization"; busy = false; return
        }
        let desc = au.componentDescription
        AVAudioUnit.instantiate(with: desc, options: desc.componentSubType == Self.localDescription.componentSubType ? [] : [.loadOutOfProcess]) { fresh, error in
            DispatchQueue.main.async {
                defer { busy = false }
                guard let fresh = fresh, error == nil else {
                    presetStatus = "FAIL fresh document instance"; return
                }
                let target = fresh.auAudioUnit
                target.fullStateForDocument = decoded
                func matches(_ left: [String: Any]?, _ right: [String: Any]) -> Bool {
                    guard let left = left, left["MLBase"] as? Int == right["MLBase"] as? Int else { return false }
                    for key in ["MLValues", "MLInternal"] {
                        guard let l = left[key] as? [String: Float], let r = right[key] as? [String: Float],
                              l.count == r.count,
                              r.allSatisfy({ abs((l[$0.key] ?? -1) - $0.value) < 0.00001 }) else { return false }
                    }
                    return true
                }
                guard let actual = target.fullStateForDocument,
                      matches(actual, b),
                      let ab = actual["MLDocumentAB"] as? [String: Any],
                      ab["active"] as? String == "B",
                      matches(ab["A"] as? [String: Any], a),
                      matches(ab["B"] as? [String: Any], b),
                      target.fullState?["MLDocumentAB"] == nil else {
                    presetStatus = "FAIL native document A/B readback"; return
                }
                // A corrupted inactive slot must not partially restore the sound.
                var bad = decoded
                bad["MLDocumentAB"] = ["active": "B", "A": ["MLBase": -1], "B": b]
                target.fullStateForDocument = bad
                guard matches(target.fullState, b),
                      let after = target.fullStateForDocument?["MLDocumentAB"] as? [String: Any],
                      matches(after["A"] as? [String: Any], a) else {
                    presetStatus = "FAIL malformed document isolation"; return
                }
                target.fullState = a
                guard matches(target.fullState, a), matches(au.fullState, b) else {
                    presetStatus = "FAIL document instance isolation"; return
                }
                // Old host document dictionaries without A/B remain readable.
                target.fullStateForDocument = a
                guard matches(target.fullState, a), target.fullStateForDocument?["MLDocumentAB"] == nil else {
                    presetStatus = "FAIL legacy document recall"; return
                }
                presetStatus = "PASS 201 AUv3 factory presets"
            }
        }
    }

    private static func renderLivePresetTest(_ unit: AVAudioUnit) -> String {
        let engine = AVAudioEngine()
        let au = unit.auAudioUnit
        guard let presets = au.factoryPresets, presets.count == 201,
              let format = AVAudioFormat(standardFormatWithSampleRate: 44100, channels: 2),
              let buffer = AVAudioPCMBuffer(pcmFormat: format, frameCapacity: 128)
              else { return "FAIL live preset format" }
        engine.attach(unit)
        engine.connect(unit, to: engine.mainMixerNode, format: format)
        defer { engine.stop(); engine.disableManualRenderingMode(); engine.detach(unit); if unit.auAudioUnit.renderResourcesAllocated { unit.auAudioUnit.deallocateRenderResources() } }
        do {
            try engine.enableManualRenderingMode(.offline, format: format, maximumFrameCount: 128)
            try engine.start()
            guard let midi = au.scheduleMIDIEventBlock else { return "FAIL live preset MIDI" }
            func send(_ bytes: [UInt8]) {
                bytes.withUnsafeBufferPointer { midi(AUEventSampleTimeImmediate, 0, $0.count, $0.baseAddress!) }
            }
            func render(_ blocks: Int) throws -> Double {
                var energy = 0.0
                for _ in 0..<blocks {
                    guard try engine.renderOffline(128, to: buffer) == .success,
                          buffer.frameLength == 128, let channels = buffer.floatChannelData
                          else { throw NSError(domain: "LivePreset", code: 1) }
                    for c in 0..<2 { for i in 0..<128 {
                        let v = channels[c][i]
                        guard v.isFinite else { throw NSError(domain: "LivePreset", code: 2) }
                        energy += Double(v) * Double(v)
                    }}
                }
                return energy
            }
            send([0x90,48,100])
            guard try render(32) > 0.000001 else { return "FAIL initial live note" }
            au.currentPreset = presets[2]
            _ = try render(16)
            guard au.currentPreset?.number == 2, try render(32) > 0.000001
                else { return "FAIL live preset selection or held note" }
            au.currentPreset = presets[1]
            au.currentPreset = presets[3]
            _ = try render(16)
            guard au.currentPreset?.number == 3, try render(32) > 0.000001
                else { return "FAIL latest live request" }
            // Capture two real parameter snapshots, modify one exposed
            // value, then restore both while a MIDI note remains held.
            guard let stateA = au.fullState,
                  let valuesA = stateA["MLValues"] as? [String: Float],
                  let volume = au.parameterTree?.allParameters.first(where: { $0.identifier == "volume" }),
                  let original = valuesA["volume"] else { return "FAIL live snapshot capture" }
            var stateB = stateA
            var valuesB = valuesA
            let changed: Float = original > 0.5 ? 0.25 : 0.85
            valuesB["volume"] = changed
            stateB["MLValues"] = valuesB
            au.fullState = stateB
            _ = try render(24)
            guard let readB = au.fullState?["MLValues"] as? [String: Float],
                  abs(volume.value - changed) < 0.00001,
                  readB.count == valuesB.count,
                  valuesB.allSatisfy({ abs((readB[$0.key] ?? -1) - $0.value) < 0.00001 })
                else { return "FAIL live snapshot B readback: volume=\(volume.value), expected=\(changed), snapshot=\((au.fullState?["MLValues"] as? [String: Float])?["volume"] ?? -1)" }
            au.fullState = stateA
            _ = try render(24)
            guard let readA = au.fullState?["MLValues"] as? [String: Float],
                  abs(volume.value - original) < 0.00001,
                  readA.count == valuesA.count,
                  valuesA.allSatisfy({ abs((readA[$0.key] ?? -1) - $0.value) < 0.00001 }),
                  try render(16) > 0.000001 else { return "FAIL live snapshot A readback: volume=\(volume.value), expected=\(original), snapshot=\((au.fullState?["MLValues"] as? [String: Float])?["volume"] ?? -1)" }
            // Internal preferences are saved with the actual audio-block state.
            guard let internalA = stateA["MLInternal"] as? [String: Float],
                  let age = internalA["analogage"], internalA["vcoengine"] != nil,
                  internalA["outputtrim"] != nil else { return "FAIL internal state metadata" }
            var internalB = internalA
            internalB["analogage"] = age > 0.5 ? 0.25 : 0.75
            var extended = stateA
            extended["MLInternal"] = internalB
            au.fullState = extended
            _ = try render(24)
            guard let actual = au.fullState?["MLInternal"] as? [String: Float],
                  actual.count == internalB.count,
                  internalB.allSatisfy({ abs((actual[$0.key] ?? -1) - $0.value) < 0.00001 })
                else { return "FAIL internal state restore" }
            // Legacy v1 restores exposed values without resetting internal preferences.
            var legacy = stateA
            legacy["MLSnapshotVersion"] = 1
            legacy.removeValue(forKey: "MLInternal")
            au.fullState = legacy
            _ = try render(24)
            guard let legacyRead = au.fullState?["MLInternal"] as? [String: Float],
                  abs((legacyRead["analogage"] ?? -1) - (internalB["analogage"] ?? -2)) < 0.00001
                else { return "FAIL legacy internal compatibility" }
            au.fullState = stateA
            _ = try render(24)
            guard let restoredInternal = au.fullState?["MLInternal"] as? [String: Float],
                  internalA.allSatisfy({ abs((restoredInternal[$0.key] ?? -1) - $0.value) < 0.00001 })
                else { return "FAIL internal A restore" }
            // Malformed state must not change the current sound.
            var bad = stateB
            bad["MLValues"] = ["volume": 2.0]
            au.fullState = bad
            _ = try render(24)
            guard abs(volume.value - original) < 0.00001 else { return "FAIL invalid snapshot changed sound" }
            send([0x80,48,0])
            _ = try render(64)
            return "PASS 201 AUv3 factory presets"
        } catch { return "FAIL live preset render: \(error.localizedDescription)" }
    }
}

private struct RemoteAUView: UIViewControllerRepresentable {
    let controller: UIViewController
    func makeUIViewController(context:Context) -> UIViewController { controller }
    func updateUIViewController(_ uiViewController:UIViewController,context:Context) {}
}
