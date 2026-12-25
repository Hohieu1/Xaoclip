import AVFoundation
struct Item { let url: URL; let a, b, at, dur: Double }
func now() -> Double { CFAbsoluteTimeGetCurrent() }
let u = URL(fileURLWithPath: CommandLine.arguments[1]), sr = 48000.0
let set: [String: Any] = [AVFormatIDKey: kAudioFormatLinearPCM, AVLinearPCMBitDepthKey: 32, AVLinearPCMIsFloatKey: true, AVLinearPCMIsBigEndianKey: false, AVLinearPCMIsNonInterleaved: false, AVSampleRateKey: sr, AVNumberOfChannelsKey: 2]
func tm(_ x: Double) -> CMTime { CMTime(seconds: x, preferredTimescale: 48000) }
func hut(_ ten: String, _ r: AVAssetReader, _ o: AVAssetReaderOutput, _ t0: Double) {
  let t1 = now(); guard r.startReading() else { print(ten, "HONG", r.error?.localizedDescription ?? ""); return }; let t2 = now(); var n = 0, k = 0, f = 0.0, lau = 0.0, tr = now(), s = 0.0
  while let sb = o.copyNextSampleBuffer() { let t = now(); if k == 0 { f = t - t2 }; lau = max(lau, t - tr); tr = t; k += 1; n += CMSampleBufferGetNumSamples(sb)
    if let bb = CMSampleBufferGetDataBuffer(sb) { let m = CMBlockBufferGetDataLength(bb); var raw = [Float](repeating: 0, count: m / 4); _ = raw.withUnsafeMutableBytes { CMBlockBufferCopyDataBytes(bb, atOffset: 0, dataLength: m, destination: $0.baseAddress!) }; for x in stride(from: 0, to: raw.count, by: 97) { s += Double(raw[x] * raw[x]) } } }
  print(ten, "| dung", Int((t1 - t0) * 1000), "mo", Int((t2 - t1) * 1000), "khuc dau", Int(f * 1000), "| doc", String(format: "%.1f", Double(n) / sr), "giay tieng mat", Int((now() - t2) * 1000), "ms,", k, "khuc, cho lau nhat", Int(lau * 1000), "| manh", String(format: "%.3f", (s / max(1, Double(n * 2) / 97)).squareRoot()), r.status == .failed ? "LOI \(r.error?.localizedDescription ?? "")" : "") }
func ghep(_ ten: String, _ L: [Item], _ al: AVAudioTimePitchAlgorithm) {
  let t0 = now(), a = AVURLAsset(url: u), c = AVMutableComposition(), tr = c.addMutableTrack(withMediaType: .audio, preferredTrackID: kCMPersistentTrackID_Invalid)!
  guard let s = a.tracks(withMediaType: .audio).first else { print(ten, "khong co tieng"); return }
  for x in L { let r = CMTimeRange(start: tm(x.a), end: tm(x.b)); try! tr.insertTimeRange(r, of: s, at: tm(x.at)); if abs(x.dur - (x.b - x.a)) > 0.004 { tr.scaleTimeRange(CMTimeRange(start: tm(x.at), duration: r.duration), toDuration: tm(x.dur)) } }
  let r = try! AVAssetReader(asset: c), o = AVAssetReaderAudioMixOutput(audioTracks: [tr], audioSettings: set); o.audioTimePitchAlgorithm = al; o.alwaysCopiesSampleData = false; r.add(o); r.timeRange = CMTimeRange(start: .zero, end: c.duration); hut(ten, r, o, t0) }
func rieng(_ ten: String, _ x: Item) {
  let t0 = now(), a = AVURLAsset(url: u); guard let s = a.tracks(withMediaType: .audio).first else { return }
  let r = try! AVAssetReader(asset: a), o = AVAssetReaderTrackOutput(track: s, outputSettings: set); o.alwaysCopiesSampleData = false; r.add(o); r.timeRange = CMTimeRange(start: tm(x.a), end: tm(x.b)); hut(ten, r, o, t0) }
let thang = [Item(url: u, a: 1, b: 4, at: 0, dur: 3), Item(url: u, a: 5, b: 9, at: 3, dur: 4), Item(url: u, a: 12, b: 17, at: 7, dur: 5)]
let nhanh = [Item(url: u, a: 1, b: 4, at: 0, dur: 3), Item(url: u, a: 8, b: 11, at: 3, dur: 2), Item(url: u, a: 12, b: 17, at: 5, dur: 5)]
setvbuf(stdout, nil, _IONBF, 0)
for lan in 1...2 { print("LAN", lan); for x in thang { rieng("RIENG \(x.a)-\(x.b)", x) }; ghep("GHEP 1x spectral", thang, .spectral); ghep("GHEP 1x varispeed", thang, .varispeed); ghep("GHEP 1,5x spectral", nhanh, .spectral); ghep("GHEP 1,5x timeDomain", nhanh, .timeDomain); ghep("GHEP 1,5x varispeed", nhanh, .varispeed) }
