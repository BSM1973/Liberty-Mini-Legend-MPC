@main struct MIDIParserTest {
    static func main() {
        var p = MIDIByteParser()
        precondition(p.feed([0x90,60]).isEmpty)
        precondition(p.feed([0xF8,100,61,0]) == [[0x90,60,100],[0x90,61,0]])
        precondition(p.feed([0xB2,1,80,7,90,0xC2,4,5,0xD2,60,0xE2,0,64]) == [[0xB2,1,80],[0xB2,7,90],[0xC2,4],[0xC2,5],[0xD2,60],[0xE2,0,64]])
        precondition(p.feed([0xF0,1,2,0xF8,3]).isEmpty)
        precondition(p.feed([4,0xF7,12,100,0x80,60,0]) == [[0x80,60,0]])
        precondition(p.feed([0xF2,1,2,60,100]).isEmpty)
        var other = MIDIByteParser()
        precondition(other.feed([60,100]).isEmpty)
        precondition(p.feed([0x91,65,99]) == [[0x91,65,99]])
        precondition(other.feed([0x92,64,100]) == [[0x92,64,100]])
        precondition(p.feed([67,0]) == [[0x91,67,0]])
        print("PASS MIDI 1 byte parser: running status, packet fragments, realtime interleave, SysEx, source isolation")
    }
}
