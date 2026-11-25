// Desk Timer : app de barre des menus, sans icône dans le Dock (LSUIElement).
import SwiftUI

@main
struct DeskTimerApp: App {
    @StateObject private var model = AppModel()

    var body: some Scene {
        MenuBarExtra {
            MenuContent().environmentObject(model)
        } label: {
            Image(systemName: menuSymbol)
        }

        Window(String(localized: "Desk Timer Settings"), id: "settings") {
            SettingsView(calendar: model.calendar, browser: model.browser).environmentObject(model)
        }
        .windowResizability(.contentSize)
    }

    private var menuSymbol: String {
        switch model.status {
        case .needsPairing, .failed: return "exclamationmark.circle"
        case .synced: return "circle.dashed.inset.filled"
        default: return "circle.dashed"
        }
    }
}
