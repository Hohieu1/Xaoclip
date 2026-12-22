import Foundation

/// Lưu dự án vĩnh viễn trong thư mục Documents của app (chỉ mất khi bấm xoá dự án hoặc gỡ app).
enum Store {
    static let root: URL = {
        let u = FileManager.default.urls(for: .documentDirectory, in: .userDomainMask)[0].appendingPathComponent("XaoClip", isDirectory: true)
        try? FileManager.default.createDirectory(at: u, withIntermediateDirectories: true)
        var v = u
        var rv = URLResourceValues(); rv.isExcludedFromBackup = false
        try? v.setResourceValues(rv)
        return u
    }()

    static func url(_ key: String, _ ext: String) -> URL {
        let safe = key.addingPercentEncoding(withAllowedCharacters: .alphanumerics) ?? key
        return root.appendingPathComponent(safe + "." + ext)
    }

    static func handle(_ op: String, _ body: [String: Any], _ reply: @escaping (Any?, String?) -> Void) {
        let k = body["k"] as? String ?? ""
        switch op {
        case "kvPut":
            let s = body["v"] as? String ?? ""
            do { try s.data(using: .utf8)!.write(to: url(k, "json"), options: .atomic); reply(true, nil) }
            catch { reply(nil, "Không lưu được: \(error.localizedDescription)") }
        case "kvGet":
            if let d = try? Data(contentsOf: url(k, "json")), let s = String(data: d, encoding: .utf8) { reply(s, nil) } else { reply(NSNull(), nil) }
        case "kvDel":
            try? FileManager.default.removeItem(at: url(k, "json"))
            try? FileManager.default.removeItem(at: url(k, "bin"))
            reply(true, nil)
        case "binBegin":
            let u = url(k, "bin.part")
            try? FileManager.default.removeItem(at: u)
            FileManager.default.createFile(atPath: u.path, contents: nil)
            reply(true, nil)
        case "binChunk":
            guard let d = Data(base64Encoded: body["b64"] as? String ?? ""), let h = FileHandle(forWritingAtPath: url(k, "bin.part").path) else { reply(nil, "Lỗi ghi"); return }
            h.seekToEndOfFile(); h.write(d); try? h.close()
            reply(true, nil)
        case "binEnd":
            let part = url(k, "bin.part"), dst = url(k, "bin")
            try? FileManager.default.removeItem(at: dst)
            do { try FileManager.default.moveItem(at: part, to: dst); reply(size(dst), nil) } catch { reply(nil, "Lỗi lưu") }
        case "binFromPath":
            let src = URL(fileURLWithPath: body["path"] as? String ?? ""), dst = url(k, "bin")
            try? FileManager.default.removeItem(at: dst)
            do {
                if body["move"] as? Bool == true { try FileManager.default.moveItem(at: src, to: dst) }
                else { try FileManager.default.copyItem(at: src, to: dst) }
                reply(size(dst), nil)
            } catch { reply(nil, "Lỗi lưu: \(error.localizedDescription)") }
        case "binSize":
            reply(size(url(k, "bin")), nil)
        case "binRead":
            guard let h = FileHandle(forReadingAtPath: url(k, "bin").path) else { reply(nil, "Không có file"); return }
            defer { try? h.close() }
            h.seek(toFileOffset: UInt64((body["offset"] as? NSNumber)?.int64Value ?? 0))
            reply(h.readData(ofLength: (body["length"] as? NSNumber)?.intValue ?? 6_291_456).base64EncodedString(), nil)
        default:
            reply(nil, "Lệnh không hỗ trợ")
        }
    }

    static func size(_ u: URL) -> Int {
        (try? FileManager.default.attributesOfItem(atPath: u.path)[.size] as? NSNumber)?.intValue ?? -1
    }
}
