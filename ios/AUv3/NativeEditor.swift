import SwiftUI
import AudioToolbox
import UIKit

@objc(MLNativeEditor)
final class MLNativeEditor: NSObject {
    @objc(makeControllerWithUnit:)
    static func makeController(unit: AUAudioUnit) -> UIViewController {
        UIHostingController(rootView: NativeEditorView(unit:unit))
    }
}
private struct NativeEditorView: View {
    let unit: AUAudioUnit
    @State private var revision = 0
    @State private var selected = -1
    @State private var running = false
    @State private var showPresets = false
    @State private var showSettings = false
    @StateObject private var comparison = PresetComparison()
    // Observe host state only on the UI thread. No render callback accesses
    // SwiftUI. The AU mailbox remains the single parameter write path.
    private let tick = Timer.publish(every:0.5,on:.main,in:.common).autoconnect()
    private func refresh() {
        running = unit.renderResourcesAllocated
        selected = unit.currentPreset?.number ?? -1
        revision += 1
    }
    var body: some View {
        ScrollView {
            VStack(spacing:10) {
                HStack {
                    VStack(alignment:.leading,spacing:2) {
                        Text("LIBERTY").font(.caption.bold()).tracking(3).foregroundStyle(VintageTheme.amber)
                        Text("MINI LEGEND").font(.system(.title3,design:.serif).weight(.black)).foregroundStyle(VintageTheme.ivory)
                            .accessibilityIdentifier("nativeAUHeader")
                    }
                    Spacer()
                    VintageStatusLight(on:running)
                    Text("AUv3").font(.caption.monospaced()).foregroundStyle(VintageTheme.amber)
                }.vintagePanel()
                HStack {
                    Menu {
                        ForEach(unit.factoryPresets ?? [],id:\.number) { preset in
                            Button(preset.name) {
                                unit.currentPreset = preset
                                if !running { refresh() }
                                else { DispatchQueue.main.asyncAfter(deadline:.now()+0.2) { refresh() } }
                            }
                        }
                    } label: {
                        Text(unit.factoryPresets?.first(where:{$0.number == selected})?.name ?? "Son personnalisé")
                            .font(.subheadline.weight(.semibold)).lineLimit(2)
                            .frame(maxWidth:.infinity,minHeight:44)
                            .foregroundStyle(VintageTheme.amber)
                    }.accessibilityIdentifier("nativeAUPresets")
                    Button("PRÉRÉGLAGES") { showPresets=true }
                        .buttonStyle(.bordered).disabled(running)
                        .accessibilityIdentifier("nativeAUBrowser")
                }.vintagePanel()
                Button("RÉGLAGES AUv3") { showSettings=true }
                    .buttonStyle(.bordered).accessibilityIdentifier("nativeAUSettings")
                SynthEditor(unit:unit,running:running,revision:revision) { selected = -1 }
            }.padding(9)
        }.background(VintageTheme.wood)
         .preferredColorScheme(.dark)
         .onAppear { refresh() }
         .onReceive(tick) { _ in
             // Update resource state and preset changes from the DAW without
             // resetting the editor during every knob gesture.
             let actual = unit.currentPreset?.number ?? -1
             if running != unit.renderResourcesAllocated || selected != actual { refresh() }
         }
         .sheet(isPresented:$showSettings) {
             NavigationStack {
                 Form {
                     Section("AUDIO — HÔTE AUv3") {
                         LabeledContent("État",value:running ? "Ressources allouées":"À l’arrêt")
                         LabeledContent("Fréquence de sortie",value:String(format:"%.0f Hz",unit.outputBusses[0].format.sampleRate))
                         LabeledContent("Bloc maximal",value:"\(unit.maximumFramesToRender) échantillons")
                         Text("La fréquence et le buffer sont gérés par l’application hôte. Le bloc maximal n’est pas le buffer réel.").font(.caption)
                     }
                     Section("INSTRUMENT") {
                         LabeledContent("Presets",value:"\(unit.factoryPresets?.count ?? 0)")
                         LabeledContent("Paramètres AUv3",value:"\(unit.parameterTree?.allParameters.count ?? 0)")
                         Text("Le MIDI et le transport proviennent de l’hôte.").font(.caption)
                     }
                 }.navigationTitle("RÉGLAGES")
                  .toolbar { ToolbarItem(placement:.cancellationAction) { Button("Fermer") { showSettings=false } } }
             }.preferredColorScheme(.dark)
         }
         .sheet(isPresented:$showPresets,onDismiss:{refresh()}) {
             FactoryPresetBrowser(audioUnit:unit,comparison:comparison)
         }
    }
}
