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
    @Environment(\.dismiss) private var dismiss
    @State private var family: PresetFamily = .all
    @State private var query = ""
    @FocusState private var searchFocused: Bool
    @State private var currentName = "Son personnalisé"
    @State private var selected: Int? = nil
    @State private var selectionStatus = ""
    private let amber = Color(red: 0.96, green: 0.69, blue: 0.31)
    private let panel = Color(red: 0.075, green: 0.082, blue: 0.095)

    private var catalogue: [AUAudioUnitPreset] {
        (audioUnit.factoryPresets ?? []).sorted { $0.number < $1.number }
    }
    private var filtered: [AUAudioUnitPreset] {
        let term = query.trimmingCharacters(in: .whitespacesAndNewlines)
        return catalogue.filter { preset in
            let category = PresetFamily.forNumber(preset.number)
            guard family == .all || category == family else { return false }
            return term.isEmpty ||
                preset.name.range(of: term, options: [.caseInsensitive, .diacriticInsensitive]) != nil ||
                (category?.title.range(of: term, options: [.caseInsensitive, .diacriticInsensitive]) != nil)
        }
    }
    var body: some View {
        NavigationStack {
            VStack(alignment: .leading, spacing: 12) {
                Text("LIBERTY MINI LEGEND").font(.headline).foregroundStyle(amber)
                Text(currentName)
                    .font(.subheadline)
                    .accessibilityIdentifier("browserCurrent")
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
                Text("\(filtered.count) / \(catalogue.count) sons")
                    .font(.caption.monospacedDigit())
                    .foregroundStyle(.secondary)
                    .accessibilityIdentifier("presetCount")
                if !selectionStatus.isEmpty {
                    Text(selectionStatus).font(.caption)
                        .accessibilityIdentifier("presetSelectionStatus")
                }
                if filtered.isEmpty {
                    Spacer()
                    Text("Aucun son trouvé").frame(maxWidth: .infinity)
                        .accessibilityIdentifier("presetEmpty")
                    Spacer()
                } else {
                    ScrollView {
                        LazyVStack(spacing: 4) {
                            ForEach(filtered, id: \.number) { preset in
                        Button {
                            searchFocused = false
                            audioUnit.currentPreset = preset
                            // Display only the preset actually reported by the AU.
                            let applied = audioUnit.currentPreset
                            currentName = applied?.name ?? "Son personnalisé"
                            selected = applied?.number
                            if applied?.number == preset.number {
                                selectionStatus = "Son chargé"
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
                    Button("Fermer") { dismiss() }
                        .accessibilityIdentifier("closePresetBrowser")
                }
            }
            .onAppear {
                let applied = audioUnit.currentPreset
                selected = applied?.number
                currentName = applied?.name ?? "Son personnalisé"
            }
        }
    }
}
