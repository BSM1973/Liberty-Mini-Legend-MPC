import Foundation
import Combine

// Requested settings, not claims about the negotiated hardware format.
final class InstrumentPreferences: ObservableObject {
    static let rates = [44100,48000,88200,96000,176400,192000]
    static let buffers = [32,64,128,256,512,1024]
    private let defaults: UserDefaults
    private let key = "LibertyMiniLegend.Preferences.v1."
    @Published var rate: Int { didSet { defaults.set(rate,forKey:key+"rate") } }
    @Published var buffer: Int { didSet { defaults.set(buffer,forKey:key+"buffer") } }
    @Published var velocity: Int { didSet { defaults.set(velocity,forKey:key+"velocity") } }
    @Published var midiChannel: Int { didSet { defaults.set(midiChannel,forKey:key+"channel") } }
    @Published var autoKeyboard: Bool { didSet { defaults.set(autoKeyboard,forKey:key+"keyboard") } }
    init(defaults: UserDefaults = .standard) {
        self.defaults=defaults
        let r=defaults.integer(forKey:key+"rate")
        let b=defaults.integer(forKey:key+"buffer")
        let v=defaults.integer(forKey:key+"velocity")
        let c=defaults.integer(forKey:key+"channel")
        rate=Self.rates.contains(r) ? r:48000
        buffer=Self.buffers.contains(b) ? b:128
        velocity=(1...127).contains(v) ? v:100
        midiChannel=(0...16).contains(c) ? c:0
        autoKeyboard=defaults.object(forKey:key+"keyboard") as? Bool ?? true
    }
    func reset() {
        rate=48000;buffer=128;velocity=100;midiChannel=0;autoKeyboard=true
    }
}
