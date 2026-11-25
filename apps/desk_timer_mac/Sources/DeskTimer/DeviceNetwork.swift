// Recherche des minuteurs en Bonjour et requêtes HTTP vers la carte.
//
// Les requêtes passent par Network.framework sur le service Bonjour lui-même : pas d'adresse à
// connaître, et rien n'écoute sur le Mac.
import Foundation
import Network

struct TimerDevice: Identifiable, Equatable {
    let id: String        // identifiant de la carte (TXT « id »)
    let name: String      // nom Bonjour du service
    let endpoint: NWEndpoint
    let paired: Bool      // la carte a un Mac appairé (pas forcément celui-ci)

    static func == (a: TimerDevice, b: TimerDevice) -> Bool { a.id == b.id && a.name == b.name && a.paired == b.paired }
}

@MainActor
final class DeviceBrowser: ObservableObject {
    @Published private(set) var devices: [TimerDevice] = []
    private var browser: NWBrowser?

    func start() {
        guard browser == nil else { return }
        let params = NWParameters.tcp
        params.includePeerToPeer = false
        let browser = NWBrowser(for: .bonjourWithTXTRecord(type: "_desktimer._tcp", domain: nil), using: params)
        browser.browseResultsChangedHandler = { [weak self] results, _ in
            let found: [TimerDevice] = results.compactMap { result in
                // Un minuteur annonce son identifiant de carte ; tout autre service est ignoré.
                guard case let .service(name, _, _, _) = result.endpoint,
                      case let .bonjour(txt) = result.metadata, let id = txt["id"], !id.isEmpty else { return nil }
                return TimerDevice(id: id, name: name, endpoint: result.endpoint, paired: txt["paired"] == "1")
            }
            Task { @MainActor in self?.devices = found.sorted { $0.name < $1.name } }
        }
        browser.start(queue: .main)
        self.browser = browser
    }
}

enum DeviceHTTP {
    struct Response {
        let status: Int
        let body: Data
        var json: [String: Any] { (try? JSONSerialization.jsonObject(with: body)) as? [String: Any] ?? [:] }
    }

    enum Failure: Error { case connection, timeout, badResponse }

    /// Requête HTTP/1.1 minimale, connexion fermée après la réponse.
    static func request(_ endpoint: NWEndpoint, method: String, path: String, body: Data = Data(),
                        timeout: TimeInterval = 6) async throws -> Response {
        let connection = NWConnection(to: endpoint, using: .tcp)
        let head = "\(method) \(path) HTTP/1.1\r\nHost: desktimer\r\nContent-Type: text/plain\r\n" +
            "Content-Length: \(body.count)\r\nConnection: close\r\n\r\n"
        let payload = Data(head.utf8) + body

        return try await withCheckedThrowingContinuation { continuation in
            let state = RequestState(continuation)
            DispatchQueue.global().asyncAfter(deadline: .now() + timeout) {
                state.finish(.failure(Failure.timeout))
                connection.cancel()
            }
            connection.stateUpdateHandler = { s in
                switch s {
                case .ready:
                    connection.send(content: payload, completion: .contentProcessed { error in
                        if error != nil { state.finish(.failure(Failure.connection)); connection.cancel() }
                    })
                    receive(connection, buffer: Data(), state: state)
                case .failed, .waiting:
                    state.finish(.failure(Failure.connection))
                    connection.cancel()
                default: break
                }
            }
            connection.start(queue: .global())
        }
    }

    private static func receive(_ connection: NWConnection, buffer: Data, state: RequestState) {
        connection.receive(minimumIncompleteLength: 1, maximumLength: 65536) { data, _, complete, error in
            var buffer = buffer
            if let data { buffer.append(data) }
            if complete || error != nil {
                connection.cancel()
                state.finish(parse(buffer).map { .success($0) } ?? .failure(Failure.badResponse))
            } else {
                receive(connection, buffer: buffer, state: state)
            }
        }
    }

    private static func parse(_ data: Data) -> Response? {
        guard let sep = data.range(of: Data("\r\n\r\n".utf8)),
              let head = String(data: data[..<sep.lowerBound], encoding: .utf8),
              let statusLine = head.components(separatedBy: "\r\n").first else { return nil }
        let parts = statusLine.split(separator: " ")
        guard parts.count >= 2, let status = Int(parts[1]) else { return nil }
        return Response(status: status, body: Data(data[sep.upperBound...]))
    }

    /// Garantit qu'une continuation n'est reprise qu'une fois (réponse, erreur ou délai).
    private final class RequestState: @unchecked Sendable {
        private var continuation: CheckedContinuation<Response, Error>?
        private let lock = NSLock()
        init(_ c: CheckedContinuation<Response, Error>) { continuation = c }
        func finish(_ result: Result<Response, Error>) {
            lock.lock()
            let c = continuation
            continuation = nil
            lock.unlock()
            c?.resume(with: result)
        }
    }
}
