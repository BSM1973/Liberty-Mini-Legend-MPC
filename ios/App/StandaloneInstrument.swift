import CoreMIDI
import SwiftUI
import AVFoundation
import AudioToolbox

// The standalone host can use the process-local engine, sharing the same
// Audio Unit implementation as the separately installed AUv3 extension.
final class StandaloneInstrument: ObservableObject {
    let unit: AVAudioUnit
    private var engine: AVAudioEngine?
    @Published private(set) var running = false
    @Published private(set) var actualRate = 0.0
    @Published private(set) var actualBuffer = 0
    @Published private(set) var actualDuration = 0.0
    var touchVelocity = 100
    @Published private(set) var status = "Audio arrêté"
    @Published private(set) var pressed: Set<Int> = []
    @Published var octave = 0
    @Published var hold = false {
        didSet { if !hold { releaseAll() } }
    }
    init(unit: AVAudioUnit) { self.unit = unit }

    func start(rate:Int = 48000,buffer:Int = 128) {
        guard !running, engine == nil else { return }
        let session = AVAudioSession.sharedInstance()
        let audio = AVAudioEngine()
        do {
            try session.setCategory(.playback, mode: .default, options: [])
            try session.setPreferredSampleRate(Double(rate))
            try session.setPreferredIOBufferDuration(Double(buffer) / Double(rate))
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
            actualRate = session.sampleRate
            actualDuration = session.ioBufferDuration
            actualBuffer = Int((actualRate*actualDuration).rounded())
            running = true
            status = String(format: "%.0f Hz — buffer %.2f ms", actualRate, actualDuration * 1000)
        } catch {
            audio.stop()
            if audio.attachedNodes.contains(unit) { audio.detach(unit) }
            try? session.setActive(false, options: .notifyOthersOnDeactivation)
            status = "Erreur audio : \(error.localizedDescription)"
        }
    }

    func send(_ bytes: [UInt8]) {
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
        send([0x90, UInt8(note), UInt8(min(127,max(1,touchVelocity)))])
    }
    func release(_ note: Int) {
        guard !hold, pressed.remove(note) != nil else { return }
        send([0x80, UInt8(note), 0])
    }
    func releaseAll() {
        for note in pressed { send([0x80, UInt8(note), 0]) }
        pressed.removeAll()
        for channel in UInt8(0)...15 { send([0xB0 | channel, 123, 0]) }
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
        actualRate=0;actualBuffer=0;actualDuration=0
        try? AVAudioSession.sharedInstance().setActive(false, options: .notifyOthersOnDeactivation)
        status = "Audio arrêté"
    }
}

