import Foundation
import AVFoundation
let d = URL(fileURLWithPath: ".")
print("available", VoiceIso.available)
let fx = AVAudioUnitEffect(audioComponentDescription: VoiceIso.desc)
for p in fx.auAudioUnit.parameterTree?.allParameters ?? [] { print("param", p.address, p.displayName, p.minValue, p.maxValue, p.value, p.valueStrings ?? []) }
let t = Date()
let lag = try VoiceIso.split(d.appendingPathComponent("mix.wav"), voice: d.appendingPathComponent("v.wav"), music: d.appendingPathComponent("m.wav")) { _ in }
print("lag", lag, "sec", Date().timeIntervalSince(t))
