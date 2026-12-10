import Foundation
@main struct SharedPresetStoreTest {
    static func main() throws {
        let directory=FileManager.default.temporaryDirectory.appendingPathComponent(UUID().uuidString)
        defer { try? FileManager.default.removeItem(at:directory) }
        let a=SharedPresetStore(directory:directory),b=SharedPresetStore(directory:directory)
        let empty=try a.read();precondition(empty==nil)
        try a.update { _ in Data("A".utf8) }
        try b.update { bytes in (bytes ?? Data())+Data("B".utf8) }
        let merged=try a.read();precondition(merged==Data("AB".utf8))
        do {
            try a.update { _ in throw NSError(domain:"test",code:1) }
            fatalError("unexpected write")
        } catch {}
        let after=try b.read();precondition(after==merged)
        print("PASS shared preset storage: cross-instance reload, atomic update, rejected-write preservation")
    }
}
