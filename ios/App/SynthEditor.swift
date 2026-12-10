import SwiftUI
import AudioToolbox

enum SynthPage: String, CaseIterable {
    case main = "PRINCIPAL", lab = "LABO", modulation = "MODULATION", arp = "ARPÉGIATEUR", effects = "EFFETS"
    static func page(for id: String) -> SynthPage {
        if id.hasPrefix("lfo") || id.hasPrefix("env") || id.hasPrefix("matrix") { return .modulation }
        if id.hasPrefix("arp") { return .arp }
        if ["fx","chorus","echo","phaser","flanger","satfx","eqfx","cofx","lifx"].contains(where: { id.hasPrefix($0) }) { return .effects }
        if ["drift","drive","vcadrive","bend"].contains(id) { return .lab }
        return .main
    }
    static func group(_ id: String) -> String {
        switch page(for: id) {
        case .main:
            if ["r1","w1","r2","w2","t2","r3","w3","t3","track3"].contains(id) { return "OSCILLATEURS" }
            if ["v1","v2","v3","noise","feedback","noisetype","on1","on2","on3","onnoise","onfeedback"].contains(id) { return "MIXEUR" }
            if ["cut","res","contour","fa","fd","fs","tracking","filtermod"].contains(id) { return "FILTRE & CONTOUR" }
            if ["aa","ad","as","decayon","volume"].contains(id) { return "AMPLIFICATEUR" }
            return "COMMANDES"
        case .lab: return "CARACTÈRE ANALOGIQUE"
        case .modulation:
            let prefix = id.hasPrefix("lfo") ? "lfo" : id.hasPrefix("env") ? "env" : "matrix"
            let digits = id.dropFirst(prefix.count).prefix(while: { $0.isNumber })
            return prefix.uppercased() + " " + String(digits)
        case .arp:
            if id.hasPrefix("arpstep") {
                return "PAS " + String(id.dropFirst(7).prefix(while: { $0.isNumber }))
            }
            if id.hasPrefix("arphold"), id.count > 7 { return "PAS " + String(id.dropFirst(7)) }
            return "TRANSPORT & MOTIFS"
        case .effects:
            return [("chorus","CHORUS"),("echo","ÉCHO BANDE"),("phaser","PHASER"),("flanger","FLANGER"),("satfx","SATURATION"),("eqfx","ÉGALISEUR"),("cofx","COMPRESSEUR"),("lifx","LIMITEUR")].first(where: { id.hasPrefix($0.0) })?.1 ?? "ROUTAGE"
        }
    }
}

