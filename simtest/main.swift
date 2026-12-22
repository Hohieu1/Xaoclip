import UIKit
import WebKit
final class Vc: UIViewController, WKScriptMessageHandler {
    let h = MediaScheme()
    func userContentController(_ u: WKUserContentController, didReceive m: WKScriptMessage) { print("JS", m.body); fflush(stdout); if "\(m.body)" == "DONE" { exit(0) } }
    override func viewDidLoad() {
        super.viewDidLoad()
        try? FileManager.default.removeItem(at: Store.url("src:abc", "bin"))
        try! FileManager.default.copyItem(at: Bundle.main.url(forResource: "long", withExtension: "mov")!, to: Store.url("src:abc", "bin"))
        let c = WKWebViewConfiguration(); c.allowsInlineMediaPlayback = true; c.mediaTypesRequiringUserActionForPlayback = []
        c.setURLSchemeHandler(h, forURLScheme: MediaScheme.scheme); c.userContentController.add(self, name: "log")
        let w = WKWebView(frame: view.bounds, configuration: c); view.addSubview(w)
        MediaServer.shared.log = { print("REQ http", $0); fflush(stdout) }
        MediaServer.shared.start { b in print("JS cong", b ?? "HONG"); fflush(stdout)
        c.userContentController.addUserScript(WKUserScript(source: "window.HB='\(b ?? "")'", injectionTime: .atDocumentStart, forMainFrameOnly: true))
        let u = Bundle.main.url(forResource: "index", withExtension: "html")!; w.loadFileURL(u, allowingReadAccessTo: u.deletingLastPathComponent()) }
        DispatchQueue.main.asyncAfter(deadline: .now() + 420) { print("JS HET GIO"); fflush(stdout); exit(1) }
    }
}
final class D: UIResponder, UIApplicationDelegate { var window: UIWindow?
    func application(_ a: UIApplication, didFinishLaunchingWithOptions o: [UIApplication.LaunchOptionsKey: Any]?) -> Bool { window = UIWindow(frame: UIScreen.main.bounds); window!.rootViewController = Vc(); window!.makeKeyAndVisible(); return true } }
UIApplicationMain(CommandLine.argc, CommandLine.unsafeArgv, nil, NSStringFromClass(D.self))
