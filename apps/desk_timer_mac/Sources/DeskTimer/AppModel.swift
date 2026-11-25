// État de l'app : minuteur appairé, synchronisation et appairage.
import AppKit
import Combine
import CryptoKit
import EventKit
import Foundation
import ServiceManagement

@MainActor
final class AppModel: ObservableObject {
    struct PairedDevice: Codable, Equatable {
        let id: String
        var name: String
    }

    enum SyncStatus: Equatable {
        case idle, searching, syncing, synced(Date), needsPairing, failed(String)
    }

    enum PairingStep: Equatable {
        case contacting, confirm(code: Int), done, declined, timedOut, failed
    }

    let calendar = CalendarSource()
    let browser = DeviceBrowser()

    @Published private(set) var paired: PairedDevice? {
        didSet { UserDefaults.standard.set(try? JSONEncoder().encode(paired), forKey: "pairedDevice") }
    }
    @Published private(set) var status: SyncStatus = .idle
    @Published var pairing: (device: TimerDevice, step: PairingStep)?
    @Published var openAtLogin: Bool = SMAppService.mainApp.status == .enabled {
        didSet { setOpenAtLogin(openAtLogin) }
    }

    private var bag = Set<AnyCancellable>()
    private var timer: Timer?
    private var pairingTask: Task<Void, Never>?
    private var syncTask: Task<Void, Never>?
    private var syncAgain = false

    init() {
        if let data = UserDefaults.standard.data(forKey: "pairedDevice") {
            paired = try? JSONDecoder().decode(PairedDevice.self, from: data)
        }
        browser.start()
        // Changements de calendrier, de sélection d'agendas, ou minuteur qui réapparaît : on renvoie.
        NotificationCenter.default.publisher(for: .EKEventStoreChanged)
            .debounce(for: .seconds(2), scheduler: RunLoop.main)
            .sink { [weak self] _ in self?.calendar.reloadCalendars(); self?.syncNow() }
            .store(in: &bag)
        calendar.$excluded.dropFirst().debounce(for: .seconds(1), scheduler: RunLoop.main)
            .sink { [weak self] _ in self?.syncNow() }.store(in: &bag)
        browser.$devices.removeDuplicates().sink { [weak self] _ in self?.syncNow() }.store(in: &bag)
        NSWorkspace.shared.notificationCenter.publisher(for: NSWorkspace.didWakeNotification)
            .sink { [weak self] _ in self?.syncNow() }.store(in: &bag)
        // Toutes les 5 minutes : le jour change, et la carte a pu redémarrer.
        timer = Timer.scheduledTimer(withTimeInterval: 300, repeats: true) { [weak self] _ in
            Task { @MainActor in self?.syncNow() }
        }
        Task {
            if calendar.access == .unknown { await calendar.requestAccess() }
            syncNow()
        }
    }

    var pairedDevice: TimerDevice? {
        guard let paired else { return nil }
        return browser.devices.first { $0.id == paired.id }
    }

    // MARK: Synchronisation

    func syncNow() {
        guard let paired else { status = .idle; return }
        guard let device = pairedDevice else { status = .searching; return }
        guard let key = Keychain.load(deviceID: paired.id) else { status = .needsPairing; return }
        guard calendar.access == .granted else { status = .failed(String(localized: "Calendar access is off.")); return }
        // Un seul envoi à la fois : deux envois croisés arriveraient dans le désordre et la carte
        // refuserait le plus ancien. Une demande pendant un envoi est rejouée juste après.
        if syncTask != nil { syncAgain = true; return }
        let (slots, meetings, events) = calendar.todaySlots()
        let day = DateFormatter()
        day.calendar = Calendar(identifier: .gregorian)
        day.locale = Locale(identifier: "en_US_POSIX")  // chiffres latins, quel que soit le format du Mac
        day.dateFormat = "yyyy-MM-dd"
        let payload: [String: Any] = [
            "date": day.string(from: Date()), "slots": slots, "meetings": meetings, "events": events,
            "ts": Int64(Date().timeIntervalSince1970 * 1000),
        ]
        status = .syncing
        syncTask = Task {
            defer {
                syncTask = nil
                if syncAgain { syncAgain = false; syncNow() }
            }
            do {
                let plain = try JSONSerialization.data(withJSONObject: payload, options: .withoutEscapingSlashes)
                let body = Data(try AgendaSeal.seal(plain, key: key).utf8)
                let r = try await DeviceHTTP.request(device.endpoint, method: "POST", path: "/api/agenda", body: body)
                switch r.status {
                case 200: status = .synced(Date())
                case 401: status = .needsPairing
                case 409: status = .failed(String(localized: "The timer's clock and this Mac's clock disagree."))
                default: status = .failed(String(localized: "The timer refused the update."))
                }
            } catch {
                status = .failed(String(localized: "The timer did not answer."))
            }
        }
    }

    // MARK: Appairage

    func pair(with device: TimerDevice) {
        pairingTask?.cancel()
        pairing = (device, .contacting)
        pairingTask = Task { await runPairing(device) }
    }

    func cancelPairing() {
        pairingTask?.cancel()
        pairing = nil
    }

    private func runPairing(_ device: TimerDevice) async {
        let session = PairingSession()
        let pub = session.publicKey.base64EncodedString()
        // Le nom s'affiche sur la carte : sans guillemets ni barres obliques, qui casseraient le JSON.
        let macName = String((Host.current().localizedName ?? "Mac").filter { $0 != "\"" && $0 != "\\" }.prefix(30))
        // Sans échapper « / » : la carte lit la clé base64 telle quelle.
        let start = try? JSONSerialization.data(withJSONObject: ["pub": pub, "name": macName], options: .withoutEscapingSlashes)
        guard let start,
              let r = try? await DeviceHTTP.request(device.endpoint, method: "POST", path: "/api/pair/start", body: start),
              r.status == 200, let devPub = (r.json["pub"] as? String).flatMap({ Data(base64Encoded: $0) }),
              let id = r.json["id"] as? String,
              let (key, code) = try? session.complete(devicePublicKey: devPub)
        else { return update(.failed) }
        update(.confirm(code: code))

        let status = try? JSONSerialization.data(withJSONObject: ["pub": pub], options: .withoutEscapingSlashes)
        let deadline = Date().addingTimeInterval(120)
        while !Task.isCancelled, Date() < deadline {
            try? await Task.sleep(for: .seconds(1))
            guard let status,
                  let s = try? await DeviceHTTP.request(device.endpoint, method: "POST", path: "/api/pair/status", body: status)
            else { continue }
            switch s.json["state"] as? String {
            case "accepted":
                if let old = paired, old.id != id { Keychain.delete(deviceID: old.id) }
                Keychain.save(key, deviceID: id)
                paired = PairedDevice(id: id, name: device.name)
                update(.done)
                syncNow()
                return
            case "rejected": return update(.declined)
            case "none": return update(.timedOut)
            default: continue
            }
        }
        if !Task.isCancelled { update(.timedOut) }
    }

    private func update(_ step: PairingStep) {
        guard let current = pairing else { return }
        pairing = (current.device, step)
    }

    func forget() {
        if let paired { Keychain.delete(deviceID: paired.id) }
        paired = nil
        status = .idle
    }

    // MARK: Ouverture au démarrage

    private func setOpenAtLogin(_ on: Bool) {
        do {
            if on { try SMAppService.mainApp.register() } else { try SMAppService.mainApp.unregister() }
        } catch {
            NSLog("Ouverture au démarrage : \(error)")
        }
    }
}
