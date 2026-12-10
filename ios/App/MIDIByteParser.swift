// MIDI 1.0 stream parser; state is per connected endpoint.
// Realtime bytes may occur inside messages; SysEx and system common are
// intentionally not forwarded to the instrument.
struct MIDIByteParser {
    private var running: UInt8 = 0
    private var pending: [UInt8] = []
    private var sysex = false
    mutating func feed(_ bytes: [UInt8]) -> [[UInt8]] {
        var result: [[UInt8]] = []
        for byte in bytes {
            if byte >= 0xF8 { continue }
            if byte == 0xF0 { sysex = true; running = 0; pending.removeAll(); continue }
            if byte == 0xF7 { sysex = false; running = 0; pending.removeAll(); continue }
            if byte >= 0x80 {
                sysex = false
                pending.removeAll()
                running = byte < 0xF0 ? byte : 0
                continue
            }
            guard !sysex, running != 0 else { continue }
            pending.append(byte)
            let type = running & 0xF0
            let count = (type == 0xC0 || type == 0xD0) ? 1 : 2
            if pending.count == count {
                result.append([running] + pending)
                pending.removeAll(keepingCapacity: true)
            }
        }
        return result
    }
}
