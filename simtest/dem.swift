import AVFoundation
// doc ma vach tren hinh quay man hinh: khung nao THAT SU hien ra, dung bao lau, co den khong
let A = CommandLine.arguments, a = AVURLAsset(url: URL(fileURLWithPath: A[1])), k = A[2].split(separator: ",").compactMap { Double($0) }
guard k.count == 6, let v = a.tracks(withMediaType: .video).first, let r = try? AVAssetReader(asset: a) else { print("DEM khong doc duoc"); exit(1) }
let o = AVAssetReaderTrackOutput(track: v, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA]); r.add(o); r.startReading()
var L: [(Double, Int, Double)] = []
while let sb = o.copyNextSampleBuffer() { guard let pb = CMSampleBufferGetImageBuffer(sb) else { continue }
  let t = CMSampleBufferGetPresentationTimeStamp(sb).seconds; CVPixelBufferLockBaseAddress(pb, .readOnly); let q = CVPixelBufferGetBaseAddress(pb)!.assumingMemoryBound(to: UInt8.self), s = CVPixelBufferGetBytesPerRow(pb), w = Double(CVPixelBufferGetWidth(pb)), h = Double(CVPixelBufferGetHeight(pb)), kx = w / k[4], ky = h / k[5]
  func lum(_ u: Double, _ z: Double) -> Double { let x = Int(min(w - 1, max(0, (k[0] + u * k[2]) * kx))), y = Int(min(h - 1, max(0, (k[1] + z * k[3]) * ky))), p = y * s + x * 4; return (Double(q[p]) + Double(q[p + 1]) + Double(q[p + 2])) / 3 }
  var n = 0; for i in 0..<16 { if lum((Double(i) + 0.5) / 16, 0.5) > 125 { n |= 1 << i } }; var b = 0.0; for i in 0..<20 { b += lum((Double(i) + 0.5) / 20, 0.35) }; CVPixelBufferUnlockBaseAddress(pb, .readOnly); L.append((t, n, b / 20)) }
print("DEM tong", L.count, "khung quay,", String(format: "%.1f", L.last?.0 ?? 0), "giay")
// chia theo giay: so hinh khac nhau, lau nhat dung mot hinh, den
var i = 0; var rows: [String] = []; let T = Int(L.last?.0 ?? 0)
for s in 0...max(0, T) { var ch = 0, den = 0.0, dung = 0.0, last = -1, at = 0.0; var j = i; while j < L.count, L[j].0 < Double(s + 1) { if L[j].1 != last { if last >= 0 { ch += 1 }; last = L[j].1; at = L[j].0 }; dung = max(dung, L[j].0 - at); if L[j].2 < 6 { den += j + 1 < L.count ? L[j + 1].0 - L[j].0 : 0 }; j += 1 }; i = j; rows.append("\(ch)/\(Int(dung * 1000))\(den > 0.02 ? "/DEN\(Int(den * 1000))" : "")") }
for c in stride(from: 0, to: rows.count, by: 20) { print("DEM s\(c):", rows[c..<min(rows.count, c + 20)].joined(separator: " ")) }
