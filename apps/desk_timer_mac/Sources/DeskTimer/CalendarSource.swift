// Lecture du calendrier : les rendez-vous de 8 h à 20 h pour aujourd'hui, en demi-heures occupées
// et en heures exactes.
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

    /// Une lettre par demi-heure de 8 h à 20 h : « m » occupé, « . » libre ; et les rendez-vous
    /// exacts, « 660-720,720-780 » en minutes depuis minuit, pour que la carte sépare deux
    /// rendez-vous qui se suivent et lance chaque minuteur à la bonne minute.
    func todaySlots(now: Date = Date()) -> (slots: String, meetings: String, events: Int) {
        let empty = (String(repeating: ".", count: Self.slotCount), "", 0)
        guard access == .granted else { return empty }
        let cal = Calendar.current
        let start = cal.startOfDay(for: now)
        let end = cal.date(byAdding: .day, value: 1, to: start)!
        let chosen = store.calendars(for: .event).filter { !excluded.contains($0.calendarIdentifier) }
        guard !chosen.isEmpty else { return empty }
        let events = store.events(matching: store.predicateForEvents(withStart: start, end: end, calendars: chosen))
            .filter(Self.isBusy)
        var busy = Array(repeating: false, count: Self.slotCount)
        func minute(_ d: Date) -> Int {
            let c = cal.dateComponents([.hour, .minute], from: d)
            return (c.hour ?? 0) * 60 + (c.minute ?? 0)
        }
        var spans: [(from: Int, to: Int)] = []
        for e in events {
            let from = e.startDate < start ? 0 : minute(e.startDate)
            let to = e.endDate >= end ? 24 * 60 : minute(e.endDate)
            for i in 0..<Self.slotCount {
                let a = Self.dayStart + i * 30
                if from < a + 30 && to > a { busy[i] = true }
            }
            // Ramené à la couronne : un rendez-vous commencé avant 8 h démarre son minuteur à 8 h.
            let a = max(from, Self.dayStart), b = min(to, Self.dayStart + Self.slotCount * 30)
            if b > a { spans.append((a, b)) }
        }
        return (String(busy.map { $0 ? "m" : "." }), Self.meetingList(spans), events.count)
    }

    /// Rendez-vous triés ; ceux qui se chevauchent (ou le même dans deux agendas) n'en font qu'un,
    /// ceux qui se suivent restent distincts.
    static func meetingList(_ spans: [(from: Int, to: Int)]) -> String {
        var merged: [(from: Int, to: Int)] = []
        for s in spans.sorted(by: { ($0.from, $0.to) < ($1.from, $1.to) }) {
            if let last = merged.last, s.from < last.to {
                merged[merged.count - 1].to = max(last.to, s.to)
            } else {
                merged.append(s)
            }
        }
        // La carte en garde 24 au plus.
        return merged.prefix(24).map { "\($0.from)-\($0.to)" }.joined(separator: ",")
    }

    static func isBusy(_ e: EKEvent) -> Bool {
        if e.isAllDay || e.availability == .free || e.status == .canceled { return false }
        if let me = e.attendees?.first(where: { $0.isCurrentUser }), me.participantStatus == .declined { return false }
        return true
    }
}