struct SynthEditor: View {
    let unit: AUAudioUnit
    let running: Bool
    let revision: Int
    var edited: () -> Void
    @State private var page: SynthPage = .main
    @State private var values: [String: Float] = [:]
    @State private var internalValues: [String: Float] = [:]
    @State private var dirtyInternal = false
    @State private var message = ""
    @State private var section = ""
    private let amber = Color(red: 0.96, green: 0.69, blue: 0.31)
    private var params: [AUParameter] { unit.parameterTree?.allParameters ?? [] }
    private var groups: [String] {
        let names = Set(params.filter { SynthPage.page(for: $0.identifier) == page }.map { SynthPage.group($0.identifier) })
        return names.sorted { $0.localizedStandardCompare($1) == .orderedAscending }
    }
    private let choices: [String: [String]] = [
        "r1":["LO","32’","16’","8’","4’","2’"], "r2":["LO","32’","16’","8’","4’","2’"], "r3":["LO","32’","16’","8’","4’","2’"],
        "w1":["Triangle","Tri / Scie","Scie","Carré","Impulsion large","Impulsion étroite"],
        "w2":["Triangle","Tri / Scie","Scie","Carré","Impulsion large","Impulsion étroite"],
        "w3":["Triangle","Tri / Scie","Scie","Carré","Impulsion large","Impulsion étroite"],
        "priority":["Grave","Aiguë","Dernière"], "noisetype":["Blanc","Rose"],
        "arpmode":["Montant","Descendant","Alterné","Aléatoire","Ordre joué"],
        "arpdiv":["1/1","1/2","1/4","1/8","1/16","1/8 T","1/8 P"],
        "arpcategory":["Personnalisé","Classique","Funk","Acid","Disco","Jazz","Séquences","Basses","Ciné","Progressif","Expérimental"],
        "arpvariation":(1...10).map { String(format:"%02d",$0) },
        "fxorder":["Console","Mod. puis écho","Inverse"], "phaserstages":["2","4","6","8"],
        "echosync":["Libre","1/1","1/2","1/4","1/8","1/16","1/8 T","1/8 P"]
    ]
    private let internalChoices: [String: [String]] = [
        "vcoengine":["Historique","Précision"], "vcobehaviour":["Classique","Stable","Thermique"], "vcocharacter":["Neutre","Vintage"],
        "filterengine":["Historique","Ladder"], "laddercomp":["Non","Partielle"], "laddersat":["Linéaire","Analogique"],
        "mixerengine":["Historique","Vintage"], "mixercalibration":["Original","Calibré"], "feedbackengine":["Historique","Analogique"],
        "noiseengine":["Historique","Précision"], "contourengine":["Historique","Analogique"], "contourcurve":["Standard","Vintage"],
        "vcaengine":["Historique","Analogique"], "noteengine":["Historique","Précis"], "circuitprofile":["Équilibré","Chaud","Usé"]
    ]
    private let internalNames: [String:String] = [
        "vcoengine":"Moteur VCO","vcobehaviour":"Comportement VCO","vcocharacter":"Caractère VCO","filterengine":"Moteur filtre",
        "laddercomp":"Compensation des graves","laddersat":"Saturation Ladder","mixerengine":"Moteur mixage","mixercalibration":"Calibration mixeur",
        "feedbackengine":"Circuit retour","noiseengine":"Moteur bruit","contourengine":"Moteur contours","contourcurve":"Courbes contours",
        "vcaengine":"Moteur VCA","noteengine":"Mode de jeu","outputtrim":"Gain sortie","tolerance1":"Tolérance OSC 1","tolerance2":"Tolérance OSC 2",
        "tolerance3":"Tolérance OSC 3","analogage":"Âge analogique","circuitprofile":"Profil circuit","heatdepth":"Dérive thermique","wanderdepth":"Instabilité lente",
        "arprandomrepeatable":"Aléatoire fixe","arppreciseclock":"Horloge précise","arplinkedglide":"Liaison glissé","arpsyncpattern":"Motif synchro","arpchordhold":"Hold accord"
    ]
    private func labels(_ id: String) -> [String]? {
        if let options = choices[id] { return options }
        if id.hasPrefix("lfo") {
            if id.hasSuffix("shape") { return ["Sinus","Triangle","Scie","Scie inversée","Carré"] }
            if id.hasSuffix("div") { return ["1/1","1/2","1/4","1/8","1/16","1/8 T","1/8 P"] }
            if id.hasSuffix("dest") { return ["Hauteur","Coupure","Amplitude"] }
        }
        if id.hasPrefix("env") && id.hasSuffix("dest") { return ["Hauteur","Coupure","Amplitude"] }
        if id.hasPrefix("matrix") {
            if id.hasSuffix("src") { return (1...4).map { "LFO \($0)" } + (1...4).map { "ENV \($0)" } + ["Modulation","Vélocité","Pitch Bend","Pression"] }
            if id.hasSuffix("dst") { return ["Hauteur","Coupure","Amplitude","Résonance","Sat. mixeur"] }
        }
        if id == "arplen" { return (1...32).map(String.init) }
        if id == "arpoct" { return (1...4).map(String.init) }
        if id == "arproot" { return (0...128).map(String.init) }
        if id.hasPrefix("arpstep") && id.hasSuffix("pitch") { return (-24...24).map(String.init) }
        if id.hasPrefix("arpstep") && id.hasSuffix("vel") { return (1...127).map(String.init) }
        return nil
    }
    private func refresh() {
        values = Dictionary(uniqueKeysWithValues: params.map { ($0.identifier, $0.value) })
        internalValues = unit.fullState?["MLInternal"] as? [String: Float] ?? [:]
        dirtyInternal = false
    }
    private func write(_ p: AUParameter, _ value: Float) {
        p.value = value
        values[p.identifier] = p.value
        edited()
    }
    private func choose(_ options: [String], value: Float, change: @escaping (Float)->Void) -> some View {
        let n = max(1, options.count - 1)
        let index = min(n, max(0, Int((value * Float(n)).rounded())))
        return Menu {
            ForEach(options.indices, id: \.self) { i in Button(options[i]) { change(Float(i)/Float(n)) } }
        } label: {
            HStack { Text(options[index]); Spacer(); Image(systemName:"chevron.down") }.font(.caption).padding(7).background(Color.black.opacity(0.35)).cornerRadius(5)
        }.foregroundStyle(amber)
    }
    private func control(_ p: AUParameter) -> some View {
        let id = p.identifier
        let v = values[id] ?? p.value
        return VStack(alignment:.leading,spacing:6) {
            Text(p.displayName).font(.caption.bold()).foregroundStyle(amber)
            if let options = labels(id) {
                choose(options,value:v) { write(p,$0) }
            } else if !p.flags.contains(.flag_CanRamp) {
                Toggle("Actif",isOn:Binding(get:{(values[id] ?? p.value) >= 0.5},set:{write(p,$0 ? 1:0)})).font(.caption).tint(amber)
            } else {
                Slider(value:Binding(get:{Double(values[id] ?? p.value)},set:{write(p,Float($0))}),in:0...1).tint(amber)
                Text("\(Int(v*100)) % — normalisé").font(.caption2).monospacedDigit().foregroundStyle(.secondary)
            }
        }.padding(9).background(Color(white:0.13)).cornerRadius(7).accessibilityIdentifier("synthParam_\(id)")
    }
    private func internalControl(_ id: String) -> some View {
        let v = internalValues[id] ?? 0
        return VStack(alignment:.leading,spacing:6) {
            Text(internalNames[id] ?? id).font(.caption.bold()).foregroundStyle(amber)
            if let options = internalChoices[id] {
                choose(options,value:v) { internalValues[id]=$0; dirtyInternal=true }
            } else if id.hasPrefix("arp") {
                Toggle("Actif",isOn:Binding(get:{(internalValues[id] ?? 0)>=0.5},set:{internalValues[id]=$0 ? 1:0;dirtyInternal=true})).font(.caption).tint(amber)
            } else {
                Slider(value:Binding(get:{Double(internalValues[id] ?? 0)},set:{internalValues[id]=Float($0);dirtyInternal=true}),in:0...1).tint(amber)
                Text("\(Int(v*100)) % — normalisé").font(.caption2).foregroundStyle(.secondary)
            }
        }.padding(9).background(Color(white:0.13)).cornerRadius(7)
    }
    private func applyInternal() {
        guard !unit.renderResourcesAllocated, var state = unit.fullState else { message="Arrêter l’audio avant l’application";return }
        state["MLInternal"]=internalValues
        unit.fullState=state
        guard let actual=unit.fullState?["MLInternal"] as? [String:Float],
              actual.count==internalValues.count,
              internalValues.allSatisfy({abs((actual[$0.key] ?? -1)-$0.value)<0.00001}) else { message="Échec de restauration du LABO";return }
        refresh(); edited();message="Réglages appliqués"
    }
    var body: some View {
        VStack(alignment:.leading,spacing:10) {
            ScrollView(.horizontal,showsIndicators:false) {
                HStack {
                    ForEach(SynthPage.allCases,id:\.self) { p in
                        Button(p.rawValue) { page=p;section="";message="" }.font(.caption.bold()).buttonStyle(.bordered)
                            .tint(page==p ? amber:.gray).accessibilityIdentifier("synthPage_\(p.rawValue)")
                    }
                }
            }
            HStack {
                Text(page.rawValue).font(.headline).foregroundStyle(amber)
                Spacer()
                Button("Actualiser") { refresh() }.font(.caption).disabled(dirtyInternal)
            }
            if groups.count>1 {
                Menu(section.isEmpty ? "Tous les modules" : section) {
                    Button("Tous les modules") { section="" }
                    ForEach(groups,id:\.self) { g in Button(g) { section=g } }
                }.tint(amber)
            }
            ForEach(groups.filter{section.isEmpty || $0==section},id:\.self) { g in
                Text(g).font(.caption.bold()).foregroundStyle(amber)
                LazyVGrid(columns:[GridItem(.adaptive(minimum:135))],spacing:8) {
                    ForEach(params.filter{SynthPage.page(for:$0.identifier)==page && SynthPage.group($0.identifier)==g},id:\.address) { p in control(p) }
                }
            }
            if page == .lab || page == .arp {
                let ids=internalValues.keys.filter{page == .arp ? $0.hasPrefix("arp"): !$0.hasPrefix("arp")}.sorted()
                if !ids.isEmpty {
                    Text("RÉGLAGES INTERNES").font(.caption.bold()).foregroundStyle(amber)
                    if running { Text("Arrêter l’audio pour modifier ces réglages.").font(.caption).foregroundStyle(.secondary) }
                    LazyVGrid(columns:[GridItem(.adaptive(minimum:135))],spacing:8) {
                        ForEach(ids,id:\.self) { id in internalControl(id) }
                    }.disabled(running)
                    HStack {
                        Button("Appliquer") { applyInternal() }.buttonStyle(.borderedProminent).tint(amber).disabled(running || !dirtyInternal)
                        Button("Annuler") { refresh();message="" }.buttonStyle(.bordered).disabled(!dirtyInternal)
                        Text(message).font(.caption)
                    }
                }
            }
            Text("\(params.count) paramètres AUv3 • \(internalValues.count) réglages internes").font(.caption2).foregroundStyle(.secondary).accessibilityIdentifier("synthEditorCoverage")
        }.onAppear{refresh()}.onChange(of:revision){_ in refresh()}
    }
}
