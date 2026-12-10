import SwiftUI

struct InstrumentSettingsView: View {
    @Environment(\.dismiss) private var dismiss
    @ObservedObject var preferences: InstrumentPreferences
    let running: Bool
    let actualRate: Double
    let actualBuffer: Int
    let actualDuration: Double
    var body: some View {
        NavigationStack {
            Form {
                Section("AUDIO — MODE AUTONOME") {
                    Picker("Fréquence demandée",selection:$preferences.rate) {
                        ForEach(InstrumentPreferences.rates,id:\.self) { r in Text("\(r) Hz").tag(r) }
                    }.accessibilityIdentifier("audioRate").disabled(running)
                    Picker("Buffer demandé",selection:$preferences.buffer) {
                        ForEach(InstrumentPreferences.buffers,id:\.self) { b in Text("\(b) échantillons").tag(b) }
                    }.accessibilityIdentifier("audioBuffer").disabled(running)
                    Text(String(format:"Durée demandée : %.2f ms",Double(preferences.buffer)*1000/Double(preferences.rate))).font(.caption)
                    if running {
                        LabeledContent("Fréquence réelle",value:String(format:"%.0f Hz",actualRate))
                        LabeledContent("Buffer estimé",value:"\(actualBuffer) échantillons")
                        LabeledContent("Durée réelle",value:String(format:"%.2f ms",actualDuration*1000))
                        Text("Arrêtez l’audio avant de changer ces réglages.").font(.caption)
                    } else {
                        Text("Les réglages seront demandés au prochain démarrage. iOS et le périphérique audio déterminent les valeurs réelles.").font(.caption)
                    }
                }
                Section("MIDI & CLAVIER") {
                    Picker("Canal MIDI",selection:$preferences.midiChannel) {
                        Text("OMNI").tag(0)
                        ForEach(1...16,id:\.self) { c in Text(String(c)).tag(c) }
                    }.accessibilityIdentifier("settingsMIDIChannel")
                    Stepper("Vélocité tactile : \(preferences.velocity)",value:$preferences.velocity,in:1...127)
                        .accessibilityIdentifier("touchVelocity")
                    Toggle("Afficher le clavier au démarrage",isOn:$preferences.autoKeyboard)
                        .accessibilityIdentifier("autoKeyboard")
                }
                Section("PRÉFÉRENCES") {
                    Button("Rétablir les réglages par défaut") { preferences.reset() }.disabled(running)
                        .accessibilityIdentifier("resetSettings")
                    Text("Les réglages sont conservés entre les lancements. Les hôtes AUv3 gèrent leur propre fréquence et leur propre buffer.").font(.caption)
                }
            }.navigationTitle("RÉGLAGES")
             .toolbar { ToolbarItem(placement:.cancellationAction) { Button("Fermer") { dismiss() }.accessibilityIdentifier("closeInstrumentSettings") } }
        }.preferredColorScheme(.dark)
    }
}
