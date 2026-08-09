import AppKit

final class AppDelegate: NSObject, NSApplicationDelegate {
    private var window: NSWindow!
    private let auCheckbox = NSButton(checkboxWithTitle: "Audio Unit (AU)", target: nil, action: nil)
    private let vst3Checkbox = NSButton(checkboxWithTitle: "VST3", target: nil, action: nil)
    private let clapCheckbox = NSButton(checkboxWithTitle: "CLAP", target: nil, action: nil)

    func applicationDidFinishLaunching(_ notification: Notification) {
        NSApp.setActivationPolicy(.regular)
        buildWindow()
        NSApp.activate(ignoringOtherApps: true)
    }

    func applicationShouldTerminateAfterLastWindowClosed(_ sender: NSApplication) -> Bool {
        true
    }

    private func buildWindow() {
        window = NSWindow(
            contentRect: NSRect(x: 0, y: 0, width: 500, height: 360),
            styleMask: [.titled, .closable],
            backing: .buffered,
            defer: false)
        window.title = "Uninstall allpassphase"
        window.center()
        window.isReleasedWhenClosed = false

        let title = NSTextField(labelWithString: "Uninstall allpassphase")
        title.font = .systemFont(ofSize: 24, weight: .semibold)
        title.alignment = .center

        let subtitle = NSTextField(wrappingLabelWithString: "Select the plug-in formats to remove. User presets will be kept.")
        subtitle.font = .systemFont(ofSize: 14)
        subtitle.textColor = .secondaryLabelColor
        subtitle.alignment = .center

        for checkbox in [auCheckbox, vst3Checkbox, clapCheckbox] {
            checkbox.state = .on
            checkbox.font = .systemFont(ofSize: 15)
        }

        let choices = NSStackView(views: [auCheckbox, vst3Checkbox, clapCheckbox])
        choices.orientation = .vertical
        choices.alignment = .leading
        choices.spacing = 12

        let cancelButton = NSButton(title: "Cancel", target: self, action: #selector(cancel))
        cancelButton.bezelStyle = .rounded
        cancelButton.keyEquivalent = "\u{1b}"

        let uninstallButton = NSButton(title: "Uninstall", target: self, action: #selector(uninstall))
        uninstallButton.bezelStyle = .rounded
        uninstallButton.keyEquivalent = "\r"

        let buttons = NSStackView(views: [cancelButton, uninstallButton])
        buttons.orientation = .horizontal
        buttons.alignment = .centerY
        buttons.spacing = 12

        let content = NSStackView(views: [title, subtitle, choices, buttons])
        content.orientation = .vertical
        content.alignment = .centerX
        content.spacing = 22
        content.translatesAutoresizingMaskIntoConstraints = false

        guard let contentView = window.contentView else { return }
        contentView.addSubview(content)
        NSLayoutConstraint.activate([
            content.leadingAnchor.constraint(equalTo: contentView.leadingAnchor, constant: 48),
            content.trailingAnchor.constraint(equalTo: contentView.trailingAnchor, constant: -48),
            content.centerYAnchor.constraint(equalTo: contentView.centerYAnchor),
            subtitle.widthAnchor.constraint(equalTo: content.widthAnchor),
            choices.widthAnchor.constraint(equalToConstant: 220)
        ])

        window.makeKeyAndOrderFront(nil)
    }

    @objc private func cancel() {
        NSApp.terminate(nil)
    }

    @objc private func uninstall() {
        var formats: [String] = []
        if auCheckbox.state == .on { formats.append("au") }
        if vst3Checkbox.state == .on { formats.append("vst3") }
        if clapCheckbox.state == .on { formats.append("clap") }

        guard !formats.isEmpty else {
            showAlert(title: "Nothing selected", message: "Select at least one plug-in format to remove.", style: .warning)
            return
        }

        guard let scriptURL = Bundle.main.url(forResource: "uninstall-root", withExtension: "sh") else {
            showAlert(title: "Uninstaller error", message: "The uninstall script is missing.", style: .critical)
            return
        }

        let command = (["/bin/sh", scriptURL.path] + formats)
            .map(shellQuote)
            .joined(separator: " ")
        let appleScriptSource = "do shell script \(appleScriptLiteral(command)) with administrator privileges"
        var error: NSDictionary?
        NSAppleScript(source: appleScriptSource)?.executeAndReturnError(&error)

        if let error {
            let number = error["NSAppleScriptErrorNumber"] as? Int
            if number == -128 { return }
            let message = (error["NSAppleScriptErrorMessage"] as? String) ?? "The selected plug-ins could not be removed."
            showAlert(title: "Uninstall failed", message: message, style: .critical)
            return
        }

        showAlert(title: "Uninstall complete", message: "The selected allpassphase plug-in formats were removed.", style: .informational)
        NSApp.terminate(nil)
    }

    private func showAlert(title: String, message: String, style: NSAlert.Style) {
        let alert = NSAlert()
        alert.messageText = title
        alert.informativeText = message
        alert.alertStyle = style
        alert.addButton(withTitle: "OK")
        alert.runModal()
    }

    private func shellQuote(_ value: String) -> String {
        "'" + value.replacingOccurrences(of: "'", with: "'\"'\"'") + "'"
    }

    private func appleScriptLiteral(_ value: String) -> String {
        "\"" + value
            .replacingOccurrences(of: "\\", with: "\\\\")
            .replacingOccurrences(of: "\"", with: "\\\"") + "\""
    }
}

@main
enum UninstallerMain {
    static func main() {
        let application = NSApplication.shared
        let delegate = AppDelegate()
        application.delegate = delegate
        application.run()
    }
}
