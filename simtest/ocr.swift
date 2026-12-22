import Foundation
import Vision
import AppKit
var all: [String: [[Any]]] = [:]
for f in CommandLine.arguments.dropFirst() {
  guard let i = NSImage(contentsOfFile: f)?.cgImage(forProposedRect: nil, context: nil, hints: nil) else { continue }
  let r = VNRecognizeTextRequest(); r.recognitionLevel = .accurate; r.usesLanguageCorrection = false; r.minimumTextHeight = 0.008
  let ok = (try? r.supportedRecognitionLanguages()) ?? []; let w = ["vi-VT", "vi-VN", "en-US"].filter { ok.contains($0) }; if all.isEmpty { FileHandle.standardError.write("NGON NGU \(ok) DUNG \(w)\n".data(using: .utf8)!) }
  if !w.isEmpty { r.recognitionLanguages = w }
  try? VNImageRequestHandler(cgImage: i, options: [:]).perform([r])
  all[(f as NSString).lastPathComponent] = (r.results ?? []).compactMap { x in guard let t = x.topCandidates(1).first else { return nil }; let b = x.boundingBox; return [t.string, Double(t.confidence), Double(b.minX), Double(1 - b.maxY), Double(b.width), Double(b.height)] }
}
print("MACOCR " + String(data: try! JSONSerialization.data(withJSONObject: all), encoding: .utf8)!)
