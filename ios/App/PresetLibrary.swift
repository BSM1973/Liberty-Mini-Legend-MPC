import Foundation
import Combine
import AudioToolbox

struct UserSound: Codable, Identifiable {
    let id: UUID
    let name: String
    let base: Int
    let parameters: [String: Float]
    var internalValues: [String: Float]? = nil
}

final class PresetLibrary: ObservableObject {
    private struct Storage: Codable {
        var version = 1
        var favorites: Set<Int> = []
        var sounds: [UserSound] = []
    }
    private let defaults: UserDefaults
    private let shared: SharedPresetStore?
    private let key = "LibertyMiniLegend.PresetLibrary.v1"
    @Published private var storage = Storage()
    @Published private(set) var warning: String?
    var storageStatus: String { shared == nil ? "Bibliothèque locale — partage indisponible":"Bibliothèque partagée" }
    var favorites: Set<Int> { storage.favorites }
    var sounds: [UserSound] { storage.sounds }

    init() {
        let args=ProcessInfo.processInfo.arguments
        if args.contains("-MLPresetLibraryTest") {
            defaults=UserDefaults(suiteName:"com.libertymusicsoftware.minilegend.testpresets")!
            shared=nil
            if args.contains("-MLResetTestLibrary") { defaults.removeObject(forKey:key) }
        } else {
            defaults = .standard
            shared=SharedPresetStore.appGroup()
        }
        if let shared=shared, !defaults.bool(forKey:key+".migrated"),
           let legacy=defaults.data(forKey:key) {
            do {
                let old=try Self.decode(legacy)
                let data=try shared.update { bytes in
                    var next=try Self.decode(bytes)
                    next.favorites.formUnion(old.favorites)
                    for sound in old.sounds {
                        if !next.sounds.contains(where:{$0.id==sound.id}) { next.sounds.append(sound) }
                    }
                    guard next.sounds.count<=1000 else { throw NSError(domain:"MiniLegendPresetLibrary",code:1) }
                    return try JSONEncoder().encode(next)
                }
                storage=try Self.decode(data)
                defaults.set(true,forKey:key+".migrated")
            } catch {
                warning="Migration indisponible — bibliothèque locale conservée"
                return
            }
        }
        reload()
    }
    private static func decode(_ data:Data?) throws -> Storage {
        guard let data=data else { return Storage() }
        let decoded=try JSONDecoder().decode(Storage.self,from:data)
        guard decoded.version==1, decoded.favorites.allSatisfy({(0..<201).contains($0)}),
              decoded.sounds.count<=1000, Set(decoded.sounds.map{$0.id}).count==decoded.sounds.count,
              decoded.sounds.allSatisfy({Self.valid($0)}) else {
            throw NSError(domain:"MiniLegendPresetLibrary",code:2)
        }
        return decoded
    }
    func reload() {
        // Migration failed: keep source bytes intact and do not write until
        // a new browser instance can retry migration.
        if warning == "Migration indisponible — bibliothèque locale conservée" { return }
        do {
            if let shared=shared { storage=try Self.decode(shared.read()) }
            else { storage=try Self.decode(defaults.data(forKey:key)) }
            warning=nil
        } catch { warning="Bibliothèque indisponible ou illisible — données conservées" }
    }
    static func valid(_ sound: UserSound) -> Bool {
        !sound.name.isEmpty && sound.name.count <= 80 && (0..<201).contains(sound.base)
            && !sound.parameters.isEmpty && sound.parameters.count <= 4096
            && sound.parameters.values.allSatisfy { $0.isFinite && $0 >= 0 && $0 <= 1 }
            && (sound.internalValues.map { !$0.isEmpty && $0.count <= 4096 && $0.values.allSatisfy { $0.isFinite && $0 >= 0 && $0 <= 1 } } ?? true)
    }
    private func mutate(_ transform:(inout Storage) throws -> Void) -> Bool {
        guard warning == nil else { return false }
        do {
            if let shared=shared {
                let data=try shared.update { bytes in
                    var next=try Self.decode(bytes)
                    try transform(&next)
                    return try JSONEncoder().encode(next)
                }
                storage=try Self.decode(data)
            } else {
                var next=try Self.decode(defaults.data(forKey:key))
                try transform(&next)
                defaults.set(try JSONEncoder().encode(next),forKey:key)
                storage=next
            }
            return true
        } catch { warning="Écriture indisponible — données conservées";return false }
    }
    @discardableResult func toggle(_ id: Int) -> Bool {
        guard (0..<201).contains(id) else { return false }
        return mutate { next in
            if next.favorites.contains(id) { next.favorites.remove(id) } else { next.favorites.insert(id) }
        }
    }
    @discardableResult func save(name: String, base: Int, parameters: [String: Float], internalValues: [String: Float]? = nil) -> Bool {
        let name=name.trimmingCharacters(in:.whitespacesAndNewlines)
        let sound=UserSound(id:UUID(),name:name,base:base,parameters:parameters,internalValues:internalValues)
        guard Self.valid(sound),storage.sounds.count<1000 else { return false }
        return mutate { next in
            guard next.sounds.count<1000 else { throw NSError(domain:"MiniLegendPresetLibrary",code:3) }
            next.sounds.append(sound)
        }
    }
    @discardableResult func remove(_ id: UUID) -> Bool {
        mutate { next in next.sounds.removeAll{$0.id==id} }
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
    static func captureSound(_ unit: AUAudioUnit, name: String) -> UserSound? {
        guard let state = unit.fullState,
              let version = state["MLSnapshotVersion"] as? Int, version == 2,
              let base = state["MLBase"] as? Int,
              let values = state["MLValues"] as? [String: Float],
              let internalValues = state["MLInternal"] as? [String: Float] else { return nil }
        let sound = UserSound(id: UUID(), name: name, base: base, parameters: values, internalValues: internalValues)
        return valid(sound) ? sound : nil
    }
    static func compatible(_ sound: UserSound, with unit: AUAudioUnit) -> Bool {
        guard valid(sound),
              unit.factoryPresets?.contains(where: { $0.number == sound.base }) == true,
              let params = unit.parameterTree?.allParameters,
              Set(params.map { $0.identifier }) == Set(sound.parameters.keys) else { return false }
        if let internalValues = sound.internalValues {
            guard let actual = unit.fullState?["MLInternal"] as? [String: Float],
                  Set(actual.keys) == Set(internalValues.keys) else { return false }
        }
        return true
    }
    static func matches(_ sound: UserSound, in unit: AUAudioUnit) -> Bool {
        guard let state = unit.fullState,
              state["MLBase"] as? Int == sound.base,
              let values = state["MLValues"] as? [String: Float],
              values.count == sound.parameters.count,
              sound.parameters.allSatisfy({ abs((values[$0.key] ?? -1) - $0.value) < 0.00001 }) else { return false }
        if let expected = sound.internalValues {
            guard let actual = state["MLInternal"] as? [String: Float],
                  actual.count == expected.count,
                  expected.allSatisfy({ abs((actual[$0.key] ?? -1) - $0.value) < 0.00001 }) else { return false }
        }
        return true
    }
    static func restore(_ sound: UserSound, into unit: AUAudioUnit) -> Bool {
        guard !unit.renderResourcesAllocated, compatible(sound, with: unit) else { return false }
        if let internalValues = sound.internalValues {
            guard var state = unit.fullState else { return false }
            state["MLSnapshotVersion"] = 2
            state["MLBase"] = sound.base
            state["MLValues"] = sound.parameters
            state["MLInternal"] = internalValues
            unit.fullState = state
            return matches(sound, in: unit)
        }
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
