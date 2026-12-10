import Foundation
import Combine
import AudioToolbox

// Owned by one containing-app instrument instance, not shared globally.
// Version 2 captures exposed parameters and internal engine preferences.
final class PresetComparison: ObservableObject {
    enum Slot: String, CaseIterable { case a = "A", b = "B" }
    @Published private(set) var active: Slot = .a
    @Published private(set) var slots: [Slot: UserSound] = [:]
    var current: UserSound? { slots[active] }
    init() {
        let args = ProcessInfo.processInfo.arguments
        if args.contains("-MLProjectTest") && args.contains("-MLResetTestProject") {
            UserDefaults(suiteName: "com.libertymusicsoftware.minilegend.testproject")?.removeObject(forKey: "LibertyMiniLegend.LocalProject.v1")
        }
    }

    func reset() { slots = [:]; active = .a }

    func capture(_ unit: AUAudioUnit, base: Int, name: String) -> UserSound? {
        guard !unit.renderResourcesAllocated,
              let sound = PresetLibrary.captureSound(unit, name: name),
              sound.base == base else { return nil }
        return sound
    }

    // Save edits to the outgoing slot before switching. First visit to an
    // empty slot clones the outgoing sound; never discards an existing slot.
    func switchTo(_ target: Slot, unit: AUAudioUnit, base: Int, name: String) -> Bool {
        guard let outgoing = capture(unit, base: base, name: name) else { return false }
        if target == active { slots[active] = outgoing; return true }
        let incoming = slots[target] ?? outgoing
        guard PresetLibrary.restore(incoming, into: unit) else {
            _ = PresetLibrary.restore(outgoing, into: unit)
            return false
        }
        slots[active] = outgoing
        slots[target] = incoming
        active = target
        return true
    }

    // Copy current actual AU settings into the opposite memory, without
    // altering the audible/current instance or changing the active slot.
    func copyToOther(unit: AUAudioUnit, base: Int, name: String) -> Bool {
        guard let sound = capture(unit, base: base, name: name) else { return false }
        slots[active] = sound
        slots[active == .a ? .b : .a] = sound
        return true
    }

    struct Project: Codable {
        let version: Int
        let active: String
        let a: UserSound?
        let b: UserSound?
        let current: UserSound
    }

    private var projectDefaults: UserDefaults {
        if ProcessInfo.processInfo.arguments.contains("-MLProjectTest") {
            return UserDefaults(suiteName: "com.libertymusicsoftware.minilegend.testproject")!
        }
        return .standard
    }
    private var projectKey: String { "LibertyMiniLegend.LocalProject.v1" }

    func saveProject(unit: AUAudioUnit) -> Bool {
        guard !unit.renderResourcesAllocated else { return false }
        let name = unit.currentPreset?.name ?? current?.name ?? "Son personnalisé"
        guard let sound = PresetLibrary.captureSound(unit, name: name) else { return false }
        var next = slots
        next[active] = sound
        // Also publish both comparison memories via native host document API
        // when both slots exist. Local archive remains backward compatible.
        if let a = next[.a], let b = next[.b],
           let ai = a.internalValues, let bi = b.internalValues,
           var document = unit.fullStateForDocument {
            func state(_ s: UserSound, _ internalValues: [String: Float]) -> [String: Any] {
                ["MLSnapshotVersion": 2, "MLBase": s.base, "MLValues": s.parameters, "MLInternal": internalValues]
            }
            document["MLDocumentAB"] = ["active": active.rawValue, "A": state(a, ai), "B": state(b, bi)]
            unit.fullStateForDocument = document
            guard let actual = unit.fullStateForDocument?["MLDocumentAB"] as? [String: Any],
                  actual["active"] as? String == active.rawValue,
                  PresetLibrary.matches(sound, in: unit) else { return false }
        }
        let project = Project(version: 1, active: active.rawValue, a: next[.a], b: next[.b], current: sound)
        do {
            let encoder = PropertyListEncoder()
            encoder.outputFormat = .binary
            let data = try encoder.encode(project)
            projectDefaults.set(data, forKey: projectKey)
            slots = next
            return true
        } catch { return false }
    }

    func restoreProject(unit: AUAudioUnit) -> Bool {
        guard !unit.renderResourcesAllocated,
              let data = projectDefaults.data(forKey: projectKey),
              let project = try? PropertyListDecoder().decode(Project.self, from: data),
              project.version == 1, let slot = Slot(rawValue: project.active),
              let activeSound = slot == .a ? project.a : project.b,
              activeSound.id == project.current.id,
              [project.a, project.b, project.current].compactMap({ $0 }).allSatisfy({
                  $0.internalValues != nil && PresetLibrary.compatible($0, with: unit)
              }),
              let outgoing = PresetLibrary.captureSound(unit, name: unit.currentPreset?.name ?? "Son personnalisé")
              else { return false }
        guard PresetLibrary.restore(project.current, into: unit) else {
            _ = PresetLibrary.restore(outgoing, into: unit)
            return false
        }
        var next: [Slot: UserSound] = [:]
        next[.a] = project.a; next[.b] = project.b
        slots = next; active = slot
        return true
    }
}
