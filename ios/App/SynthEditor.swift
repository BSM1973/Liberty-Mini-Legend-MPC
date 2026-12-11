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
    @State private var activeKnob: String? = nil
    private let hostRefresh = Timer.publish(every:0.25,on:.main,in:.common).autoconnect()
    private let amber = VintageTheme.amber
    private var params: [AUParameter] { unit.parameterTree?.allParameters ?? [] }
    private var groups: [String] {
        let names = Set(params.filter { SynthPage.page(for: $0.identifier) == page }.map { SynthPage.group($0.identifier) })
        let order = ["OSCILLATEURS","MIXEUR","FILTRE & CONTOUR","AMPLIFICATEUR","COMMANDES"]
        if page == .main { return order.filter { names.contains($0) } }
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
    private func refreshVisibleParameters() {
        guard running else { return }
        var next=values
        for p in params {
            let id=p.identifier
            guard id != activeKnob, SynthPage.page(for:id)==page,
                  section.isEmpty || SynthPage.group(id)==section else { continue }
            let actual=p.value
            if actual.isFinite, abs((next[id] ?? -1)-actual)>0.000001 { next[id]=actual }
        }
        if next != values { values=next }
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
            HStack { Text(options[index]).lineLimit(2); Spacer(minLength:2); Image(systemName:"chevron.down") }
                .font(.subheadline.weight(.medium)).frame(minHeight:44).padding(.horizontal,8)
                .background(Color.black.opacity(0.65)).cornerRadius(5)
                .overlay(RoundedRectangle(cornerRadius:5).stroke(Color(white:0.36),lineWidth:1))
        }.foregroundStyle(amber)
    }
    private func control(_ p: AUParameter) -> some View {
        let id = p.identifier
        let v = values[id] ?? p.value
        return VStack(alignment:.center,spacing:6) {
            Text(p.displayName).font(.caption.weight(.semibold)).foregroundStyle(VintageTheme.ivory)
                .multilineTextAlignment(.center).fixedSize(horizontal:false,vertical:true)
            if let options = labels(id) {
                choose(options,value:v) { write(p,$0) }
            } else if !p.flags.contains(.flag_CanRamp) {
                Button { write(p,v >= 0.5 ? 0:1) } label: {
                    HStack { VintageStatusLight(on:v >= 0.5); Text(v >= 0.5 ? "ACTIF":"INACTIF").font(.caption.bold()) }
                        .frame(maxWidth:.infinity,minHeight:44).background(Color.black.opacity(0.6)).cornerRadius(5)
                }.buttonStyle(.plain).foregroundStyle(v >= 0.5 ? amber:VintageTheme.ivory)
                 .accessibilityLabel(p.displayName).accessibilityValue(v >= 0.5 ? "Actif":"Inactif")
            } else {
                VintageKnob(name:p.displayName,value:Binding(get:{Double(values[id] ?? p.value)},set:{write(p,Float($0))}),editingChanged:{ editing in
                    if editing { activeKnob=id }
                    else if activeKnob==id { activeKnob=nil }
                },displayValue:{ normalized in
                    var value=AUValue(normalized)
                    return p.string(fromValue:&value)
                })
            }
        }.frame(maxWidth:.infinity,minHeight:112,alignment:.top).vintagePanel().accessibilityIdentifier("synthParam_\(id)")
    }
    private func internalControl(_ id: String) -> some View {
        let v = internalValues[id] ?? 0
        return VStack(alignment:.center,spacing:6) {
            Text(internalNames[id] ?? id).font(.caption.weight(.semibold)).foregroundStyle(VintageTheme.ivory)
                .multilineTextAlignment(.center).fixedSize(horizontal:false,vertical:true)
            if let options = internalChoices[id] {
                choose(options,value:v) { internalValues[id]=$0; dirtyInternal=true }
            } else if id.hasPrefix("arp") {
                Toggle("Actif",isOn:Binding(get:{(internalValues[id] ?? 0)>=0.5},set:{internalValues[id]=$0 ? 1:0;dirtyInternal=true})).font(.caption).tint(amber)
            } else {
                VintageKnob(name:internalNames[id] ?? id,value:Binding(get:{Double(internalValues[id] ?? 0)},set:{internalValues[id]=Float($0);dirtyInternal=true}),displayValue:{ normalized in
                    // These nonautomatable ranges are defined in the original
                    // MPC parameter registration, not in the host AU tree.
                    let range: (Double,Double,String)
                    switch id {
                    case "outputtrim": range=(-9,9,"dB")
                    case "tolerance1","tolerance2","tolerance3": range=(-20,20,"ct")
                    case "analogage": range=(0,100,"%")
                    case "heatdepth": range=(0,15,"ct")
                    case "wanderdepth": range=(0,5,"ct")
                    default: return String(format:"%.0f %%",normalized*100)
                    }
                    return String(format:"%.1f %@",range.0+(range.1-range.0)*normalized,range.2)
                })
            }
        }.frame(maxWidth:.infinity,minHeight:112,alignment:.top).vintagePanel()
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
            LazyVGrid(columns:[GridItem(.adaptive(minimum:102),spacing:5)],spacing:5) {
                ForEach(SynthPage.allCases,id:\.self) { p in
                    Button { page=p;section="";message="" } label: {
                        Text(p.rawValue).font(.caption.bold()).lineLimit(1).minimumScaleFactor(0.8)
                            .frame(maxWidth:.infinity,minHeight:44)
                            .foregroundStyle(page==p ? Color.black:VintageTheme.ivory)
                            .background(page==p ? amber:Color(white:0.17)).cornerRadius(4)
                    }.buttonStyle(.plain).accessibilityIdentifier("synthPage_\(p.rawValue)")
                     .accessibilityAddTraits(page==p ? .isSelected:[])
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
                VintageModuleTitle(name:g)
                LazyVGrid(columns:[GridItem(.adaptive(minimum:142),spacing:8)],spacing:8) {
                    ForEach(params.filter{SynthPage.page(for:$0.identifier)==page && SynthPage.group($0.identifier)==g},id:\.address) { p in control(p) }
                }
            }
            if page == .lab || page == .arp {
                let ids=internalValues.keys.filter{page == .arp ? $0.hasPrefix("arp"): !$0.hasPrefix("arp")}.sorted()
                if !ids.isEmpty {
                    VintageModuleTitle(name:"RÉGLAGES INTERNES")
                    if running { Text("Arrêter l’audio pour modifier ces réglages.").font(.caption).foregroundStyle(.secondary) }
                    LazyVGrid(columns:[GridItem(.adaptive(minimum:142),spacing:8)],spacing:8) {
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
        }.onAppear{refresh()}
         .onChange(of:revision){_ in refresh()}
         .onChange(of:page){_ in activeKnob=nil;refreshVisibleParameters()}
         .onChange(of:section){_ in activeKnob=nil;refreshVisibleParameters()}
         .onReceive(hostRefresh){_ in refreshVisibleParameters()}
    }
}
