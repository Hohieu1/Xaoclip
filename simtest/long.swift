import AVFoundation
import VideoToolbox
// 1. them hat nhieu roi nen lai that nang (gan nhu video 4K cua iPhone)  2. noi 32 lan thanh hon 4 phut, khong nen lai
func nang(_ a: URL, _ b: URL, _ codec: AVVideoCodecType, _ br: Int) -> Bool {
  let s = AVURLAsset(url: a), v = s.tracks(withMediaType: .video)[0]; try? FileManager.default.removeItem(at: b)
  guard let r = try? AVAssetReader(asset: s), let w = try? AVAssetWriter(outputURL: b, fileType: .mov) else { return false }
  let o = AVAssetReaderTrackOutput(track: v, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange]); r.add(o)
  let c: [String: Any] = [AVVideoAverageBitRateKey: br, AVVideoMaxKeyFrameIntervalKey: 30, AVVideoAllowFrameReorderingKey: false, AVVideoExpectedSourceFrameRateKey: 30]
  let i = AVAssetWriterInput(mediaType: .video, outputSettings: [AVVideoCodecKey: codec, AVVideoWidthKey: 1920, AVVideoHeightKey: 1080, AVVideoCompressionPropertiesKey: c]); i.transform = v.preferredTransform
  guard w.canAdd(i) else { return false }; let p = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: i, sourcePixelBufferAttributes: nil); w.add(i); guard w.startWriting(), r.startReading() else { return false }; w.startSession(atSourceTime: .zero)
  var seed: UInt32 = 7, n = 0
  while let sb = o.copyNextSampleBuffer() { guard let pb = CMSampleBufferGetImageBuffer(sb) else { continue }
    CVPixelBufferLockBaseAddress(pb, []); let q = CVPixelBufferGetBaseAddressOfPlane(pb, 0)!.assumingMemoryBound(to: UInt8.self), rb = CVPixelBufferGetBytesPerRowOfPlane(pb, 0)
    for y in 0..<1080 { let l = q + y * rb; for x in 0..<1920 { seed = seed &* 1664525 &+ 1013904223; let k = Int(l[x]) + Int(seed >> 27) - 16; l[x] = UInt8(max(16, min(235, k))) } }; CVPixelBufferUnlockBaseAddress(pb, [])
    while !i.isReadyForMoreMediaData { usleep(2000); if w.status == .failed { return false } }; if !p.append(pb, withPresentationTime: CMTime(value: CMTimeValue(n), timescale: 30)) { return false }; n += 1 }
  i.markAsFinished(); let g = DispatchSemaphore(value: 0); w.finishWriting { g.signal() }; g.wait(); return w.status == .completed && n == 240
}
// ban nhe that: 960x540, khung khoa moi 10 khung, de may gia lap giai ma nhanh hon thoi gian that nhu iPhone
func nhe(_ a: URL, _ b: URL) -> Bool {
  let s = AVURLAsset(url: a), v = s.tracks(withMediaType: .video)[0]; try? FileManager.default.removeItem(at: b)
  guard let r = try? AVAssetReader(asset: s), let w = try? AVAssetWriter(outputURL: b, fileType: .mov) else { return false }
  let o = AVAssetReaderTrackOutput(track: v, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_420YpCbCr8BiPlanarVideoRange, kCVPixelBufferWidthKey as String: 960, kCVPixelBufferHeightKey as String: 540]); r.add(o)
  let i = AVAssetWriterInput(mediaType: .video, outputSettings: [AVVideoCodecKey: AVVideoCodecType.h264, AVVideoWidthKey: 960, AVVideoHeightKey: 540, AVVideoCompressionPropertiesKey: [AVVideoAverageBitRateKey: 3_000_000, AVVideoMaxKeyFrameIntervalKey: 10, AVVideoAllowFrameReorderingKey: false]]); i.transform = v.preferredTransform
  let p = AVAssetWriterInputPixelBufferAdaptor(assetWriterInput: i, sourcePixelBufferAttributes: nil); w.add(i); guard w.startWriting(), r.startReading() else { return false }; w.startSession(atSourceTime: .zero); var n = 0
  while let sb = o.copyNextSampleBuffer() { guard let pb = CMSampleBufferGetImageBuffer(sb) else { continue }; while !i.isReadyForMoreMediaData { usleep(2000); if w.status == .failed { return false } }; if !p.append(pb, withPresentationTime: CMTime(value: CMTimeValue(n), timescale: 30)) { return false }; n += 1 }
  i.markAsFinished(); let g = DispatchSemaphore(value: 0); w.finishWriting { g.signal() }; g.wait(); return w.status == .completed && n == 240
}
let a = URL(fileURLWithPath: CommandLine.arguments[1]), mid = URL(fileURLWithPath: "nang.mov"), out = URL(fileURLWithPath: CommandLine.arguments[2]); var dung = mid
if CommandLine.arguments.count > 3 && CommandLine.arguments[3] == "nhieu" { } else if CommandLine.arguments.count > 3 && CommandLine.arguments[3] == "nhe" { print("ban nhe"); dung = a } else if nang(a, mid, .hevc, 40_000_000) { print("hevc nang") } else if nang(a, mid, .h264, 40_000_000) { print("h264 nang") } else { print("khong nen duoc, dung ban nhe"); dung = a }
// nhieu video ngan khac nhau: moi video la mot khuc 14 giay cua ban nang
if CommandLine.arguments.count > 3 && CommandLine.arguments[3] == "nhieu" {
  if CommandLine.arguments.count > 4 { print("ban nhe that", nhe(a, URL(fileURLWithPath: "nhe2.mov"))) }
  let s = AVURLAsset(url: URL(fileURLWithPath: ["nhe2.mov", "nang.mov"].first { FileManager.default.fileExists(atPath: $0) } ?? "simtest/s1080.mov")), v = s.tracks(withMediaType: .video)[0]
  for k in 0..<12 { let c = AVMutableComposition(), t = c.addMutableTrack(withMediaType: .video, preferredTrackID: kCMPersistentTrackID_Invalid)!; t.preferredTransform = v.preferredTransform; let o = CMTime(value: CMTimeValue(30 * (k % 6)), timescale: 30), d = CMTime(value: CMTimeValue(240 - 30 * (k % 6)), timescale: 30)
    try! t.insertTimeRange(CMTimeRange(start: o, duration: d), of: v, at: .zero); try! t.insertTimeRange(CMTimeRange(start: .zero, duration: CMTime(value: 180, timescale: 30)), of: v, at: d)
    let u = URL(fileURLWithPath: "d\(k + 1).mov"); try? FileManager.default.removeItem(at: u); let e = AVAssetExportSession(asset: c, presetName: AVAssetExportPresetPassthrough)!; e.outputURL = u; e.outputFileType = .mov; let g = DispatchSemaphore(value: 0); e.exportAsynchronously { g.signal() }; g.wait(); print("video", k + 1, e.status.rawValue, AVURLAsset(url: u).duration.seconds) }
  exit(0)
}
let src = AVURLAsset(url: dung), c = AVMutableComposition(), t = c.addMutableTrack(withMediaType: .video, preferredTrackID: kCMPersistentTrackID_Invalid)!, v = src.tracks(withMediaType: .video)[0]
t.preferredTransform = v.preferredTransform; let one = CMTimeRange(start: .zero, duration: CMTime(value: 240, timescale: 30))
for i in 0..<(Int(ProcessInfo.processInfo.environment["LAP"] ?? "32") ?? 32) { try! t.insertTimeRange(one, of: v, at: CMTime(value: CMTimeValue(240 * i), timescale: 30)) }
try? FileManager.default.removeItem(at: out)
let e = AVAssetExportSession(asset: c, presetName: AVAssetExportPresetPassthrough)!; e.outputURL = out; e.outputFileType = .mov; let g = DispatchSemaphore(value: 0); e.exportAsynchronously { g.signal() }; g.wait()
let k = AVURLAsset(url: out), kt = k.tracks(withMediaType: .video)[0]; print("noi xong", e.status.rawValue, e.error?.localizedDescription ?? "", k.duration.seconds, kt.naturalSize, kt.preferredTransform, kt.nominalFrameRate, "Mbps", kt.estimatedDataRate / 1e6)
exit(e.status == .completed ? 0 : 1)
