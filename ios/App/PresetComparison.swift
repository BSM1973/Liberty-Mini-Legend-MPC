import Foundation
import Combine
import AudioToolbox

// Owned by one containing-app instrument instance, not shared globally.
// Until fullState exists, only factory base and exposed AU values are captured.
final class PresetComparison: ObservableObject {
    enum Slot: String, CaseIterable { case a = "A", b = "B" }
    @Published private(set) var active: Slot = .a
    @Published private(set) var slots: [Slot: UserSound] = [:]
    var current: UserSound? { slots[active] }

    func reset() { slots = [:]; active = .a }

    func capture(_ unit: AUAudioUnit, base: Int, name: String) -> UserSound? {
        guard !unit.renderResourcesAllocated, (0..<201).contains(base),
              let values = PresetLibrary.snapshot(unit) else { return nil }
        return UserSound(id: UUID(), name: name, base: base, parameters: values)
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
}
