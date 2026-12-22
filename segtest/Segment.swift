import Foundation
import Vision
import CoreImage
import AVFoundation

/// Tách người / vật chính và đo khuôn mặt ở từng khung hình, ghi thành 1 tệp nhỏ (XMK1)
/// để trang web dựng: chữ sau người, mờ nền, làm đẹp. Không tạo lại video nên hình gốc giữ nguyên chất lượng.
enum Segment {
    static var progress: Double = 0
    static var cancel = false
    private static let q = DispatchQueue(label: "xaoclip.segment", qos: .userInitiated)
    private static let ctx = CIContext(options: [.cacheIntermediates: false, .workingColorSpace: NSNull(), .outputColorSpace: NSNull()])

    static func run(key: String, mode: String, start: Double, end: Double, reply: @escaping (Any?, String?) -> Void) {
        progress = 0; cancel = false
        let done: (Any?, String?) -> Void = { v, e in DispatchQueue.main.async { reply(v, e) } }
        q.async {
            let src = Store.url(key, "bin")
            let tmp = FileManager.default.temporaryDirectory.appendingPathComponent("seg-\(UUID().uuidString).mov")
            do { try FileManager.default.linkItem(at: src, to: tmp) } catch {
                do { try FileManager.default.copyItem(at: src, to: tmp) } catch { done(nil, "Video chưa lưu xong, thử lại sau vài giây"); return }
            }
            defer { try? FileManager.default.removeItem(at: tmp) }
            let asset = AVURLAsset(url: tmp)
            if let vt = asset.tracks(withMediaType: .video).first { video(asset, vt, mode, start, end, done) }
            else if let d = try? Data(contentsOf: tmp), let im = CIImage(data: d, options: [.applyOrientationProperty: true]) { still(im, mode, done) }
            else { done(nil, "Không đọc được hình trong tệp này") }
        }
    }

    private static func orient(_ t: CGAffineTransform) -> CGImagePropertyOrientation {
        if t.a == 0 && t.b == 1 && t.c == -1 && t.d == 0 { return .right }
        if t.a == 0 && t.b == -1 && t.c == 1 && t.d == 0 { return .left }
        if t.a == -1 && t.b == 0 && t.c == 0 && t.d == -1 { return .down }
        return .up
    }

    /// kích thước mặt nạ: cạnh dài 384
    private static func size(_ w: CGFloat, _ h: CGFloat) -> (Int, Int) {
        let k = 384 / max(w, h)
        return (max(16, Int((w * k / 2).rounded()) * 2), max(16, Int((h * k / 2).rounded()) * 2))
    }

    private static func still(_ im: CIImage, _ mode: String, _ done: @escaping (Any?, String?) -> Void) {
        let (w, h) = size(im.extent.width, im.extent.height)
        let img = im.transformed(by: CGAffineTransform(translationX: -im.extent.minX, y: -im.extent.minY))
        let handler = VNImageRequestHandler(ciImage: img, options: [:])
        guard let rec = record(handler, mode, 0, w, h) else { done(nil, "Không tìm thấy người hoặc vật chính trong ảnh"); return }
        finish([rec], w, h, 0, 1e6, done)
    }

