import SwiftUI
import AudioToolbox

// Original MiniLegend.cpp factory order: Init, three named presets,
// then the 11 families in order with the first three counts reduced by one.
// Keep IDs identical to the AU factory preset numbers.
enum PresetFamily: Int, CaseIterable, Identifiable {
    case all = -1, initial = 0, bass, lead, funk, progressive, synthwave
    case sequence, cinema, brass, pluck, pad, experimental

    var id: Int { rawValue }
    var title: String {
        switch self {
        case .all: return "Tous les sons"
        case .initial: return "Initialisation"
        case .bass: return "Basses analogiques"
        case .lead: return "Leads vintage"
        case .funk: return "Basses funk"
        case .progressive: return "Leads progressifs"
        case .synthwave: return "Synthwave"
        case .sequence: return "Séquences"
        case .cinema: return "Cinéma"
        case .brass: return "Cuivres"
        case .pluck: return "Sons pincés"
        case .pad: return "Nappes"
        case .experimental: return "Expérimental"
        }
    }

    static func forNumber(_ number: Int) -> PresetFamily? {
        guard (0..<201).contains(number) else { return nil }
        if number <= 3 { return PresetFamily(rawValue: number) }
        let counts = [39, 34, 19, 20, 15, 15, 15, 10, 10, 10, 10]
        var offset = 4
        for (index, count) in counts.enumerated() {
            if number < offset + count { return PresetFamily(rawValue: index + 1) }
            offset += count
        }
        return nil
    }
}

struct FactoryPresetBrowser: View {
    let audioUnit: AUAudioUnit
    @ObservedObject var comparison: PresetComparison
    @Environment(\.dismiss) private var dismiss
    @State private var family: PresetFamily = .all
    @State private var query = ""
    @FocusState private var searchFocused: Bool
    @State private var currentName = "Son personnalisé"
    @State private var selected: Int? = nil
    @State private var selectionStatus = ""
    @StateObject private var library = PresetLibrary()
    @State private var favoritesOnly = false
    @State private var showUsers = false
    @State private var showSave = false
    @State private var newName = ""
    @State private var baseNumber: Int? = nil
    @State private var deleteSound: UserSound? = nil
    private let amber = Color(red: 0.96, green: 0.69, blue: 0.31)
    private let panel = Color(red: 0.075, green: 0.082, blue: 0.095)

    private func switchComparison(_ slot: PresetComparison.Slot) {
        searchFocused = false
        guard let base = baseNumber,
              comparison.switchTo(slot, unit: audioUnit, base: base, name: currentName),
              let sound = comparison.current else {
            selectionStatus = "Comparaison indisponible"; return
        }
        baseNumber = sound.base
        currentName = sound.name
        selected = audioUnit.currentPreset?.number
        selectionStatus = "Mémoire \(slot.rawValue) chargée"
    }

