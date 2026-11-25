// Menu de la barre des menus et fenêtre de réglages.
import SwiftUI

struct MenuContent: View {
    @EnvironmentObject var model: AppModel
    @Environment(\.openWindow) private var openWindow

    var body: some View {
        Text(statusLine)
        if let paired = model.paired {
            Text(String(format: String(localized: "Timer: %@"), paired.name))
        }
        Divider()
        Button(String(localized: "Sync now")) { model.syncNow() }
            .disabled(model.paired == nil)
        Button(String(localized: "Settings…")) {
            openWindow(id: "settings")
            NSApp.activate(ignoringOtherApps: true)
        }
        .keyboardShortcut(",")
        Divider()
        Button(String(localized: "Quit Desk Timer")) { NSApp.terminate(nil) }
            .keyboardShortcut("q")
    }

    private var statusLine: String {
        switch model.status {
        case .idle: return model.paired == nil ? String(localized: "Not paired yet") : String(localized: "Ready")
        case .searching: return String(localized: "Looking for your timer…")
        case .syncing: return String(localized: "Syncing…")
        case .synced(let date):
            return String(format: String(localized: "Synced at %@"), date.formatted(date: .omitted, time: .shortened))
        case .needsPairing: return String(localized: "Pair the timer again")
        case .failed(let why): return why
        }
    }
}

struct SettingsView: View {
    @EnvironmentObject var model: AppModel
    @ObservedObject var calendar: CalendarSource
    @ObservedObject var browser: DeviceBrowser

    var body: some View {
        Form {
            Section(String(localized: "Timer")) {
                if let paired = model.paired {
                    LabeledContent(String(localized: "Paired with")) { Text(paired.name) }
                    // Le minuteur a oublié ce Mac : on peut l'appairer de nouveau sans l'oublier d'abord.
                    if case .needsPairing = model.status, let device = model.pairedDevice {
                        Button(String(localized: "Pair")) { model.pair(with: device) }
                    }
                    Button(String(localized: "Forget this timer"), role: .destructive) { model.forget() }
                }
                let others = browser.devices.filter { $0.id != model.paired?.id }
                if others.isEmpty && model.paired == nil {
                    Text(String(localized: "No timer found on this network. Check that it is on the same Wi-Fi as this Mac."))
                        .foregroundStyle(.secondary)
                }
                ForEach(others) { device in
                    LabeledContent(device.name) {
                        Button(String(localized: "Pair")) { model.pair(with: device) }
                    }
                }
            }

            Section(String(localized: "Calendars")) {
                switch calendar.access {
                case .granted:
                    ForEach(calendar.calendars) { cal in
                        Toggle(isOn: Binding(
                            get: { !calendar.excluded.contains(cal.id) },
                            set: { on in
                                if on { calendar.excluded.remove(cal.id) } else { calendar.excluded.insert(cal.id) }
                            })) {
                            HStack(spacing: 6) {
                                Circle().fill(Color(cgColor: cal.color)).frame(width: 9, height: 9)
                                Text(cal.title)
                                Text(cal.account).foregroundStyle(.secondary)
                            }
                        }
                    }
                case .unknown:
                    Button(String(localized: "Allow calendar access")) { Task { await calendar.requestAccess() } }
                case .denied:
                    Text(String(localized: "Calendar access is off. Allow Desk Timer in System Settings › Privacy & Security › Calendars."))
                        .foregroundStyle(.secondary)
                    Button(String(localized: "Open System Settings")) {
                        NSWorkspace.shared.open(URL(string: "x-apple.systempreferences:com.apple.preference.security?Privacy_Calendars")!)
                    }
                }
            }

            Section {
                Toggle(String(localized: "Open at login"), isOn: $model.openAtLogin)
            } footer: {
                Text(String(localized: "Only the start and end times of your meetings between 8 am and 8 pm are sent, encrypted with a key shared with your timer alone. No titles, no names, no attendees. Nothing on this Mac listens to the network."))
                    .foregroundStyle(.secondary)
                    .font(.footnote)
            }
        }
        .formStyle(.grouped)
        .frame(width: 460)
        .frame(minHeight: 420)
        .sheet(isPresented: Binding(get: { model.pairing != nil }, set: { if !$0 { model.cancelPairing() } })) {
            PairingSheet().environmentObject(model)
        }
        .onAppear { calendar.refreshAccess() }
    }
}

struct PairingSheet: View {
    @EnvironmentObject var model: AppModel

    var body: some View {
        VStack(spacing: 16) {
            if let pairing = model.pairing {
                Text(String(format: String(localized: "Pairing with %@"), pairing.device.name)).font(.headline)
                switch pairing.step {
                case .contacting:
                    ProgressView()
                case .confirm(let code):
                    Text(code.pairingCode)
                        .font(.system(size: 44, weight: .light, design: .rounded))
                        .monospacedDigit()
                    Text(String(localized: "Check that the timer shows the same code, then tap Pair on the timer."))
                        .multilineTextAlignment(.center)
                        .foregroundStyle(.secondary)
                    ProgressView().controlSize(.small)
                case .done:
                    Label(String(localized: "Paired. Your meetings now appear on the timer."), systemImage: "checkmark.circle.fill")
                        .foregroundStyle(.green)
                case .declined:
                    Text(String(localized: "Pairing was declined on the timer."))
                case .timedOut:
                    Text(String(localized: "No answer from the timer. Try again."))
                case .failed:
                    Text(String(localized: "The timer could not be reached, or is already pairing with another Mac."))
                }
                Button(pairing.step == .done ? String(localized: "Done") : String(localized: "Cancel")) {
                    model.cancelPairing()
                }
                .keyboardShortcut(.defaultAction)
            }
        }
        .padding(28)
        .frame(width: 360)
    }
}