    private static func video(_ asset: AVURLAsset, _ vt: AVAssetTrack, _ mode: String, _ start: Double, _ end: Double, _ done: @escaping (Any?, String?) -> Void) {
        let o = orient(vt.preferredTransform), ns = vt.naturalSize
        let side = o == .left || o == .right
        let (w, h) = side ? size(ns.height, ns.width) : size(ns.width, ns.height)
        // đọc khung đã thu nhỏ cho nhanh, đủ nét cho Vision
        let k = min(1, 1280 / max(ns.width, ns.height))
        let rw = Int(ns.width * k / 2) * 2, rh = Int(ns.height * k / 2) * 2
        do {
            let reader = try AVAssetReader(asset: asset)
            let out = AVAssetReaderTrackOutput(track: vt, outputSettings: [
                kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA,
                kCVPixelBufferWidthKey as String: rw, kCVPixelBufferHeightKey as String: rh])
            out.alwaysCopiesSampleData = false
            reader.add(out)
            let a = max(0, start), b = min(asset.duration.seconds, max(end, a + 0.1))
            reader.timeRange = CMTimeRange(start: CMTime(seconds: a, preferredTimescale: 600), end: CMTime(seconds: b, preferredTimescale: 600))
            guard reader.startReading() else { done(nil, "Không mở được video: \(reader.error?.localizedDescription ?? "")"); return }
            var recs: [Data] = [], last = -1.0, found = 0
            while let sb = out.copyNextSampleBuffer() {
                if cancel { reader.cancelReading(); done(nil, "Đã dừng"); return }
                let t = CMSampleBufferGetPresentationTimeStamp(sb).seconds
                if t - last < 0.028 { continue }          // video 60 khung/giây: làm 30 là đủ
                guard let pb = CMSampleBufferGetImageBuffer(sb) else { continue }
                last = t
                autoreleasepool {
                    let handler = VNImageRequestHandler(cvPixelBuffer: pb, orientation: o, options: [:])
                    if let r = record(handler, mode, t, w, h) { recs.append(r); found += 1 }
                }
                progress = min(0.99, (t - a) / max(0.1, b - a))
            }
            if reader.status == .failed { done(nil, "Đọc video bị lỗi: \(reader.error?.localizedDescription ?? "")"); return }
            guard found > 0 else { done(nil, mode == "face" ? "Không thấy khuôn mặt nào trong video" : "Không tìm thấy người hoặc vật chính trong video"); return }
            finish(recs, w, h, a, b, done)
        } catch { done(nil, "Lỗi đọc video: \(error.localizedDescription)") }
    }

    private static func finish(_ recs: [Data], _ w: Int, _ h: Int, _ a: Double, _ b: Double, _ done: @escaping (Any?, String?) -> Void) {
        var d = Data("XMK1".utf8)
        for v in [UInt32(w), UInt32(h), UInt32(recs.count)] { put(&d, v) }
        put(&d, Float32(a)); put(&d, Float32(b))
        for r in recs { d.append(r) }
        let url = FileManager.default.temporaryDirectory.appendingPathComponent("mk-\(UUID().uuidString).bin")
        do { try d.write(to: url); progress = 1; done(["path": url.path, "size": d.count, "frames": recs.count], nil) }
        catch { done(nil, "Không ghi được tệp (máy đầy?)") }
    }

    private static func put<T>(_ d: inout Data, _ v: T) { var x = v; withUnsafeBytes(of: &x) { d.append(contentsOf: $0) } }

    /// 1 khung: thời điểm, mặt nạ nén, số đo khuôn mặt
    private static func record(_ handler: VNImageRequestHandler, _ mode: String, _ t: Double, _ w: Int, _ h: Int) -> Data? {
        var rle = Data(), faces: [Float32] = []
        if mode == "face" {
            let req = VNDetectFaceLandmarksRequest()
            try? handler.perform([req])
            let L = (req.results ?? []).filter { $0.confidence > 0.4 }.sorted { $0.boundingBox.width * $0.boundingBox.height > $1.boundingBox.width * $1.boundingBox.height }.prefix(2)
            for f in L { faces += face(f) }
        } else {
            guard let m = mask(handler, mode == "person") else { return nil }
            rle = pack(m, w, h)
            if rle.isEmpty { return nil }
        }
        var d = Data()
        put(&d, Float32(t)); put(&d, UInt32(rle.count)); put(&d, UInt32(faces.count))
        d.append(rle); while d.count % 4 != 0 { d.append(0) }
        for v in faces { put(&d, v) }
        return d
    }

