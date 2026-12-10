import SwiftUI
import AVFoundation
import AudioToolbox

// One containing-app host, using the same installed AUv3 as external DAWs.
// All control calls originate on the UI thread; the extension owns DSP.
final class StandaloneInstrument: ObservableObject {
    let unit: AVAudioUnit
    private var engine: AVAudioEngine?
    @Published private(set) var running = false
    @Published private(set) var status = "Audio arrêté"
    @Published private(set) var pressed: Set<Int> = []
    @Published var octave = 0
    @Published var hold = false {
        didSet { if !hold { releaseAll() } }
    }
    init(unit: AVAudioUnit) { self.unit = unit }

    func start() {
        guard !running, engine == nil else { return }
        let session = AVAudioSession.sharedInstance()
        let audio = AVAudioEngine()
        do {
            try session.setCategory(.playback, mode: .default, options: [])
            try session.setPreferredSampleRate(48000)
            try session.setPreferredIOBufferDuration(128.0 / 48000.0)
            try session.setActive(true)
            guard let format = AVAudioFormat(standardFormatWithSampleRate: session.sampleRate, channels: 2)
                else { throw NSError(domain: "MiniLegendStandalone", code: 1) }
            audio.attach(unit)
            audio.connect(unit, to: audio.mainMixerNode, format: format)
            audio.prepare()
            try audio.start()
            guard unit.auAudioUnit.scheduleMIDIEventBlock != nil else {
                throw NSError(domain: "MiniLegendStandalone", code: 2)
            }
            engine = audio
            running = true
            status = String(format: "%.0f Hz — buffer %.2f ms", session.sampleRate, session.ioBufferDuration * 1000)
        } catch {
            audio.stop()
            if audio.attachedNodes.contains(unit) { audio.detach(unit) }
            try? session.setActive(false, options: .notifyOthersOnDeactivation)
            status = "Erreur audio : \(error.localizedDescription)"
        }
    }

    private func send(_ bytes: [UInt8]) {
        guard running, let midi = unit.auAudioUnit.scheduleMIDIEventBlock else { return }
        bytes.withUnsafeBufferPointer {
            if let address = $0.baseAddress { midi(AUEventSampleTimeImmediate, 0, $0.count, address) }
        }
    }
    func press(_ note: Int) {
        guard running, (0...127).contains(note) else { return }
        if hold && pressed.contains(note) {
            send([0x80, UInt8(note), 0]); pressed.remove(note); return
        }
        guard !pressed.contains(note) else { return }
        pressed.insert(note)
        send([0x90, UInt8(note), 100])
    }
    func release(_ note: Int) {
        guard !hold, pressed.remove(note) != nil else { return }
        send([0x80, UInt8(note), 0])
    }
    func releaseAll() {
        for note in pressed { send([0x80, UInt8(note), 0]) }
        pressed.removeAll()
        send([0xB0, 123, 0])
    }
    func changeOctave(_ delta: Int) {
        releaseAll()
        octave = min(3, max(-3, octave + delta))
    }
    func pitch(_ normalized: Double) {
        let v = Int(((min(1, max(-1, normalized)) + 1) * 8191.5).rounded())
        send([0xE0, UInt8(v & 127), UInt8((v >> 7) & 127)])
    }
    func modulation(_ value: Double) {
        send([0xB0, 1, UInt8(min(127, max(0, Int(value * 127))))])
    }
    func stop() {
        releaseAll()
        pitch(0); modulation(0)
        engine?.stop()
        if let engine = engine, engine.attachedNodes.contains(unit) { engine.detach(unit) }
        engine = nil; running = false
        try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation)
        status = "Audio arrêté"
    }
}

