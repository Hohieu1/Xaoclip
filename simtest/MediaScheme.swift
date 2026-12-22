import Foundation
import WebKit

/// Phát video thẳng từ bộ nhớ máy cho trình chỉnh sửa (xcm://m/<khoá>), chỉ đọc đúng phần đang cần.
/// Nhờ vậy video dài hay nặng mấy GB cũng không phải nạp hết vào RAM.
final class MediaScheme: NSObject, WKURLSchemeHandler {
    static let scheme = "xcm"
    private let q = DispatchQueue(label: "xc.media", qos: .userInitiated, attributes: .concurrent)
    private var live = Set<ObjectIdentifier>()   // chỉ dùng trên luồng chính

    static func file(_ url: URL) -> URL? {
        let k = url.lastPathComponent
        return k.isEmpty || k == "/" ? nil : Store.url(k, "bin")
    }

    func webView(_ webView: WKWebView, start task: WKURLSchemeTask) {
        let id = ObjectIdentifier(task)
        live.insert(id)
        guard let u = task.request.url, let f = MediaScheme.file(u), let h = try? FileHandle(forReadingFrom: f) else {
            live.remove(id); task.didFailWithError(URLError(.fileDoesNotExist)); return
        }
        let size = UInt64(max(0, Store.size(f)))
        var a: UInt64 = 0, b: UInt64 = size > 0 ? size - 1 : 0, part = false
        if let r = task.request.value(forHTTPHeaderField: "Range"), r.hasPrefix("bytes=") {
            let p = r.dropFirst(6).split(separator: "-", maxSplits: 1, omittingEmptySubsequences: false)
            if p.count == 2 {
                part = true
                if p[0].isEmpty { a = size - min(size, UInt64(p[1]) ?? 0) }
                else { a = UInt64(p[0]) ?? 0; if let e = UInt64(p[1]) { b = min(b, e) } }
            }
        }
        guard size > 0, a <= b else { live.remove(id); try? h.close(); task.didFailWithError(URLError(.badServerResponse)); return }
        let mime = URLComponents(url: u, resolvingAgainstBaseURL: false)?.queryItems?.first(where: { $0.name == "t" })?.value ?? "video/mp4"
        var hd = ["Content-Type": mime, "Content-Length": "\(b - a + 1)", "Accept-Ranges": "bytes",
                  "Access-Control-Allow-Origin": "*", "Access-Control-Expose-Headers": "*", "Cache-Control": "no-store"]
        if part { hd["Content-Range"] = "bytes \(a)-\(b)/\(size)" }
        guard let resp = HTTPURLResponse(url: u, statusCode: part ? 206 : 200, httpVersion: "HTTP/1.1", headerFields: hd) else { return }
        task.didReceive(resp); print("REQ xcm", task.request.value(forHTTPHeaderField: "Range") ?? "-"); fflush(stdout)
        q.async { [weak self] in
            defer { try? h.close() }
            var off = a, stop = false
            do { try h.seek(toOffset: a) } catch { stop = true }
            while !stop && off <= b {
                let n = Int(min(1_048_576, b - off + 1))
                let d: Data = autoreleasepool { (try? h.read(upToCount: n)) ?? Data() }
                if d.isEmpty { stop = true }
                off += UInt64(d.count)
                // chờ trang nhận xong mẩu này mới đọc mẩu sau: không dồn dữ liệu trong bộ nhớ
                DispatchQueue.main.sync {
                    guard let self = self, self.live.contains(id) else { stop = true; return }
                    if d.isEmpty { self.live.remove(id); task.didFailWithError(URLError(.networkConnectionLost)); return }
                    task.didReceive(d)
                    if off > b { self.live.remove(id); task.didFinish() }
                }
            }
        }
    }

    func webView(_ webView: WKWebView, stop task: WKURLSchemeTask) { live.remove(ObjectIdentifier(task)); print("STOP xcm"); fflush(stdout) }
}
