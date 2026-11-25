// Appairage et chiffrement, à l'identique du firmware (firmware/desk_timer/pairing.cpp).
//
//   secret = X25519(clé privée du Mac, clé publique de la carte)
//   clé    = SHA-256("desk-timer key v1"  || secret || pub Mac || pub carte)
//   code   = SHA-256("desk-timer code v1" || secret || pub Mac || pub carte),
//            4 premiers octets en gros-boutiste, modulo 1 000 000
//   envoi  = AES-256-GCM, nonce 12 octets, données associées "desk-timer agenda v1"
import CryptoKit
import Foundation

struct PairingSession {
    let privateKey = Curve25519.KeyAgreement.PrivateKey()
    var publicKey: Data { privateKey.publicKey.rawRepresentation }

    /// Calcule la clé partagée et le code à afficher à partir de la clé publique de la carte.
    func complete(devicePublicKey: Data) throws -> (key: SymmetricKey, code: Int) {
        let peer = try Curve25519.KeyAgreement.PublicKey(rawRepresentation: devicePublicKey)
        let secret = try privateKey.sharedSecretFromKeyAgreement(with: peer)
        let secretBytes = secret.withUnsafeBytes { Data($0) }
        func derive(_ label: String) -> Data {
            var hash = SHA256()
            hash.update(data: Data(label.utf8))
            hash.update(data: secretBytes)
            hash.update(data: publicKey)
            hash.update(data: devicePublicKey)
            return Data(hash.finalize())
        }
        let codeHash = derive("desk-timer code v1")
        let head = codeHash.prefix(4).reduce(UInt32(0)) { $0 << 8 | UInt32($1) }
        return (SymmetricKey(data: derive("desk-timer key v1")), Int(head % 1_000_000))
    }
}

enum AgendaSeal {
    static let aad = Data("desk-timer agenda v1".utf8)

    /// Base64 de nonce + texte chiffré + étiquette, le format attendu par la carte.
    static func seal(_ plain: Data, key: SymmetricKey) throws -> String {
        let box = try AES.GCM.seal(plain, using: key, nonce: AES.GCM.Nonce(), authenticating: aad)
        guard let combined = box.combined else { throw CocoaError(.coderInvalidValue) }
        return combined.base64EncodedString()
    }
}

extension Int {
    /// « 482 913 », comme sur l'écran de la carte.
    var pairingCode: String {
        let s = String(format: "%06d", self)
        return "\(s.prefix(3)) \(s.suffix(3))"
    }
}
