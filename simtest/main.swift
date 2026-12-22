import AppKit
import WebKit
final class L: NSObject, WKScriptMessageHandler { func userContentController(_ u: WKUserContentController, didReceive m: WKScriptMessage) { print("JS", m.body); fflush(stdout); if "\(m.body)" == "DONE" { exit(0) } } }
let app = NSApplication.shared; app.setActivationPolicy(.regular)
let win = NSWindow(contentRect: NSRect(x: 50, y: 50, width: 400, height: 700), styleMask: [.titled], backing: .buffered, defer: false)
let res = URL(fileURLWithPath: FileManager.default.currentDirectoryPath).appendingPathComponent("simtest")
try? FileManager.default.removeItem(at: Store.url("src:abc", "bin"))
try! FileManager.default.copyItem(at: res.appendingPathComponent("long.mov"), to: Store.url("src:abc", "bin"))
MediaServer.shared.log = { print("REQ http", $0); fflush(stdout) }
MediaServer.shared.start { b in
    print("JS cong", b ?? "HONG")
    let c = WKWebViewConfiguration(); c.mediaTypesRequiringUserActionForPlayback = []; c.userContentController.add(L(), name: "log")
    c.userContentController.addUserScript(WKUserScript(source: "window.HB='\(b ?? "")'", injectionTime: .atDocumentStart, forMainFrameOnly: true))
    let w = WKWebView(frame: win.contentView!.bounds, configuration: c); win.contentView!.addSubview(w); win.makeKeyAndOrderFront(nil); app.activate(ignoringOtherApps: true)
    let u = res.appendingPathComponent("web/index.html"); w.loadFileURL(u, allowingReadAccessTo: u.deletingLastPathComponent())
}
DispatchQueue.main.asyncAfter(deadline: .now() + 300) { print("JS HET GIO"); exit(1) }
app.run()
