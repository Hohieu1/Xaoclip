import AVFoundation
// noi doan mau 8 giay thanh video hon 4 phut, khong nen lai
let src = AVURLAsset(url: URL(fileURLWithPath: CommandLine.arguments[1])), out = URL(fileURLWithPath: CommandLine.arguments[2])
let c = AVMutableComposition(), t = c.addMutableTrack(withMediaType: .video, preferredTrackID: kCMPersistentTrackID_Invalid)!, v = src.tracks(withMediaType: .video)[0]
t.preferredTransform = v.preferredTransform; let one = CMTimeRange(start: .zero, duration: CMTime(value: 240, timescale: 30))
for i in 0..<32 { try! t.insertTimeRange(one, of: v, at: CMTime(value: CMTimeValue(240 * i), timescale: 30)) }
try? FileManager.default.removeItem(at: out)
let e = AVAssetExportSession(asset: c, presetName: AVAssetExportPresetPassthrough)!; e.outputURL = out; e.outputFileType = .mov; let g = DispatchSemaphore(value: 0); e.exportAsynchronously { g.signal() }; g.wait()
let k = AVURLAsset(url: out); print("noi xong", e.status.rawValue, e.error?.localizedDescription ?? "", k.duration.seconds, k.tracks(withMediaType: .video)[0].naturalSize, k.tracks(withMediaType: .video)[0].preferredTransform, k.tracks(withMediaType: .video)[0].nominalFrameRate)
exit(e.status == .completed ? 0 : 1)
