import Foundation
import Darwin

// The lock is a separate, stable file: replacing the JSON atomically never
// replaces the locked inode. No storage operation runs on the render thread.
final class SharedPresetStore {
    static let group = "group.com.libertymusicsoftware.minilegend"
    private let directory: URL
    private var file: URL { directory.appendingPathComponent("PresetLibrary-v1.json") }
    private var lockFile: URL { directory.appendingPathComponent("PresetLibrary-v1.lock") }
    init(directory:URL) { self.directory=directory }
    static func appGroup() -> SharedPresetStore? {
        guard let directory=FileManager.default.containerURL(forSecurityApplicationGroupIdentifier:group) else { return nil }
        return SharedPresetStore(directory:directory)
    }
    private func locked<T>(_ work:() throws -> T) throws -> T {
        try FileManager.default.createDirectory(at:directory,withIntermediateDirectories:true)
        let fd=lockFile.path.withCString { Darwin.open($0,O_CREAT|O_RDWR,mode_t(0o600)) }
        guard fd >= 0 else { throw NSError(domain:NSPOSIXErrorDomain,code:Int(errno)) }
        defer { Darwin.close(fd) }
        guard flock(fd,LOCK_EX|LOCK_NB)==0 else { throw NSError(domain:NSPOSIXErrorDomain,code:Int(errno)) }
        defer { flock(fd,LOCK_UN) }
        return try work()
    }
    private func readUnlocked() throws -> Data? {
        guard FileManager.default.fileExists(atPath:file.path) else { return nil }
        let attributes=try FileManager.default.attributesOfItem(atPath:file.path)
        guard let size=attributes[.size] as? NSNumber,size.uint64Value <= 128*1024*1024 else {
            throw NSError(domain:"MiniLegendSharedPresets",code:1)
        }
        return try Data(contentsOf:file)
    }
    func read() throws -> Data? { try locked { try readUnlocked() } }
    // Read-modify-write under the same cross-process lock. A throwing
    // transform never overwrites the existing bytes.
    @discardableResult func update(_ transform:(Data?) throws -> Data) throws -> Data {
        try locked {
            let next=try transform(try readUnlocked())
            guard next.count <= 128*1024*1024 else { throw NSError(domain:"MiniLegendSharedPresets",code:2) }
            try next.write(to:file,options:.atomic)
            return next
        }
    }
}
