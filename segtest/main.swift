import Foundation
enum Store { static func url(_ k: String, _ e: String) -> URL { URL(fileURLWithPath: k) } }
let out = "/tmp/out"; try? FileManager.default.createDirectory(atPath: out, withIntermediateDirectories: true)
var left = ["person", "object", "face"]
func next() {
    guard let m = left.first else { exit(0) }; left.removeFirst()
    let t = Date()
    Segment.run(key: "segtest/person.mp4", mode: m, start: 0, end: 1.5) { v, e in
        print(m, v ?? "nil", e ?? "ok", String(format: "%.1fs", Date().timeIntervalSince(t)))
        if let d = v as? [String: Any], let p = d["path"] as? String { try? FileManager.default.copyItem(atPath: p, toPath: "\(out)/\(m).bin") }
        next()
    }
}
next(); RunLoop.main.run()