    private var catalogue: [AUAudioUnitPreset] {
        (audioUnit.factoryPresets ?? []).sorted { $0.number < $1.number }
    }
    private var filtered: [AUAudioUnitPreset] {
        let term = query.trimmingCharacters(in: .whitespacesAndNewlines)
        return catalogue.filter { preset in
            let category = PresetFamily.forNumber(preset.number)
            guard family == .all || category == family else { return false }
            guard !favoritesOnly || library.favorites.contains(preset.number) else { return false }
            return term.isEmpty ||
                preset.name.range(of: term, options: [.caseInsensitive, .diacriticInsensitive]) != nil ||
                (category?.title.range(of: term, options: [.caseInsensitive, .diacriticInsensitive]) != nil)
        }
    }
    private var filteredUsers: [UserSound] {
        let term = query.trimmingCharacters(in: .whitespacesAndNewlines)
        return library.sounds.filter { term.isEmpty || $0.name.range(of: term, options: [.caseInsensitive, .diacriticInsensitive]) != nil }
    }
    var body: some View {
        NavigationStack {
            VStack(alignment: .leading, spacing: 12) {
                Text("LIBERTY MINI LEGEND").font(.headline).foregroundStyle(amber)
                HStack {
                    Text(library.storageStatus).font(.caption2).foregroundStyle(.secondary)
                    Spacer()
                    Button("Actualiser") { library.reload() }.font(.caption2)
                }
                Text(currentName)
                    .font(.subheadline)
                    .accessibilityIdentifier("browserCurrent")
                HStack(spacing: 8) {
                    ForEach(PresetComparison.Slot.allCases, id: \.self) { slot in
                        Button { switchComparison(slot) } label: {
                            Text(slot.rawValue)
                                .font(.headline)
                                .frame(width: 44, height: 44)
                                .contentShape(Rectangle())
                        }
                            .buttonStyle(.bordered)
                            .tint(comparison.active == slot ? amber : .gray)
                            .accessibilityIdentifier("compare_\(slot.rawValue)")
                            .accessibilityAddTraits(comparison.active == slot ? .isSelected : [])
                    }
                    Button(comparison.active == .a ? "A → B" : "B → A") {
                        if let base = baseNumber,
                           comparison.copyToOther(unit: audioUnit, base: base, name: currentName) {
                            selectionStatus = "Mémoire copiée"
                        } else { selectionStatus = "Copie indisponible" }
                    }.buttonStyle(.bordered)
                     .accessibilityIdentifier("compareCopy")
                    Spacer()
                    Text("Mémoire \(comparison.active.rawValue)")
                        .font(.caption).accessibilityIdentifier("compareActive")
                }.disabled(baseNumber == nil || audioUnit.renderResourcesAllocated)
                HStack {
                    TextField("Rechercher un son", text: $query)
                        .textFieldStyle(.roundedBorder)
                        .autocorrectionDisabled()
                        .focused($searchFocused)
                        .submitLabel(.done)
                        .onSubmit { searchFocused = false }
                        .accessibilityIdentifier("presetSearch")
                    if searchFocused {
                        Button("OK") { searchFocused = false }
                            .buttonStyle(.bordered)
                            .accessibilityIdentifier("finishPresetSearch")
                    }
                }
                HStack(spacing: 8) {
                    Button("Usine") { showUsers = false; favoritesOnly = false; family = .all }
                        .accessibilityIdentifier("factoryMode")
                    Button("Favoris") { showUsers = false; favoritesOnly = true; family = .all }
                        .accessibilityIdentifier("favoritesMode")
                    Button("Utilisateur") { showUsers = true; query = "" }
                        .accessibilityIdentifier("userMode")
                    Spacer()
                    Button("Sauver") { searchFocused = false; newName = ""; showSave = true }
                        .accessibilityIdentifier("saveUserSound")
                        .disabled(baseNumber == nil || audioUnit.renderResourcesAllocated || library.warning != nil)
                }.font(.caption).buttonStyle(.bordered)
                if let warning = library.warning { Text(warning).font(.caption).foregroundStyle(.orange) }
                if !showUsers {
                ScrollView(.horizontal, showsIndicators: false) {
                    HStack(spacing: 8) {
                        ForEach(PresetFamily.allCases) { category in
                            Button {
                                family = category
                            } label: {
                                Text(category.title)
                                    .font(.caption.weight(.semibold))
                                    .padding(.horizontal, 12).padding(.vertical, 11)
                                    .foregroundStyle(family == category ? Color.black : Color.white)
                                    .background(family == category ? amber : Color.gray.opacity(0.23),
                                                in: RoundedRectangle(cornerRadius: 8))
                            }
                            .buttonStyle(.plain)
                            .accessibilityIdentifier("presetFamily_\(category.rawValue)")
                            .accessibilityAddTraits(family == category ? .isSelected : [])
                        }
                    }
                }
                }
                Text(showUsers ? "\(filteredUsers.count) sons utilisateur" : "\(filtered.count) / \(catalogue.count) sons")
                    .font(.caption.monospacedDigit())
                    .foregroundStyle(.secondary)
                    .accessibilityIdentifier("presetCount")
                if !selectionStatus.isEmpty {
                    Text(selectionStatus).font(.caption)
                        .accessibilityIdentifier("presetSelectionStatus")
                }
                if showUsers {
                    ScrollView {
                        LazyVStack(spacing: 4) {
                            ForEach(filteredUsers) { sound in
                                HStack {
                                    Button {
                                        searchFocused = false
                                        if PresetLibrary.restore(sound, into: audioUnit) {
                                            currentName = sound.name
                                            baseNumber = sound.base
                                            selected = nil
                                            if comparison.switchTo(comparison.active, unit: audioUnit, base: sound.base, name: sound.name) {
                                                selectionStatus = "Son utilisateur chargé"
                                            } else { selectionStatus = "Échec de mémorisation" }
                                        } else { selectionStatus = "Échec de restauration du son" }
                                    } label: {
                                        Text(sound.name).frame(maxWidth: .infinity, minHeight: 52, alignment: .leading)
                                            .contentShape(Rectangle())
                                    }.buttonStyle(.plain)
                                    .accessibilityIdentifier("userPreset_\(sound.name)")
                                    Button { deleteSound = sound } label: {
                                        Image(systemName: "trash").frame(width: 44, height: 44)
                                    }.buttonStyle(.plain)
                                    .accessibilityLabel("Supprimer \(sound.name)")
                                }
                            }
                        }
                    }.frame(maxHeight: .infinity)
                } else if filtered.isEmpty {
                    Spacer()
                    Text("Aucun son trouvé").frame(maxWidth: .infinity)
                        .accessibilityIdentifier("presetEmpty")
                    Spacer()
                } else {
                    ScrollView {
                        LazyVStack(spacing: 4) {
                            ForEach(filtered, id: \.number) { preset in
                        HStack(spacing: 4) {
                        Button {
                            searchFocused = false
                            audioUnit.currentPreset = preset
                            // Display only the preset actually reported by the AU.
                            let applied = audioUnit.currentPreset
                            currentName = applied?.name ?? "Son personnalisé"
                            selected = applied?.number
                            if applied?.number == preset.number {
                                baseNumber = applied?.number
                                if let base = baseNumber,
                                   comparison.switchTo(comparison.active, unit: audioUnit, base: base, name: currentName) {
                                    selectionStatus = "Son chargé"
                                } else { selectionStatus = "Échec de mémorisation" }
                            } else {
                                selectionStatus = "Sélection différée — moteur audio actif"
                            }
                        } label: {
                            HStack {
                                Text(String(format: "%03d", preset.number))
                                    .font(.caption.monospacedDigit()).foregroundStyle(amber)
                                VStack(alignment: .leading) {
                                    Text(preset.name).font(.subheadline.weight(.medium))
                                    Text(PresetFamily.forNumber(preset.number)?.title ?? "")
                                        .font(.caption).foregroundStyle(.secondary)
                                }
                                Spacer()
                                if selected == preset.number {
                                    Image(systemName: "checkmark.circle.fill").foregroundStyle(amber)
                                }
                            }
                            .padding(.horizontal, 12)
                            .frame(maxWidth: .infinity, minHeight: 52, alignment: .leading)
                            .background(selected == preset.number ? amber.opacity(0.13) : Color.gray.opacity(0.12),
                                        in: RoundedRectangle(cornerRadius: 8))
                            .contentShape(Rectangle())
                        }
                        .buttonStyle(.plain)
                        .accessibilityIdentifier("factoryPreset_\(preset.number)")
                        .accessibilityAddTraits(selected == preset.number ? .isSelected : [])
                        Button {
                            _ = library.toggle(preset.number)
                        } label: {
                            Image(systemName: library.favorites.contains(preset.number) ? "star.fill" : "star")
                                .foregroundStyle(amber).frame(width: 44, height: 52).contentShape(Rectangle())
                        }.buttonStyle(.plain)
                        .accessibilityIdentifier("favoritePreset_\(preset.number)")
                        .accessibilityLabel(library.favorites.contains(preset.number) ? "Retirer des favoris" : "Ajouter aux favoris")
                        }
                            }
                        }
                    }.scrollDismissesKeyboard(.interactively)
                     .frame(maxHeight: .infinity)
                }
            }
            .padding()
            .background(panel)
            .preferredColorScheme(.dark)
            .navigationTitle("PRÉRÉGLAGES")
            .navigationBarTitleDisplayMode(.inline)
            .toolbar {
                ToolbarItem(placement: .cancellationAction) {
                    Button("Fermer") {
                        searchFocused = false
                        if let base = baseNumber, !audioUnit.renderResourcesAllocated,
                           !comparison.switchTo(comparison.active, unit: audioUnit, base: base, name: currentName) {
                            selectionStatus = "Échec de mémorisation"
                            return
                        }
                        dismiss()
                    }
                        .accessibilityIdentifier("closePresetBrowser")
                }
            }
            .alert("Enregistrer le son", isPresented: $showSave) {
                TextField("Nom du son", text: $newName).accessibilityIdentifier("userSoundName")
                Button("Enregistrer") {
                    if let base = baseNumber, !audioUnit.renderResourcesAllocated,
                       let sound = PresetLibrary.captureSound(audioUnit, name: newName.trimmingCharacters(in: .whitespacesAndNewlines)),
                       sound.base == base,
                       library.save(name: newName, base: base, parameters: sound.parameters, internalValues: sound.internalValues) {
                        // One consistent browser state after a successful save.
                        // Leave the factory/favorites filter, clear the search,
                        // and publish the confirmation after switching modes.
                        searchFocused = false
                        favoritesOnly = false
                        family = .all
                        query = ""
                        showUsers = true
                        selectionStatus = "Son utilisateur enregistré"
                    } else { selectionStatus = "Échec de sauvegarde" }
                }
                Button("Annuler", role: .cancel) {}
            }
            .confirmationDialog("Supprimer ce son ?", isPresented: Binding(
                get: { deleteSound != nil }, set: { if !$0 { deleteSound = nil } }),
                titleVisibility: .visible) {
                Button("Supprimer", role: .destructive) {
                    if let sound = deleteSound { _ = library.remove(sound.id) }
                    deleteSound = nil
                }
                Button("Annuler", role: .cancel) { deleteSound = nil }
            }
            .onAppear {
                library.reload()
                let applied = audioUnit.currentPreset
                selected = applied?.number
                // Reopen against actual AU values. A saved slot is only a
                // display/base fallback if it still matches the current AU.
                if let sound = comparison.current,
                   PresetLibrary.matches(sound, in: audioUnit) {
                    baseNumber = sound.base
                    currentName = sound.name
                } else {
                    baseNumber = applied?.number ?? (audioUnit.fullState?["MLBase"] as? Int)
                    currentName = applied?.name ?? "Son personnalisé"
                }
            }
            .interactiveDismissDisabled(true)
        }
    }
}
