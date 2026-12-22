import Foundation
import AVFoundation
import AudioToolbox

/// Tách giọng nói bằng bộ "Sound Isolation" có sẵn của Apple (iOS 16+): chạy ngoài trình duyệt nên không tốn bộ nhớ của trang,
/// không phải tải thêm gì. Nhạc nền = tiếng gốc trừ đi giọng (đã canh khớp thời gian).
enum VoiceIso {
    static let q = DispatchQueue(label: "xc.voice.iso")
    static var desc: AudioComponentDescription {
        AudioComponentDescription(componentType: kAudioUnitType_Effect, componentSubType: 0x766f6973 /* 'vois' */,
                                  componentManufacturer: kAudioUnitManufacturer_Apple, componentFlags: 0, componentFlagsMask: 0)
    }
    static var available: Bool { var d = desc; return AudioComponentFindNext(nil, &d) != nil }

    struct Err: LocalizedError { let m: String; init(_ m: String) { self.m = m }; var errorDescription: String? { m } }

    /// trả về (độ trễ đã bù, số mẫu)
    @discardableResult
    static func split(_ input: URL, voice: URL, music: URL, progress: @escaping (Double) -> Void) throws -> Int {
        guard available else { throw Err("máy không có bộ tách giọng") }
        let file = try AVAudioFile(forReading: input)
        let fmt = file.processingFormat, total = file.length
        guard total > 0 else { throw Err("tiếng trống") }
        let eng = AVAudioEngine(), player = AVAudioPlayerNode(), fx = AVAudioUnitEffect(audioComponentDescription: desc)
        eng.attach(player); eng.attach(fx)
        eng.connect(player, to: fx, format: fmt); eng.connect(fx, to: eng.mainMixerNode, format: fmt)
        let cap: AVAudioFrameCount = 4096
        try eng.enableManualRenderingMode(.offline, format: fmt, maximumFrameCount: cap)
        AudioUnitSetParameter(fx.audioUnit, 1, kAudioUnitScope_Global, 0, 1, 0)   // tách: giọng nói
        AudioUnitSetParameter(fx.audioUnit, 0, kAudioUnitScope_Global, 0, 100, 0) // 100% đã tách
        try eng.start()
        player.scheduleFile(file, at: nil); player.play()
        defer { player.stop(); eng.stop() }

        let set: [String: Any] = [AVFormatIDKey: kAudioFormatLinearPCM, AVSampleRateKey: fmt.sampleRate, AVNumberOfChannelsKey: fmt.channelCount,
                                  AVLinearPCMBitDepthKey: 16, AVLinearPCMIsFloatKey: false, AVLinearPCMIsBigEndianKey: false]
        let raw = FileManager.default.temporaryDirectory.appendingPathComponent("iso-\(UUID().uuidString).wav")
        defer { try? FileManager.default.removeItem(at: raw) }
        let tail = AVAudioFramePosition(fmt.sampleRate * 0.5)
        do {
            let out = try AVAudioFile(forWriting: raw, settings: set, commonFormat: fmt.commonFormat, interleaved: fmt.isInterleaved)
            let buf = AVAudioPCMBuffer(pcmFormat: fmt, frameCapacity: cap)!
            var done: AVAudioFramePosition = 0, stuck = 0
            while done < total + tail {
                let n = AVAudioFrameCount(min(AVAudioFramePosition(cap), total + tail - done))
                switch try eng.renderOffline(n, to: buf) {
                case .success: try out.write(from: buf); done += AVAudioFramePosition(buf.frameLength); stuck = 0
                case .insufficientDataFromInputNode, .cannotDoInCurrentContext:
                    stuck += 1; if stuck > 200 { throw Err("bộ tách giọng bị treo") }; usleep(2000)
                default: throw Err("bộ tách giọng lỗi")
                }
                progress(min(0.85, Double(done) / Double(total) * 0.85))
            }
        }
        // đo độ trễ của bộ tách rồi ghi 2 tệp đã khớp giờ với hình
        let lag = try delay(input, raw)
        let a = try AVAudioFile(forReading: input), v = try AVAudioFile(forReading: raw)
        v.framePosition = AVAudioFramePosition(lag)
        let vo = try AVAudioFile(forWriting: voice, settings: set, commonFormat: fmt.commonFormat, interleaved: fmt.isInterleaved)
        let mo = try AVAudioFile(forWriting: music, settings: set, commonFormat: fmt.commonFormat, interleaved: fmt.isInterleaved)
        let N: AVAudioFrameCount = 65536
        let ba = AVAudioPCMBuffer(pcmFormat: fmt, frameCapacity: N)!, bv = AVAudioPCMBuffer(pcmFormat: fmt, frameCapacity: N)!
        while a.framePosition < total {
            try a.read(into: ba, frameCount: N); if ba.frameLength == 0 { break }
            bv.frameLength = 0
            if v.framePosition < v.length { try v.read(into: bv, frameCount: ba.frameLength) }
            let have = Int(bv.frameLength); bv.frameLength = ba.frameLength
            for c in 0..<Int(fmt.channelCount) {
                let x = ba.floatChannelData![c], y = bv.floatChannelData![c]
                for i in 0..<Int(ba.frameLength) { if i >= have { y[i] = 0 }; x[i] -= y[i] }
            }
            try vo.write(from: bv); try mo.write(from: ba)
            progress(0.85 + 0.15 * Double(a.framePosition) / Double(total))
        }
        return lag
    }

    /// tương quan chéo trên đoạn có giọng to nhất, tối đa 0.3 giây
    private static func delay(_ a: URL, _ b: URL) throws -> Int {
        let fa = try AVAudioFile(forReading: a), fb = try AVAudioFile(forReading: b), f = fa.processingFormat, sr = Int(f.sampleRate)
        let win = sr, step = sr, maxLag = sr * 3 / 10
        let buf = AVAudioPCMBuffer(pcmFormat: f, frameCapacity: AVAudioFrameCount(win + maxLag))!
        var best = 0.0, at = 0, pos = 0
        while pos + win < Int(fb.length) && pos < sr * 120 {
            fb.framePosition = AVAudioFramePosition(pos); try fb.read(into: buf, frameCount: AVAudioFrameCount(win))
            var e = 0.0; let p = buf.floatChannelData![0]; for i in stride(from: 0, to: Int(buf.frameLength), by: 4) { e += Double(p[i] * p[i]) }
            if e > best { best = e; at = pos }
            pos += step
        }
        guard best > 1e-3 else { return 0 }
        at = max(0, at - maxLag)
        fa.framePosition = AVAudioFramePosition(at); try fa.read(into: buf, frameCount: AVAudioFrameCount(win))
        let x = Array(UnsafeBufferPointer(start: buf.floatChannelData![0], count: Int(buf.frameLength)))
        fb.framePosition = AVAudioFramePosition(at); try fb.read(into: buf, frameCount: AVAudioFrameCount(win + maxLag))
        let y = Array(UnsafeBufferPointer(start: buf.floatChannelData![0], count: Int(buf.frameLength)))
        var bl = 0, bc = -Double.infinity
        func corr(_ l: Int, _ st: Int) -> Double { var s = 0.0, i = 0; while i < x.count && i + l < y.count { s += Double(x[i] * y[i + l]); i += st }; return s }
        for l in stride(from: 0, to: maxLag, by: 4) { let c = corr(l, 8); if c > bc { bc = c; bl = l } }
        let c0 = bl; bc = -Double.infinity
        for l in max(0, c0 - 8)...(c0 + 8) { let c = corr(l, 1); if c > bc { bc = c; bl = l } }
        return bl
    }
}
