// Appairage et chiffrement, avec mbedTLS (fourni par ESP-IDF).
//
// Dérivations, identiques dans l'app Mac (CryptoKit) :
//   secret = X25519(clé privée, clé publique de l'autre)       32 octets, petit-boutiste
//   clé    = SHA-256("desk-timer key v1"  || secret || pub Mac || pub carte)
//   code   = SHA-256("desk-timer code v1" || secret || pub Mac || pub carte), 4 premiers octets
//            lus en gros-boutiste, modulo 1 000 000
// Message : AES-256-GCM, nonce de 12 octets, données associées "desk-timer agenda v1".
#include "pairing.h"

#include <ESPmDNS.h>
#include <Preferences.h>
#include <esp_random.h>
#include <mbedtls/base64.h>
#include <mbedtls/ecdh.h>
#include <mbedtls/gcm.h>
#include <mbedtls/sha256.h>
#include <time.h>

#include "ui.h"

namespace dt {

namespace {

constexpr uint32_t kPendingMs = 2 * 60 * 1000;
constexpr int64_t kClockSkewMs = 10 * 60 * 1000;
const char kAad[] = "desk-timer agenda v1";

Preferences prefs;
uint8_t key[32];
bool hasKey = false;
String name;

struct {
  PairState state = PairState::None;
  uint8_t clientPub[32];
  uint8_t key[32];
  String name;
  uint32_t since = 0;
} pending;

int64_t lastStamp = 0;  // dernier horodatage accepté : un message plus ancien est un rejeu

int rng(void *, unsigned char *out, size_t len) {
  esp_fill_random(out, len);
  return 0;
}

void derive(const char *label, const uint8_t secret[32], const uint8_t a[32], const uint8_t b[32], uint8_t out[32]) {
  mbedtls_sha256_context c;
  mbedtls_sha256_init(&c);
  mbedtls_sha256_starts(&c, 0);
  mbedtls_sha256_update(&c, (const uint8_t *)label, strlen(label));
  mbedtls_sha256_update(&c, secret, 32);
  mbedtls_sha256_update(&c, a, 32);
  mbedtls_sha256_update(&c, b, 32);
  mbedtls_sha256_finish(&c, out);
  mbedtls_sha256_free(&c);
}

// Échange X25519 : produit la clé publique de la carte et le secret partagé.
bool x25519(const uint8_t clientPub[32], uint8_t devicePub[32], uint8_t secret[32]) {
  mbedtls_ecp_group grp;
  mbedtls_mpi d, z;
  mbedtls_ecp_point q, peer;
  mbedtls_ecp_group_init(&grp);
  mbedtls_mpi_init(&d);
  mbedtls_mpi_init(&z);
  mbedtls_ecp_point_init(&q);
  mbedtls_ecp_point_init(&peer);
  size_t olen = 0;
  bool ok = mbedtls_ecp_group_load(&grp, MBEDTLS_ECP_DP_CURVE25519) == 0 &&
            mbedtls_ecdh_gen_public(&grp, &d, &q, rng, nullptr) == 0 &&
            mbedtls_ecp_point_write_binary(&grp, &q, MBEDTLS_ECP_PF_UNCOMPRESSED, &olen, devicePub, 32) == 0 && olen == 32 &&
            mbedtls_ecp_point_read_binary(&grp, &peer, clientPub, 32) == 0 &&
            mbedtls_ecdh_compute_shared(&grp, &z, &peer, &d, rng, nullptr) == 0 &&
            mbedtls_mpi_write_binary_le(&z, secret, 32) == 0;
  mbedtls_ecp_point_free(&peer);
  mbedtls_ecp_point_free(&q);
  mbedtls_mpi_free(&z);
  mbedtls_mpi_free(&d);
  mbedtls_ecp_group_free(&grp);
  // Un secret nul trahit une clé publique de petit ordre : on refuse.
  uint8_t acc = 0;
  for (int i = 0; i < 32; i++) acc |= secret[i];
  return ok && acc != 0;
}

}  // namespace

void pairingBegin() {
  prefs.begin("pair", true);
  hasKey = prefs.getBytes("key", key, sizeof(key)) == sizeof(key);
  name = prefs.getString("name", "");
  prefs.end();
}

bool paired() { return hasKey; }
String pairedName() { return name; }

void unpair() {
  prefs.begin("pair", false);
  prefs.clear();
  prefs.end();
  memset(key, 0, sizeof(key));
  hasKey = false;
  name = "";
  Serial.println("PAIR oublié");
}

bool pairingStart(const uint8_t clientPub[32], const String &clientName, uint8_t devicePub[32]) {
  if (pending.state == PairState::Pending) return false;
  uint8_t secret[32];
  if (!x25519(clientPub, devicePub, secret)) return false;
  uint8_t codeHash[32];
  derive("desk-timer key v1", secret, clientPub, devicePub, pending.key);
  derive("desk-timer code v1", secret, clientPub, devicePub, codeHash);
  memset(secret, 0, sizeof(secret));
  const uint32_t code =
      ((uint32_t)codeHash[0] << 24 | (uint32_t)codeHash[1] << 16 | (uint32_t)codeHash[2] << 8 | codeHash[3]) % 1000000;
  memcpy(pending.clientPub, clientPub, 32);
  pending.name = clientName.substring(0, 40);
  pending.state = PairState::Pending;
  pending.since = millis();
  uiShowPairing(code, pending.name.c_str());
  Serial.printf("PAIR demande de %s\n", pending.name.c_str());
  return true;
}

PairState pairingState(const uint8_t clientPub[32]) {
  if (pending.state == PairState::None || memcmp(clientPub, pending.clientPub, 32) != 0) return PairState::None;
  return pending.state;
}

void pairingAnswer(bool accept) {
  if (pending.state != PairState::Pending) return;
  if (accept) {
    memcpy(key, pending.key, 32);
    hasKey = true;
    name = pending.name;
    lastStamp = 0;
    prefs.begin("pair", false);
    prefs.putBytes("key", key, sizeof(key));
    prefs.putString("name", name);
    prefs.end();
    MDNS.addServiceTxt("desktimer", "tcp", "paired", "1");
    Serial.printf("PAIR accepté : %s\n", name.c_str());
  } else {
    Serial.println("PAIR refusé");
  }
  memset(pending.key, 0, sizeof(pending.key));
  pending.state = accept ? PairState::Accepted : PairState::Rejected;
  pending.since = millis();  // la réponse reste lisible deux minutes par l'app
  uiHidePairing();
}

void pairingLoop() {
  if (pending.state == PairState::None || millis() - pending.since < kPendingMs) return;
  if (pending.state == PairState::Pending) {
    Serial.println("PAIR expiré");
    memset(pending.key, 0, sizeof(pending.key));
    uiHidePairing();
  }
  pending.state = PairState::None;
}

AgendaResult openAgenda(const String &base64, String &plain) {
  if (!hasKey) return AgendaResult::Unauthorized;
  static uint8_t raw[1024];
  size_t len = 0;
  if (mbedtls_base64_decode(raw, sizeof(raw), &len, (const uint8_t *)base64.c_str(), base64.length()) != 0 ||
      len < 12 + 16 + 2)
    return AgendaResult::Malformed;
  const size_t ctLen = len - 12 - 16;
  static uint8_t out[1024];
  mbedtls_gcm_context gcm;
  mbedtls_gcm_init(&gcm);
  const bool ok = mbedtls_gcm_setkey(&gcm, MBEDTLS_CIPHER_ID_AES, key, 256) == 0 &&
                  mbedtls_gcm_auth_decrypt(&gcm, ctLen, raw, 12, (const uint8_t *)kAad, strlen(kAad), raw + 12 + ctLen, 16,
                                           raw + 12, out) == 0;
  mbedtls_gcm_free(&gcm);
  if (!ok) return AgendaResult::Unauthorized;
  plain = String((const char *)out, ctLen);

  // Horodatage : plus récent que le dernier message accepté, et proche de l'heure de la carte.
  const int k = plain.indexOf("\"ts\"");
  if (k < 0) return AgendaResult::Malformed;
  const int64_t stamp = atoll(plain.c_str() + plain.indexOf(':', k) + 1);
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  const int64_t now = (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
  if (stamp <= lastStamp || llabs(stamp - now) > kClockSkewMs) {
    Serial.println("AGENDA message ancien ou rejoué, ignoré");
    return AgendaResult::Stale;
  }
  lastStamp = stamp;
  return AgendaResult::Ok;
}

}  // namespace dt
