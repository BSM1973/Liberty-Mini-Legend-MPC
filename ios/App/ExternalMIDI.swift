import AudioToolbox
import Foundation
import Combine
import CoreMIDI

final class ExternalMIDI: ObservableObject {
    struct Source: Identifiable {
        let id: MIDIEndpointRef
        let name: String
    }
    @Published private(set) var sources: [Source] = []
    @Published private(set) var status = "MIDI désactivé"
    @Published private(set) var enabled = false
    @Published var channel = 0 { didSet { if channel != oldValue { panic?() } } }
    @Published var source: MIDIEndpointRef = 0 { didSet { if source != oldValue { panic?() } } }
    var receive: (([UInt8])->Void)?
    var panic: (()->Void)?
    private var client: MIDIClientRef = 0
    private var port: MIDIPortRef = 0
    private var connected = Set<MIDIEndpointRef>()
    private var parsers: [MIDIEndpointRef:MIDIByteParser] = [:]
    private var session = UUID()

    // CoreMIDI invokes receive blocks off the UI thread. Copy only bounded
    // packet bytes before returning; all parser and host state is main-thread.
    private static func copyPackets(_ list: UnsafePointer<MIDIPacketList>) -> [[UInt8]] {
        let raw = UnsafeRawPointer(list)
        let offset = MemoryLayout<MIDIPacketList>.offset(of: \.packet)!
        let dataOffset = MemoryLayout<MIDIPacket>.offset(of: \.data)!
        var packet = raw.advanced(by:offset).assumingMemoryBound(to:MIDIPacket.self)
        var output: [[UInt8]] = []
        for _ in 0..<min(Int(list.pointee.numPackets),256) {
            let count = Int(packet.pointee.length)
            if count > 0 && count <= 4096 {
                let bytes = UnsafeRawPointer(packet).advanced(by:dataOffset).assumingMemoryBound(to:UInt8.self)
                output.append(Array(UnsafeBufferPointer(start:bytes,count:count)))
            }
            packet = UnsafePointer(MIDIPacketNext(UnsafeMutablePointer(mutating:packet)))
        }
        return output
    }
    func start() {
        guard client == 0 else { return }
        let token = UUID()
        session = token
        let c = MIDIClientCreateWithBlock("Liberty Mini Legend" as CFString, &client) { [weak self] _ in
            DispatchQueue.main.async { [weak self] in
                guard let self = self, self.session == token else { return }
                self.refresh()
            }
        }
        guard c == noErr else { client = 0; status="Erreur client MIDI : \(c)";return }
        let p = MIDIInputPortCreateWithBlock(client,"Liberty MIDI IN" as CFString,&port) { [weak self] packets, context in
            guard let context = context else { return }
            let endpoint = MIDIEndpointRef(UInt(bitPattern:context))
            let copied = Self.copyPackets(packets)
            DispatchQueue.main.async { [weak self] in
                guard let self = self, self.session == token, self.enabled, self.connected.contains(endpoint) else { return }
                var parser = self.parsers[endpoint] ?? MIDIByteParser()
                for packet in copied {
                    for bytes in parser.feed(packet) {
                        guard self.source == 0 || self.source == endpoint,
                              self.channel == 0 || Int(bytes[0] & 15)+1 == self.channel else { continue }
                        self.receive?(bytes)
                    }
                }
                self.parsers[endpoint] = parser
            }
        }
        guard p == noErr else { MIDIClientDispose(client); client=0;port=0;status="Erreur port MIDI : \(p)";return }
        enabled=true
        refresh()
    }
    func refresh() {
        guard port != 0 else { return }
        let endpoints = Set((0..<MIDIGetNumberOfSources()).map { MIDIGetSource($0) }.filter { $0 != 0 })
        let removed = connected.subtracting(endpoints)
        if !removed.isEmpty { panic?() }
        for id in removed {
            MIDIPortDisconnectSource(port,id)
            connected.remove(id); parsers.removeValue(forKey:id)
        }
        for id in endpoints.subtracting(connected) {
            if MIDIPortConnectSource(port,id,UnsafeMutableRawPointer(bitPattern:UInt(id))) == noErr { connected.insert(id) }
        }
        sources = connected.sorted().map { id in
            var name: Unmanaged<CFString>?
            let result = MIDIObjectGetStringProperty(id,kMIDIPropertyDisplayName,&name)
            let label: String
            if result == noErr, let name = name { label = name.takeRetainedValue() as String }
            else { label = "MIDI \(id)" }
            return Source(id:id,name:label)
        }
        if source != 0 && !connected.contains(source) { source=0 }
        status="\(sources.count) source(s) MIDI connectée(s)"
    }
    func stop() {
        session=UUID()
        panic?()
        enabled=false
        if port != 0 { MIDIPortDispose(port);port=0 }
        if client != 0 { MIDIClientDispose(client);client=0 }
        connected.removeAll();parsers.removeAll();sources=[]
        status="MIDI désactivé"
    }
    deinit {
        if port != 0 { MIDIPortDispose(port) }
        if client != 0 { MIDIClientDispose(client) }
    }
}
