import Foundation
@main struct PreferencesTest {
    static func main() {
        let suite="LibertyMiniLegend.test.preferences."+UUID().uuidString
        let defaults=UserDefaults(suiteName:suite)!
        defer { defaults.removePersistentDomain(forName:suite) }
        let p=InstrumentPreferences(defaults:defaults)
        precondition(p.rate==48000 && p.buffer==128 && p.velocity==100 && p.midiChannel==0 && p.autoKeyboard)
        p.rate=96000;p.buffer=64;p.velocity=88;p.midiChannel=7;p.autoKeyboard=false
        let q=InstrumentPreferences(defaults:defaults)
        precondition(q.rate==96000 && q.buffer==64 && q.velocity==88 && q.midiChannel==7 && !q.autoKeyboard)
        q.reset()
        let r=InstrumentPreferences(defaults:defaults)
        precondition(r.rate==48000 && r.buffer==128 && r.velocity==100 && r.midiChannel==0 && r.autoKeyboard)
        defaults.set(123,forKey:"LibertyMiniLegend.Preferences.v1.rate")
        defaults.set(-1,forKey:"LibertyMiniLegend.Preferences.v1.buffer")
        defaults.set(999,forKey:"LibertyMiniLegend.Preferences.v1.velocity")
        defaults.set(17,forKey:"LibertyMiniLegend.Preferences.v1.channel")
        let bad=InstrumentPreferences(defaults:defaults)
        precondition(bad.rate==48000 && bad.buffer==128 && bad.velocity==100 && bad.midiChannel==0)
        print("PASS instrument preferences defaults persistence reset validation")
    }
}
