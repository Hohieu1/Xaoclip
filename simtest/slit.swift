import AVFoundation
import CoreGraphics
import ImageIO
// cat dai dong thoi gian cua tung khung hinh quanh luc cham nut (moc trang chuyen do), xep chong len nhau de nhin co nhay hinh khong
let url = URL(fileURLWithPath: CommandLine.arguments[1]), yf = Double(CommandLine.arguments[2])!
let a = AVURLAsset(url: url)
guard let v = a.tracks(withMediaType: .video).first, let r = try? AVAssetReader(asset: a) else { print("SLIT khong doc duoc"); exit(1) }
let o = AVAssetReaderTrackOutput(track: v, outputSettings: [kCVPixelBufferPixelFormatTypeKey as String: kCVPixelFormatType_32BGRA]); r.add(o); r.startReading()
struct K { var t: Double; var im: [UInt8] }
let W = 390, H = 26; var truoc: [K] = [], cum: [[K]] = [], con = 0, cu = false, n = 0, moc = 0.0
while let sb = o.copyNextSampleBuffer() {
  guard let pb = CMSampleBufferGetImageBuffer(sb) else { continue }; n += 1
  let t = CMSampleBufferGetPresentationTimeStamp(sb).seconds
  CVPixelBufferLockBaseAddress(pb, .readOnly); let q = CVPixelBufferGetBaseAddress(pb)!.assumingMemoryBound(to: UInt8.self), s = CVPixelBufferGetBytesPerRow(pb), w = CVPixelBufferGetWidth(pb), h = CVPixelBufferGetHeight(pb)
  if n == 1 { print("SLIT cỡ", w, h) }
  let m = q + Int(0.007 * Double(h)) * s + Int(0.3 * Double(w)) * 4, dd = m[2] > 170 && m[1] < 100 && m[0] < 100
  let hh = Int(56.0 / 874 * Double(h)), y0 = Int(yf * Double(h)) - hh / 2; var im = [UInt8](repeating: 0, count: W * H * 3)
  for y in 0..<H { let l = q + min(h - 1, max(0, y0 + y * hh / H)) * s; for x in 0..<W { let p = l + (x * w / W) * 4, k = (y * W + x) * 3; im[k] = p[2]; im[k + 1] = p[1]; im[k + 2] = p[0] } }
  CVPixelBufferUnlockBaseAddress(pb, .readOnly)
  if dd && !cu && cum.count < 9 { cum.append(truoc); con = 44 }
  cu = dd; if con > 0 { cum[cum.count - 1].append(K(t: t, im: im)); con -= 1 }
  truoc.append(K(t: t, im: im)); if truoc.count > 14 { truoc.removeFirst() }
}
print("SLIT tổng", n, "khung,", cum.count, "lần chạm")
for (i, c) in cum.enumerated() {
  let k0 = min(14, c.count - 1), t0 = c[k0].t; print("SLITT", i, c.map { String(Int(($0.t - t0) * 1000)) }.joined(separator: " "))
  // lech so voi khung cuoi
  let e = c.last!.im; print("SLITD", i, c.map { x in var d = 0; for j in stride(from: 0, to: e.count, by: 7) { d += abs(Int(x.im[j]) - Int(e[j])) }; return String(d * 7 / e.count) }.joined(separator: " "))
  if i > 3 { continue }
  let L = (H + 2) * c.count; var b = [UInt8](repeating: 90, count: W * L * 4); for (n, k) in c.enumerated() { for y in 0..<H { for x in 0..<W { let p = ((n * (H + 2) + y) * W + x) * 4, z = (y * W + x) * 3; b[p] = k.im[z]; b[p + 1] = k.im[z + 1]; b[p + 2] = k.im[z + 2]; b[p + 3] = 255 } } }
  b.withUnsafeMutableBytes { u in let g = CGContext(data: u.baseAddress, width: W, height: L, bitsPerComponent: 8, bytesPerRow: W * 4, space: CGColorSpaceCreateDeviceRGB(), bitmapInfo: CGImageAlphaInfo.noneSkipLast.rawValue)!
    let d = CGImageDestinationCreateWithURL(URL(fileURLWithPath: "slit\(i).jpg") as CFURL, "public.jpeg" as CFString, 1, nil)!; CGImageDestinationAddImage(d, g.makeImage()!, [kCGImageDestinationLossyCompressionQuality: 0.6] as CFDictionary); CGImageDestinationFinalize(d) }
}