struct StandaloneInstrumentView: View {
    @Environment(\.dismiss) private var dismiss
    @Environment(\.scenePhase) private var scenePhase
    @StateObject private var host: StandaloneInstrument
    @State private var pitchValue = 0.0
    @State private var modValue = 0.0
    @State private var parameterValues: [String: Float] = [:]
    @State private var presetNumber = 0
    private let amber = Color(red: 0.96, green: 0.69, blue: 0.31)
    init(unit: AVAudioUnit) {
        _host = StateObject(wrappedValue: StandaloneInstrument(unit: unit))
    }
    private var au: AUAudioUnit { host.unit.auAudioUnit }
    private let controls: [(String, String)] = [
        ("volume","VOLUME"), ("glide","GLIDE"), ("tune","TUNE"),
        ("v1","VCO 1"), ("v2","VCO 2"), ("v3","VCO 3"),
        ("cut","CUTOFF"), ("res","RÉSONANCE"), ("contour","CONTOUR"),
        ("aa","ATTACK"), ("ad","DECAY"), ("as","SUSTAIN")
    ]
    private func refresh() {
        for (id, _) in controls {
            if let p = au.parameterTree?.allParameters.first(where: { $0.identifier == id }) {
                parameterValues[id] = p.value
            }
        }
        presetNumber = au.currentPreset?.number ?? -1
    }
    private func select(_ preset: AUAudioUnitPreset) {
        au.currentPreset = preset
        // Live changes finish asynchronously inside the AU. Read the actual
        // state after a short delay, never claim that a request is applied.
        if host.running {
            DispatchQueue.main.asyncAfter(deadline: .now() + 0.15) { refresh() }
        } else { refresh() }
    }
    private func key(_ offset: Int, black: Bool) -> some View {
        let note = 60 + host.octave * 12 + offset
        return RoundedRectangle(cornerRadius: 4)
            .fill(host.pressed.contains(note) ? amber : black ? Color(white: 0.12) : Color(white: 0.93))
            .overlay(RoundedRectangle(cornerRadius: 4).stroke(Color.black.opacity(0.7), lineWidth: 1))
            .contentShape(Rectangle())
            .overlay(StandaloneKeyTouch(note: note, host: host))
            .accessibilityLabel("Note MIDI \(note)")
            .accessibilityIdentifier("standaloneKey_\(offset)")
    }
    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(spacing: 16) {
                    Text("LIBERTY MINI LEGEND").font(.title2.bold()).foregroundStyle(amber)
                    Text(host.status).font(.caption).accessibilityIdentifier("standaloneAudioStatus")
                    HStack {
                        Button(host.running ? "ARRÊTER AUDIO" : "DÉMARRER AUDIO") {
                            if host.running { host.stop() } else { host.start() }
                        }.buttonStyle(.borderedProminent).tint(amber).foregroundStyle(.black)
                         .accessibilityIdentifier("standaloneStart")
                        Button("PANIC") { host.releaseAll() }.buttonStyle(.bordered)
                         .accessibilityIdentifier("standalonePanic").disabled(!host.running)
                    }
                    Menu {
                        ForEach(au.factoryPresets ?? [], id: \.number) { preset in
                            Button(preset.name) { select(preset) }
                        }
                    } label: {
                        Text(au.factoryPresets?.first(where: { $0.number == presetNumber })?.name ?? "Son personnalisé")
                            .font(.headline).frame(maxWidth: .infinity).padding(10)
                            .background(Color(white: 0.15)).clipShape(RoundedRectangle(cornerRadius: 8))
                    }.accessibilityIdentifier("standalonePresets")
                    LazyVGrid(columns: [GridItem(.adaptive(minimum: 135))], spacing: 10) {
                        ForEach(controls, id: \.0) { item in
                            if let p = au.parameterTree?.allParameters.first(where: { $0.identifier == item.0 }) {
                                VStack(alignment: .leading, spacing: 4) {
                                    Text(item.1).font(.caption.bold()).foregroundStyle(amber)
                                    Slider(value: Binding(get: { Double(parameterValues[item.0] ?? p.value) },
                                                          set: { v in
                                        p.value = Float(v)
                                        parameterValues[item.0] = p.value
                                        presetNumber = -1
                                    }), in: 0...1).tint(amber)
                                }.padding(9).background(Color(white: 0.12)).clipShape(RoundedRectangle(cornerRadius: 7))
                            }
                        }
                    }
                    HStack {
                        Button("OCT −") { host.changeOctave(-1) }.buttonStyle(.bordered)
                        Text(String(format: "%+d", host.octave)).monospacedDigit()
                        Button("OCT +") { host.changeOctave(1) }.buttonStyle(.bordered)
                        Toggle("HOLD", isOn: $host.hold).toggleStyle(.switch).tint(amber)
                    }
                    HStack {
                        VStack {
                            Text("PITCH").font(.caption.bold())
                            Slider(value: $pitchValue, in: -1...1, onEditingChanged: { editing in
                                if !editing { pitchValue = 0; host.pitch(0) }
                            }).onChange(of: pitchValue) { host.pitch($0) }
                        }
                        VStack {
                            Text("MOD").font(.caption.bold())
                            Slider(value: $modValue, in: 0...1).onChange(of: modValue) { host.modulation($0) }
                        }
                    }.tint(amber)
                    GeometryReader { geo in
                        let w = geo.size.width / 8
                        ZStack(alignment: .topLeading) {
                            HStack(spacing: 0) {
                                ForEach([0,2,4,5,7,9,11,12], id: \.self) { key($0, black: false) }
                            }
                            ForEach(Array(zip([1,3,6,8,10],[1,2,4,5,6])), id: \.0) { pair in
                                key(pair.0, black: true)
                                    .frame(width: w * 0.61, height: 110)
                                    .offset(x: w * (CGFloat(pair.1) - 0.305))
                            }
                        }
                    }.frame(height: 180).disabled(!host.running)
                }.padding()
            }
            .background(Color(red: 0.10, green: 0.08, blue: 0.07))
            .preferredColorScheme(.dark)
            .navigationTitle("STANDALONE")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar { ToolbarItem(placement: .cancellationAction) {
                Button("Fermer") { host.stop(); dismiss() }.accessibilityIdentifier("closeStandalone")
            } }
            .onAppear { refresh() }
            .onDisappear { host.stop() }
            .onChange(of: scenePhase) { phase in if phase != .active { host.stop() } }
            .onReceive(NotificationCenter.default.publisher(for: AVAudioSession.interruptionNotification).receive(on: RunLoop.main)) { _ in
                if host.running { host.stop() }
            }
        }
    }
}

private struct StandaloneKeyTouch: View {
    let note: Int
    @ObservedObject var host: StandaloneInstrument
    @State private var down = false
    var body: some View {
        Rectangle().fill(Color.clear).contentShape(Rectangle())
            .gesture(DragGesture(minimumDistance: 0)
                .onChanged { _ in if !down { down = true; host.press(note) } }
                .onEnded { _ in down = false; host.release(note) })
            .onDisappear { if down { host.release(note); down = false } }
    }
}
