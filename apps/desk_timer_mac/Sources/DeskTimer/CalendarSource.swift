// Lecture du calendrier : les demi-heures occupées de 8 h à 20 h pour aujourd'hui.
//
// Seuls comptent les rendez-vous qui occupent l'agenda : pas les journées entières, ni ceux marqués
// « disponible », ni les annulés, ni les invitations refusées. Les titres ne sortent jamais du Mac.
import EventKit
import Foundation

@MainActor
final class CalendarSource: ObservableObject {
    struct CalendarInfo: Identifiable {
        let id: String
        let title: String
        let account: String
        let color: CGColor
    }

    enum Access { case unknown, granted, denied }

    let store = EKEventStore()
    @Published private(set) var access: Access = .unknown
    @Published private(set) var calendars: [CalendarInfo] = []
    @Published var excluded: Set<String> {
        didSet { UserDefaults.standard.set(Array(excluded), forKey: "excludedCalendars") }
    }

    static let dayStart = 8 * 60
    static let slotCount = 24

    init() {
        excluded = Set(UserDefaults.standard.stringArray(forKey: "excludedCalendars") ?? [])
        refreshAccess()
    }

    func refreshAccess() {
        switch EKEventStore.authorizationStatus(for: .event) {
        case .fullAccess: access = .granted
        case .denied, .restricted, .writeOnly: access = .denied
        default: access = .unknown
        }
        if access == .granted { reloadCalendars() }
    }

    func requestAccess() async {
        let granted = (try? await store.requestFullAccessToEvents()) ?? false
        access = granted ? .granted : .denied
        if granted { reloadCalendars() }
    }

    func reloadCalendars() {
        let isFirstRun = UserDefaults.standard.object(forKey: "excludedCalendars") == nil
        calendars = store.calendars(for: .event)
            .map { CalendarInfo(id: $0.calendarIdentifier, title: $0.title, account: $0.source.title, color: $0.cgColor) }
            .sorted { ($0.account, $0.title) < ($1.account, $1.title) }
        // Premier lancement : anniversaires et jours fériés ne comptent pas.
        if isFirstRun {
            excluded = Set(store.calendars(for: .event)
                .filter { $0.type == .birthday || $0.isSubscribed }
                .map(\.calendarIdentifier))
        }
    }

    /// Une lettre par demi-heure de 8 h à 20 h : « m » occupé, « . » libre.
    func todaySlots(now: Date = Date()) -> (slots: String, events: Int) {
        guard access == .granted else { return (String(repeating: ".", count: Self.slotCount), 0) }
        let cal = Calendar.current
        let start = cal.startOfDay(for: now)
        let end = cal.date(byAdding: .day, value: 1, to: start)!
        let chosen = store.calendars(for: .event).filter { !excluded.contains($0.calendarIdentifier) }
        guard !chosen.isEmpty else { return (String(repeating: ".", count: Self.slotCount), 0) }
        let events = store.events(matching: store.predicateForEvents(withStart: start, end: end, calendars: chosen))
            .filter(Self.isBusy)
        var busy = Array(repeating: false, count: Self.slotCount)
        func minute(_ d: Date) -> Int {
            let c = cal.dateComponents([.hour, .minute], from: d)
            return (c.hour ?? 0) * 60 + (c.minute ?? 0)
        }
        for e in events {
            let from = e.startDate < start ? 0 : minute(e.startDate)
            let to = e.endDate >= end ? 24 * 60 : minute(e.endDate)
            for i in 0..<Self.slotCount {
                let a = Self.dayStart + i * 30
                if from < a + 30 && to > a { busy[i] = true }
            }
        }
        return (String(busy.map { $0 ? "m" : "." }), events.count)
    }

    static func isBusy(_ e: EKEvent) -> Bool {
        if e.isAllDay || e.availability == .free || e.status == .canceled { return false }
        if let me = e.attendees?.first(where: { $0.isCurrentUser }), me.participantStatus == .declined { return false }
        return true
    }
}