    private static func mask(_ handler: VNImageRequestHandler, _ person: Bool) -> CVPixelBuffer? {
        if !person, #available(iOS 17.0, *) {
            let req = VNGenerateForegroundInstanceMaskRequest()
            if (try? handler.perform([req])) != nil, let obs = req.results?.first,
               let pb = try? obs.generateScaledMaskForImage(forInstances: obs.allInstances, from: handler) { return pb }
        }
        let req = VNGeneratePersonSegmentationRequest()
        req.qualityLevel = .balanced
        req.outputPixelFormat = kCVPixelFormatType_OneComponent8
        guard (try? handler.perform([req])) != nil else { return nil }
        return req.results?.first?.pixelBuffer
    }

    /// thu về cỡ chung rồi nén: mỗi byte = mức (4 bit) + độ dài lặp (4 bit), 15 = độ dài nằm ở 2 byte sau
    private static func pack(_ pb: CVPixelBuffer, _ w: Int, _ h: Int) -> Data {
        let ci = CIImage(cvPixelBuffer: pb)
        let sx = CGFloat(w) / ci.extent.width, sy = CGFloat(h) / ci.extent.height
        let img = ci.transformed(by: CGAffineTransform(scaleX: sx, y: sy))
        var px = [UInt8](repeating: 0, count: w * h * 4)
        ctx.render(img, toBitmap: &px, rowBytes: w * 4, bounds: CGRect(x: 0, y: 0, width: w, height: h), format: .RGBA8, colorSpace: nil)
        var d = Data(); d.reserveCapacity(4096)
        var i = 0; let n = w * h
        while i < n {
            let v = Int(px[i * 4]) >> 4; var r = 1
            while i + r < n && Int(px[(i + r) * 4]) >> 4 == v && r < 65535 { r += 1 }
            if r < 16 { d.append(UInt8(v << 4 | (r - 1))) }
            else { d.append(UInt8(v << 4 | 15)); d.append(UInt8(r & 255)); d.append(UInt8(r >> 8)) }
            i += r
        }
        return d
    }

    /// 26 số cho mỗi mặt, toạ độ 0…1 gốc trên-trái
    private static func face(_ f: VNFaceObservation) -> [Float32] {
        let b = f.boundingBox
        func pts(_ r: VNFaceLandmarkRegion2D?) -> [CGPoint] {
            (r?.normalizedPoints ?? []).map { CGPoint(x: b.minX + $0.x * b.width, y: 1 - (b.minY + $0.y * b.height)) }
        }
        func box(_ p: [CGPoint], _ def: CGRect) -> [Float32] {
            guard let x0 = p.map({ $0.x }).min(), let x1 = p.map({ $0.x }).max(), let y0 = p.map({ $0.y }).min(), let y1 = p.map({ $0.y }).max()
            else { return [Float32(def.midX), Float32(def.midY), 0, 0] }
            return [Float32((x0 + x1) / 2), Float32((y0 + y1) / 2), Float32((x1 - x0) / 2), Float32((y1 - y0) / 2)]
        }
        let top = 1 - b.maxY, lm = f.landmarks
        let r = CGRect(x: b.minX, y: top, width: b.width, height: b.height)
        let c = pts(lm?.faceContour)
        // đường viền hàm: má trái, cằm, má phải
        let jl = c.count > 4 ? c[c.count / 4] : CGPoint(x: r.minX, y: r.minY + r.height * 0.7)
        let jr = c.count > 4 ? c[c.count * 3 / 4] : CGPoint(x: r.maxX, y: r.minY + r.height * 0.7)
        let ch = c.count > 4 ? c[c.count / 2] : CGPoint(x: r.midX, y: r.maxY)
        var o: [Float32] = [Float32(r.midX), Float32(r.midY), Float32(r.width / 2), Float32(r.height / 2)]
        o += box(pts(lm?.leftEye), r); o += box(pts(lm?.rightEye), r)
        o += box(pts(lm?.innerLips), r); o += box(pts(lm?.outerLips), r)
        for p in [jl, ch, jr] { o.append(Float32(p.x)); o.append(Float32(p.y)) }
        return o
    }
}
