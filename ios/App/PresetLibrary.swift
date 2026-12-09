import Foundation
import Combine
import AudioToolbox

struct UserSound: Codable, Identifiable {
    let id: UUID
    let name: String
    let base: Int
    let parameters: [String: Float]
}

final class PresetLibrary: ObservableObject {
    private struct Storage: Codable {
        var version = 1
        var favorites: Set<Int> = []
        var sounds: [UserSound] = []
    }
    private let defaults: UserDefaults
    private let key = "LibertyMiniLegend.PresetLibrary.v1"
    @Published private var storage = Storage()
    @Published private(set) var warning: String?
    var favorites: Set<Int> { storage.favorites }
    var sounds: [UserSound] { storage.sounds }

    init() {
        let args = ProcessInfo.processInfo.arguments
        // Isolated UI-test storage, never clears the normal app library.
        if args.contains("-MLPresetLibraryTest") {
            defaults = UserDefaults(suiteName: "com.libertymusicsoftware.minilegend.testpresets")!
            if args.contains("-MLResetTestLibrary") { defaults.removeObject(forKey: key) }
        } else { defaults = .standard }
        if let data = defaults.data(forKey: key) {
            do {
                let decoded = try JSONDecoder().decode(Storage.self, from: data)
                guard decoded.version == 1, decoded.favorites.allSatisfy({ (0..<201).contains($0) }),
                      Set(decoded.sounds.map { $0.id }).count == decoded.sounds.count,
                      decoded.sounds.allSatisfy({ Self.valid($0) }) else {
                    warning = "Bibliothèque incompatible — données conservées"; return
                }
                storage = decoded
            } catch { warning = "Bibliothèque illisible — données conservées" }
        }
    }

    private static func valid(_ sound: UserSound) -> Bool {
        !sound.name.isEmpty && sound.name.count <= 80 && (0..<201).contains(sound.base)
            && !sound.parameters.isEmpty && sound.parameters.count <= 4096
            && sound.parameters.values.allSatisfy { $0.isFinite && $0 >= 0 && $0 <= 1 }
    }
    private func commit(_ candidate: Storage) -> Bool {
        guard warning == nil else { return false }
        do {
            let data = try JSONEncoder().encode(candidate)
            defaults.set(data, forKey: key)
            storage = candidate
            return true
        } catch { return false }
    }
    @discardableResult func toggle(_ id: Int) -> Bool {
        guard (0..<201).contains(id) else { return false }
        var next = storage
        if next.favorites.contains(id) { next.favorites.remove(id) } else { next.favorites.insert(id) }
        return commit(next)
    }
    @discardableResult func save(name: String, base: Int, parameters: [String: Float]) -> Bool {
        let name = name.trimmingCharacters(in: .whitespacesAndNewlines)
        let sound = UserSound(id: UUID(), name: name, base: base, parameters: parameters)
        guard Self.valid(sound), storage.sounds.count < 1000 else { return false }
        var next = storage; next.sounds.append(sound)
        return commit(next)
    }
    @discardableResult func remove(_ id: UUID) -> Bool {
        var next = storage; next.sounds.removeAll { $0.id == id }
        return commit(next)
    }
    static func snapshot(_ unit: AUAudioUnit) -> [String: Float]? {
        guard let params = unit.parameterTree?.allParameters, !params.isEmpty else { return nil }
        var values: [String: Float] = [:]
        for p in params {
            guard values[p.identifier] == nil, p.value.isFinite, p.value >= 0, p.value <= 1 else { return nil }
            values[p.identifier] = p.value
        }
        return values
    }
    static func restore(_ sound: UserSound, into unit: AUAudioUnit) -> Bool {
        guard valid(sound), !unit.renderResourcesAllocated,
              let base = unit.factoryPresets?.first(where: { $0.number == sound.base }),
              let params = unit.parameterTree?.allParameters,
              Set(params.map { $0.identifier }) == Set(sound.parameters.keys) else { return false }
        unit.currentPreset = base
        guard unit.currentPreset?.number == sound.base else { return false }
        for p in params {
            if let value = sound.parameters[p.identifier], abs(p.value - value) > 0.000001 { p.value = value }
        }
        // Reads the actual AU parameter provider, not a local UI copy.
        return params.allSatisfy { abs($0.value - (sound.parameters[$0.identifier] ?? -1)) < 0.00001 }
    }
}