struct StandaloneInstrumentView: View {
    @Environment(\.dismiss) private var dismiss
    @Environment(\.scenePhase) private var scenePhase
    @StateObject private var host: StandaloneInstrument
    @ObservedObject var comparison: PresetComparison
    @StateObject private var midi = ExternalMIDI()
    @State private var showBrowser = false
    @State private var showMIDI = false
    @State private var showSettings = false
    @StateObject private var preferences = InstrumentPreferences()
    @Environment(\.verticalSizeClass) private var verticalSizeClass
    @Environment(\.horizontalSizeClass) private var horizontalSizeClass
    @State private var keyboardVisible = false
    @State private var pitchValue = 0.0
    @State private var modValue = 0.0
    @State private var editorRevision = 0
    @State private var presetNumber = 0
    private let amber = VintageTheme.amber
    init(unit: AVAudioUnit, comparison: PresetComparison) {
        _host = StateObject(wrappedValue: StandaloneInstrument(unit: unit))
        self.comparison = comparison
    }
    private var au: AUAudioUnit { host.unit.auAudioUnit }
    private func refresh() {
        // Read the completed sound snapshot before refreshing editor controls.
        _ = au.fullState
        presetNumber = au.currentPreset?.number ?? -1
        editorRevision += 1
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
            .fill(host.pressed.contains(note) ? amber : black ? Color(white: 0.12) : VintageTheme.ivory)
            .overlay(RoundedRectangle(cornerRadius: 4).stroke(Color.black.opacity(0.7), lineWidth: 1))
            .contentShape(Rectangle())
            .overlay(StandaloneKeyTouch(note: note, host: host))
            .accessibilityLabel("Note MIDI \(note)")
            .accessibilityIdentifier("standaloneKey_\(offset)")
    }
    private var keyboardHeight: CGFloat {
        if verticalSizeClass == .compact { return 64 }
        return horizontalSizeClass == .regular ? 150:108
    }
    private var keyboardPanel: some View {
        VStack(spacing:6) {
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
                                    .frame(width: w * 0.61, height: keyboardHeight*0.62)
                                    .offset(x: w * (CGFloat(pair.1) - 0.305))
                            }
                        }
                    }.frame(height: keyboardHeight).disabled(!host.running)
        }.padding(8).background(Color(white:0.08))
         .overlay(alignment:.top) { Rectangle().fill(amber.opacity(0.65)).frame(height:1) }
    }
    var body: some View {
        NavigationStack {
            ScrollView {
                VStack(spacing: 16) {
                    VStack(spacing:5) {
                        Text("LIBERTY").font(.system(.caption,design:.monospaced).weight(.heavy)).tracking(4).foregroundStyle(amber)
                        Text("MINI LEGEND").font(.system(.title2,design:.serif).weight(.black)).foregroundStyle(VintageTheme.ivory)
                        Text("ANALOG SYNTHESIZER").font(.system(.caption2,design:.monospaced)).tracking(2).foregroundStyle(.secondary)
                        HStack { VintageStatusLight(on:host.running); Text(host.status).font(.caption).accessibilityIdentifier("standaloneAudioStatus") }
                    }.frame(maxWidth:.infinity).vintagePanel()
                    HStack {
                        Button(host.running ? "ARRÊTER AUDIO" : "DÉMARRER AUDIO") {
                            if host.running { host.stop() } else {
                                host.start(rate:preferences.rate,buffer:preferences.buffer)
                                keyboardVisible=host.running && preferences.autoKeyboard
                            }
                        }.buttonStyle(.borderedProminent).tint(amber).foregroundStyle(.black)
                         .accessibilityIdentifier("standaloneStart")
                        Button("PANIC") { host.releaseAll() }.buttonStyle(.bordered)
                         .accessibilityIdentifier("standalonePanic").disabled(!host.running)
                        Button { keyboardVisible.toggle() } label: {
                            Image(systemName:"pianokeys").frame(minWidth:32,minHeight:32)
                        }.buttonStyle(.bordered).accessibilityLabel("Clavier").accessibilityIdentifier("standaloneKeyboardToggle")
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
                    LazyVGrid(columns:[GridItem(.adaptive(minimum:100),spacing:5)],spacing:5) {
                        Button("PRÉRÉGLAGES") { showBrowser = true }
                            .buttonStyle(.bordered).disabled(host.running)
                            .accessibilityIdentifier("standaloneBrowser")
                        Button("MIDI IN") { showMIDI = true }
                            .buttonStyle(.bordered).accessibilityIdentifier("standaloneMIDI")
                        Button("RÉGLAGES") { showSettings = true }
                            .buttonStyle(.bordered).accessibilityIdentifier("standaloneSettings")
                    }.font(.caption.bold())
                    if host.running { Text("Arrêter l’audio pour accéder aux mémoires A/B et aux sons utilisateur.").font(.caption2).foregroundStyle(.secondary) }
                    SynthEditor(unit: au, running: host.running, revision: editorRevision) { presetNumber = -1 }

                }.padding(.vertical,10).padding(.horizontal,12)
            }
            .padding(.horizontal,5)
            .background(VintageTheme.wood)
            .safeAreaInset(edge:.bottom,spacing:0) {
                if keyboardVisible { keyboardPanel }
            }
            .background(Color(red:0.10,green:0.08,blue:0.07))
            .preferredColorScheme(.dark)
            .navigationTitle("STANDALONE")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar { ToolbarItem(placement: .cancellationAction) {
                Button("Fermer") { midi.stop();host.stop(); dismiss() }.accessibilityIdentifier("closeStandalone")
            } }
            .sheet(isPresented:$showSettings) {
                InstrumentSettingsView(preferences:preferences,running:host.running,actualRate:host.actualRate,actualBuffer:host.actualBuffer,actualDuration:host.actualDuration)
            }
            .sheet(isPresented: $showMIDI) {
                NavigationStack {
                    Form {
                        Toggle("Entrée MIDI",isOn:Binding(get:{midi.enabled},set:{ if $0 { midi.start() } else { midi.stop() } }))
                            .accessibilityIdentifier("midiInputEnabled")
                        Text(midi.status).accessibilityIdentifier("externalMIDIStatus")
                        Picker("Source",selection:$midi.source) {
                            Text("Toutes").tag(MIDIEndpointRef(0))
                            ForEach(midi.sources) { s in Text(s.name).tag(s.id) }
                        }
                        Picker("Canal",selection:$preferences.midiChannel) {
                            Text("OMNI").tag(0)
                            ForEach(1...16,id:\.self) { ch in Text(String(ch)).tag(ch) }
                        }
                        Button("Actualiser les sources") { midi.refresh() }.disabled(!midi.enabled)
                        Button("PANIC") { host.releaseAll() }.disabled(!host.running)
                        Text("MIDI 1.0 • notes, vélocité, contrôleurs et Pitch Bend. L’audio doit être démarré pour jouer.").font(.caption)
                    }.navigationTitle("MIDI IN")
                     .toolbar { ToolbarItem(placement:.cancellationAction) { Button("Fermer") { showMIDI=false }.accessibilityIdentifier("closeMIDISettings") } }
                }.preferredColorScheme(.dark)
            }
            .fullScreenCover(isPresented:$showBrowser,onDismiss:{refresh()}) {
                FactoryPresetBrowser(audioUnit:au,comparison:comparison)
            }
            .onAppear {
                refresh()
                host.touchVelocity=preferences.velocity
                midi.channel=preferences.midiChannel
                midi.receive = { [weak host] bytes in host?.send(bytes) }
                midi.panic = { [weak host] in host?.releaseAll() }
            }
            .onChange(of:preferences.velocity) { host.touchVelocity=$0 }
            .onChange(of:preferences.midiChannel) { midi.channel=$0 }
            .onDisappear { if !showBrowser && !showSettings && !showMIDI { midi.stop();host.stop() } }
            .onChange(of: host.running) { active in if !active { keyboardVisible=false } }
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
