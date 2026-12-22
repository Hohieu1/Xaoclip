import Foundation
import Network

/// Máy chủ nhỏ chỉ chạy trong máy (127.0.0.1): đưa video cho trình chỉnh sửa theo từng khúc.
/// Đường dẫn có mã ngẫu nhiên nên app khác không đọc được.
final class MediaServer {
    static let shared = MediaServer()
    private let q = DispatchQueue(label: "xc.http", qos: .userInitiated, attributes: .concurrent)
    private let lock = NSLock()
    private var listener: NWListener?
    private(set) var port: UInt16 = 0
    let token = UUID().uuidString.replacingOccurrences(of: "-", with: "")
    var base: String { "http://127.0.0.1:\(port)/\(token)/" }
    var log: ((String) -> Void)?

    func stop() { lock.lock(); listener?.cancel(); listener = nil; lock.unlock() }

    /// mở (hoặc mở lại nếu iPhone đã đóng lúc app ngủ), luôn giữ đúng cổng cũ
    func start(_ done: @escaping (String?) -> Void) {
        lock.lock(); defer { lock.unlock() }
        if let l = listener, case .ready = l.state { let b = base; DispatchQueue.main.async { done(b) }; return }
        listener?.cancel()
        let p = NWParameters.tcp
        p.allowLocalEndpointReuse = true
        p.requiredLocalEndpoint = .hostPort(host: "127.0.0.1", port: port == 0 ? .any : NWEndpoint.Port(rawValue: port)!)
        guard let l = try? NWListener(using: p) else { DispatchQueue.main.async { done(nil) }; return }
        listener = l
        var told = false
        l.newConnectionHandler = { [weak self] c in guard let self = self else { return }; c.start(queue: self.q); self.head(c, Data()) }
        l.stateUpdateHandler = { [weak self] st in
            guard let self = self else { return }
            var r: String??
            switch st {
            case .ready: self.lock.lock(); self.port = l.port?.rawValue ?? self.port; self.lock.unlock(); r = .some(self.base)
            case .failed, .cancelled: r = .some(nil)
            default: break
            }
            if let v = r { DispatchQueue.main.async { if !told { told = true; done(v) } } }
        }
        l.start(queue: DispatchQueue(label: "xc.http.listen"))
    }

    private func head(_ c: NWConnection, _ have: Data) {
        c.receive(minimumIncompleteLength: 1, maximumLength: 65536) { [weak self] d, _, end, err in
            guard let self = self, err == nil else { c.cancel(); return }
            var buf = have; if let d = d { buf.append(d) }
            if let r = buf.range(of: Data("\r\n\r\n".utf8)) {
                self.serve(c, String(decoding: buf[buf.startIndex..<r.lowerBound], as: UTF8.self), Data(buf[r.upperBound...]))
            } else if end || buf.count > 65536 { c.cancel() } else { self.head(c, buf) }
        }
    }

    private func serve(_ c: NWConnection, _ req: String, _ rest: Data) {
        let lines = req.components(separatedBy: "\r\n"), first = lines[0].components(separatedBy: " ")
        let method = first.first ?? "", path = first.count > 1 ? first[1] : "/"
        let parts = URLComponents(string: "http://h" + path)
        let seg = (parts?.path ?? "").split(separator: "/").map(String.init)
        func plain(_ code: String) {
            let h = "HTTP/1.1 \(code)\r\nContent-Length: 0\r\nAccess-Control-Allow-Origin: *\r\nAccess-Control-Allow-Headers: *\r\nConnection: keep-alive\r\n\r\n"
            c.send(content: Data(h.utf8), completion: .contentProcessed { [weak self] e in if e == nil { self?.head(c, rest) } else { c.cancel() } })
        }
        if method == "OPTIONS" { plain("204 No Content"); return }
        guard seg.count == 2, seg[0] == token, method == "GET" || method == "HEAD" else { plain("404 Not Found"); return }
        let f = Store.url(seg[1], "bin"), size = UInt64(max(0, Store.size(f)))
        guard size > 0, let h = try? FileHandle(forReadingFrom: f) else { plain("404 Not Found"); return }
        var a: UInt64 = 0, b = size - 1, part = false
        if let r = lines.first(where: { $0.lowercased().hasPrefix("range:") })?.components(separatedBy: "bytes=").last {
            let p = r.trimmingCharacters(in: .whitespaces).split(separator: "-", maxSplits: 1, omittingEmptySubsequences: false)
            if p.count == 2 { part = true; if p[0].isEmpty { a = size - min(size, UInt64(p[1]) ?? 0) } else { a = UInt64(p[0]) ?? 0; if let e = UInt64(p[1]) { b = min(b, e) } } }
        }
        guard a <= b else { try? h.close(); plain("416 Range Not Satisfiable"); return }
        log?("\(method) \(a)-\(b)")
        let mime = parts?.queryItems?.first(where: { $0.name == "t" })?.value ?? "video/mp4"
        var hd = "HTTP/1.1 \(part ? "206 Partial Content" : "200 OK")\r\nContent-Type: \(mime)\r\nContent-Length: \(b - a + 1)\r\nAccept-Ranges: bytes\r\nAccess-Control-Allow-Origin: *\r\nCache-Control: no-store\r\nConnection: keep-alive\r\n"
        if part { hd += "Content-Range: bytes \(a)-\(b)/\(size)\r\n" }
        try? h.seek(toOffset: a)
        c.send(content: Data((hd + "\r\n").utf8), completion: .contentProcessed { [weak self] e in
            if e != nil || method == "HEAD" { try? h.close(); if e == nil { self?.head(c, rest) } else { c.cancel() }; return }
            self?.pump(c, h, b - a + 1, rest)
        })
    }

    /// gửi xong khúc này mới đọc khúc sau: không dồn trong bộ nhớ
    private func pump(_ c: NWConnection, _ h: FileHandle, _ left: UInt64, _ rest: Data) {
        if left == 0 { try? h.close(); head(c, rest); return }
        let d: Data = autoreleasepool { (try? h.read(upToCount: Int(min(524_288, left)))) ?? Data() }
        if d.isEmpty { try? h.close(); c.cancel(); return }
        c.send(content: d, completion: .contentProcessed { [weak self] e in
            if e != nil { try? h.close(); c.cancel(); return }
            self?.pump(c, h, left - UInt64(d.count), rest)
        })
    }
}
