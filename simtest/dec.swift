import AVFoundation
// do toc do doc video thuan tuy tren may nay, khong dinh gi toi app
let D = CommandLine.arguments.dropFirst().map { URL(fileURLWithPath: $0) }; func now() -> Double { CFAbsoluteTimeGetCurrent() }
var open = [Double](), per = [Double]()
for u in D { let t0 = now(), a = AVURLAsset(url: u); guard let v = a.tracks(withMediaType: .video).first, let r = try? AVAssetReader(asset: a) else { print("khong mo duoc", u.lastPathComponent); continue }
  let o = AVAssetReaderTrackOutput(track: v, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange, kCVPixelBufferMetalCompatibilityKey as String: true]); o.alwaysCopiesSampleData = false; r.add(o); r.timeRange = CMTimeRange(start: CMTime(seconds: 3, preferredTimescale: 600), duration: CMTime(seconds: 2, preferredTimescale: 600)); r.startReading(); var n = 0, t1 = 0.0
  while let _ = o.copyNextSampleBuffer() { if n == 0 { t1 = now(); open.append(t1 - t0) }; n += 1 }; if n > 1 { per.append((now() - t1) / Double(n - 1)) } }
func f(_ L: [Double]) -> String { L.map { String(format: "%.0f", $0 * 1000) }.joined(separator: ",") }
print("DOC THUAN mo ms", f(open), "| moi khung ms", per.map { String(format: "%.1f", $0 * 1000) }.joined(separator: ","))
