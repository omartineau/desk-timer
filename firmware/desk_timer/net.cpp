// Réseau du minuteur de bureau.
//
// - Wi-Fi : WiFiManager ouvre un point d'accès « Minuteur-XXXX » tant qu'aucun réseau n'est
//   enregistré ; la page qui s'ouvre sur le téléphone permet de choisir le réseau du bureau.
// - Heure : NTP ; fuseau choisi sur la page de réglages (Paris par défaut).
// - Agenda : la carte s'annonce en Bonjour (_desktimer._tcp). L'app Mac appairée lui envoie les
//   créneaux occupés du jour, chiffrés ; la carte n'interroge rien et le Mac n'écoute rien.
// - Réglages : page web sur http://minuteur.local/ (ou l'adresse IP de la carte).
#include "net.h"

#include <ESPmDNS.h>
#include <WebServer.h>
#include <WiFi.h>
#include <WiFiManager.h>
#include <mbedtls/base64.h>
#include <time.h>

#include "audio.h"
#include "config.h"
#include "pairing.h"
#include "ui.h"

namespace dt {

namespace {

WiFiManager wm;
WebServer server(80);
char portalName[24];
bool servicesStarted = false;

// Nom sur le réseau local : minuteur.local en français, temporizador.local en espagnol et en
// portugais, desktimer.local sinon.
const char *hostName() { return L("minuteur", "desktimer"); }

bool timeValid() { return time(nullptr) > 1700000000; }

// --- Agenda et appairage --------------------------------------------------------------------

// Extrait la valeur texte d'une clé JSON simple ("clé" : "valeur"), sans bibliothèque JSON.
String jsonString(const String &body, const char *key) {
  const int k = body.indexOf(String("\"") + key + "\"");
  if (k < 0) return "";
  const int colon = body.indexOf(':', k);
  const int q1 = body.indexOf('"', colon + 1);
  const int q2 = body.indexOf('"', q1 + 1);
  if (colon < 0 || q1 < 0 || q2 < 0) return "";
  // Les encodeurs JSON peuvent écrire « / » sous la forme « \/ » (celui d'Apple le fait) : on le
  // ramène à « / », sans quoi une clé publique en base64 serait refusée.
  String v = body.substring(q1 + 1, q2);
  v.replace("\\/", "/");
  return v;
}

// Texte inséré dans la page de réglages : échappé, pour qu'un prénom ou un nom de Mac ne puisse
// pas y injecter de balises.
String html(const String &s) {
  String out;
  out.reserve(s.length());
  for (char c : s) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      case '\'': out += "&#39;"; break;
      default: out += c;
    }
  }
  return out;
}

// Une page ouverte sur un autre site ne doit pas pouvoir modifier les réglages ni oublier le Mac
// par un formulaire caché : le navigateur envoie alors l'en-tête Origin d'un autre hôte.
bool sameOrigin() {
  const String origin = server.header("Origin");
  return origin.isEmpty() || origin == String("http://") + server.hostHeader();
}

bool decodeKey(const String &b64, uint8_t out[32]) {
  size_t len = 0;
  return mbedtls_base64_decode(out, 32, &len, (const uint8_t *)b64.c_str(), b64.length()) == 0 && len == 32;
}
String encodeKey(const uint8_t in[32]) {
  unsigned char b[48];
  size_t len = 0;
  mbedtls_base64_encode(b, sizeof(b), &len, in, 32);
  return String((const char *)b, len);
}

String deviceId() {
  char b[13];
  snprintf(b, sizeof(b), "%012llx", (unsigned long long)ESP.getEfuseMac());
  return b;
}

void sendJson(int code, const String &body) { server.send(code, "application/json", body); }

// Ce que l'app affiche avant d'appairer. Rien de privé.
void handleInfo() {
  sendJson(200, String("{\"id\":\"") + deviceId() + "\",\"name\":\"" + hostName() + "\",\"paired\":" +
                    (paired() ? "true" : "false") + ",\"version\":1}");
}

void handlePairStart() {
  const String body = server.arg("plain");
  uint8_t clientPub[32], devicePub[32];
  if (!decodeKey(jsonString(body, "pub"), clientPub)) return sendJson(400, "{\"error\":\"pub\"}");
  String macName = jsonString(body, "name");
  if (macName.isEmpty()) macName = "Mac";
  if (!pairingStart(clientPub, macName, devicePub)) return sendJson(409, "{\"error\":\"busy\"}");
  sendJson(200, String("{\"pub\":\"") + encodeKey(devicePub) + "\",\"id\":\"" + deviceId() + "\"}");
}

void handlePairStatus() {
  uint8_t clientPub[32];
  if (!decodeKey(jsonString(server.arg("plain"), "pub"), clientPub)) return sendJson(400, "{\"error\":\"pub\"}");
  static const char *const kStates[] = {"none", "pending", "accepted", "rejected"};
  sendJson(200, String("{\"state\":\"") + kStates[(int)pairingState(clientPub)] + "\"}");
}

// Agenda chiffré : {"date":"2026-11-25","slots":"…24 lettres…","meetings":"660-720,720-780",
// "events":3,"ts":…}
void handleAgenda() {
  String plain;
  switch (openAgenda(server.arg("plain"), plain)) {
    case AgendaResult::Unauthorized: return sendJson(401, "{\"error\":\"unpaired\"}");
    case AgendaResult::Stale: return sendJson(409, "{\"error\":\"stale\"}");
    case AgendaResult::Malformed: return sendJson(400, "{\"error\":\"format\"}");
    case AgendaResult::Ok: break;
  }
  char today[11];
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  strftime(today, sizeof(today), "%Y-%m-%d", &t);
  const String slots = jsonString(plain, "slots");
  if (jsonString(plain, "date") != today || slots.length() != kSlots) return sendJson(409, "{\"error\":\"date\"}");
  const int k = plain.indexOf("\"events\"");
  const int events = k < 0 ? 0 : atoi(plain.c_str() + plain.indexOf(':', k) + 1);
  uiApplyAgenda(slots.c_str(), events, jsonString(plain, "meetings").c_str());
  sendJson(200, "{\"ok\":true}");
}

void handleUnpair() {
  if (!sameOrigin()) return server.send(403, "text/plain", "Forbidden");
  unpair();
  MDNS.addServiceTxt("desktimer", "tcp", "paired", "0");
  server.sendHeader("Location", "/");
  server.send(303);
}

// --- Fuseaux horaires ------------------------------------------------------------------------

// Fuseaux proposés sur la page de réglages. La carte attend une règle POSIX (décalage et dates du
// changement d'heure) ; les noms IANA servent à reconnaître le fuseau du navigateur, qui le donne
// sous cette forme. Le premier nom est celui affiché.
struct Zone {
  const char *iana;  // noms IANA, séparés par des espaces
  const char *posix;
};
const Zone kZones[] = {
    {"Pacific/Honolulu", "HST10"},
    {"America/Anchorage America/Juneau", "AKST9AKDT,M3.2.0,M11.1.0"},
    {"America/Los_Angeles America/Tijuana", "PST8PDT,M3.2.0,M11.1.0"},
    {"America/Phoenix", "MST7"},
    {"America/Denver America/Boise", "MST7MDT,M3.2.0,M11.1.0"},
    {"America/Chicago", "CST6CDT,M3.2.0,M11.1.0"},
    {"America/Mexico_City America/Guatemala America/Costa_Rica", "CST6"},
    {"America/New_York America/Toronto America/Detroit America/Montreal", "EST5EDT,M3.2.0,M11.1.0"},
    {"America/Bogota America/Lima America/Panama", "<-05>5"},
    {"America/Halifax", "AST4ADT,M3.2.0,M11.1.0"},
    {"America/Caracas America/La_Paz", "<-04>4"},
    {"America/Santiago", "<-04>4<-03>,M9.1.6/24,M4.1.6/24"},
    {"America/St_Johns", "NST3:30NDT,M3.2.0,M11.1.0"},
    {"America/Sao_Paulo America/Argentina/Buenos_Aires America/Buenos_Aires America/Montevideo", "<-03>3"},
    {"Atlantic/Reykjavik Africa/Abidjan Africa/Dakar UTC Etc/UTC", "GMT0"},
    {"Europe/London", "GMT0BST,M3.5.0/1,M10.5.0"},
    {"Europe/Dublin", "GMT0IST,M3.5.0/1,M10.5.0"},
    {"Europe/Lisbon Atlantic/Canary Atlantic/Madeira", "WET0WEST,M3.5.0/1,M10.5.0"},
    {"Africa/Lagos Africa/Algiers Africa/Tunis", "WAT-1"},
    {"Europe/Paris Europe/Berlin Europe/Madrid Europe/Rome Europe/Brussels Europe/Amsterdam Europe/Zurich "
     "Europe/Vienna Europe/Stockholm Europe/Oslo Europe/Copenhagen Europe/Warsaw Europe/Prague Europe/Budapest "
     "Europe/Belgrade Europe/Luxembourg Europe/Monaco",
     "CET-1CEST,M3.5.0,M10.5.0/3"},
    {"Africa/Johannesburg Africa/Maputo", "SAST-2"},
    {"Africa/Cairo", "EET-2EEST,M4.5.5/0,M10.5.4/24"},
    {"Europe/Athens Europe/Helsinki Europe/Kiev Europe/Kyiv Europe/Bucharest Europe/Sofia Europe/Riga "
     "Europe/Vilnius Europe/Tallinn",
     "EET-2EEST,M3.5.0/3,M10.5.0/4"},
    {"Asia/Jerusalem Asia/Tel_Aviv", "IST-2IDT,M3.4.4/26,M10.5.0"},
    {"Europe/Istanbul Asia/Riyadh Asia/Qatar Asia/Baghdad", "<+03>-3"},
    {"Europe/Moscow", "MSK-3"},
    {"Africa/Nairobi", "EAT-3"},
    {"Asia/Dubai Asia/Muscat", "<+04>-4"},
    {"Asia/Karachi", "PKT-5"},
    {"Asia/Kolkata Asia/Calcutta", "IST-5:30"},
    {"Asia/Bangkok Asia/Ho_Chi_Minh Asia/Saigon", "<+07>-7"},
    {"Asia/Jakarta", "WIB-7"},
    {"Asia/Shanghai Asia/Chongqing Asia/Taipei", "CST-8"},
    {"Asia/Hong_Kong", "HKT-8"},
    {"Asia/Singapore Asia/Kuala_Lumpur", "<+08>-8"},
    {"Asia/Manila", "PST-8"},
    {"Australia/Perth", "AWST-8"},
    {"Asia/Tokyo", "JST-9"},
    {"Asia/Seoul", "KST-9"},
    {"Australia/Adelaide", "ACST-9:30ACDT,M10.1.0,M4.1.0/3"},
    {"Australia/Brisbane", "AEST-10"},
    {"Australia/Sydney Australia/Melbourne Australia/Canberra Australia/Hobart", "AEST-10AEDT,M10.1.0,M4.1.0/3"},
    {"Pacific/Auckland", "NZST-12NZDT,M9.5.0,M4.1.0/3"},
};

// Nom affiché d'un fuseau : le premier nom IANA, « / » et « _ » lisibles.
String zoneLabel(const Zone &z) {
  String s(z.iana);
  const int sp = s.indexOf(' ');
  if (sp > 0) s = s.substring(0, sp);
  s.replace("_", " ");
  s.replace("/", " / ");
  return s;
}

void applyTimeZone() {
  setenv("TZ", cfg.tz, 1);
  tzset();
}

String zoneSelect() {
  String s = "<select name=tz id=tz>";
  bool known = false;
  for (const Zone &z : kZones) {
    const bool sel = strcmp(z.posix, cfg.tz) == 0 && !known;
    known |= sel;
    s += String("<option value=\"") + z.posix + "\" data-z=\"" + z.iana + "\"" + (sel ? " selected" : "") + ">" +
         zoneLabel(z) + "</option>";
  }
  // Règle enregistrée hors de la liste : on la garde, proposée telle quelle.
  if (!known) s += String("<option value=\"") + html(cfg.tz) + "\" selected>" + html(cfg.tz) + "</option>";
  return s + "</select>";
}

// --- Page de réglages ----------------------------------------------------------------------

String hhmm(uint16_t m) {
  char b[6];
  snprintf(b, sizeof(b), "%02d:%02d", m / 60, m % 60);
  return b;
}
uint16_t parseHhmm(const String &s, uint16_t fallback) {
  const int c = s.indexOf(':');
  if (c < 0) return fallback;
  const long h = s.substring(0, c).toInt(), m = s.substring(c + 1).toInt();
  return (h < 0 || h > 23 || m < 0 || m > 59) ? fallback : (uint16_t)(h * 60 + m);
}
// Couleur « #rrggbb » du formulaire ; toute autre forme garde la valeur actuelle.
uint32_t parseColor(const String &s, uint32_t fallback) {
  if (s.length() != 7 || s[0] != '#') return fallback;
  char *end;
  const uint32_t v = strtoul(s.c_str() + 1, &end, 16);
  return *end ? fallback : v;
}
String colorHex(uint32_t c) {
  char b[8];
  snprintf(b, sizeof(b), "#%06x", (unsigned)c);
  return b;
}

String option(int value, int current, const char *label) {
  return String("<option value=\"") + value + "\"" + (value == current ? " selected" : "") + ">" + label + "</option>";
}
String soundSelect(const char *name, uint8_t current) {
  String s = String("<select name=\"") + name + "\">";
  for (uint8_t i = 0; i < chimeCount(); i++) s += option(i, current, chimeName(i));
  return s + "</select>";
}
String row(const char *label, const String &field) {
  return String("<label><span>") + label + "</span>" + field + "</label>";
}
String input(const char *name, const String &value, const char *type = "text", const char *extra = "") {
  return String("<input name=\"") + name + "\" type=\"" + type + "\" value=\"" + value + "\" " + extra + ">";
}

void handleRoot() {
  String h;
  h.reserve(16000);
  // L'attribut lang fait choisir au navigateur les formes chinoises ou japonaises des caractères.
  static const char *const kHtmlLang[kLangCount] = {"fr", "en", "es", "pt-BR", "zh-Hans", "ja"};
  h += String("<!doctype html><html lang=") + kHtmlLang[(int)cfg.lang] + ">";
  h += F("<meta charset=utf-8><meta name=viewport content='width=device-width,initial-scale=1'>"
         "<title>Desk timer</title><style>body{font:16px -apple-system,sans-serif;max-width:560px;margin:24px auto;"
         "padding:0 16px;color:#1b1e23;background:#f5f6f8}h1{font-size:22px}h2{font-size:16px;margin:24px 0 6px}"
         "label{display:flex;justify-content:space-between;align-items:center;gap:12px;padding:6px 0}"
         "input,select{font:inherit;padding:4px 6px}input[type=number]{width:70px}button{font:inherit;padding:8px 14px;"
         "margin-top:20px}p{color:#5a6069;font-size:14px}</style>");
  h += String("<h1>") + L("Minuteur de bureau", "Desk timer") + "</h1><form method=post action=/save>";
  h += String("<h2>") + L("Langue", "Language") + "</h2>";
  h += row(L("Langue de l'écran et de cette page", "Screen and page language"),
           String("<select name=lang>") + option(0, (int)cfg.lang, "Français") + option(1, (int)cfg.lang, "English") +
               option(2, (int)cfg.lang, "Español") + option(3, (int)cfg.lang, "Português") +
               option(4, (int)cfg.lang, "中文") + option(5, (int)cfg.lang, "日本語") + "</select>");
  h += row(L("Fuseau horaire", "Time zone"), zoneSelect());
  // Le navigateur connaît son fuseau : s'il diffère de celui de la carte, on le propose.
  h += String("<p id=tzhint hidden>") + L("Ce navigateur est à l'heure de ", "This browser is on ") +
       "<b id=tzname></b>. <a href=# id=tzuse>" + L("Choisir ce fuseau", "Use this time zone") + "</a></p>";
  h += F("<script>(function(){var b=Intl.DateTimeFormat().resolvedOptions().timeZone,s=document.getElementById('tz');"
         "for(var i=0;i<s.options.length;i++){var o=s.options[i];if(o.dataset.z&&o.dataset.z.split(' ').indexOf(b)>=0){"
         "if(!o.selected){document.getElementById('tzname').textContent=o.text;document.getElementById('tzhint').hidden=false;"
         "document.getElementById('tzuse').onclick=function(e){e.preventDefault();o.selected=true;"
         "document.getElementById('tzhint').hidden=true;};}break;}}})();</script>");
  h += String("<h2>") + L("Le matin", "Morning") + "</h2>";
  h += row(L("Prénom affiché", "Name shown"), input("name", html(cfg.name)));
  h += row(L("Heure du bonjour", "Morning check-in"), input("checkin", hhmm(cfg.checkin), "time"));
  h += String("<h2>") + L("Passer debout", "Standing up") + "</h2><p>" +
       L("Le rappel tombe quelques minutes avant une heure pile ou une demie, sans son.",
         "The reminder comes a few minutes before the hour or half hour, silently.") + "</p>";
  h += row(L("Matin, pas avant", "Morning, not before"), input("amFrom", hhmm(cfg.amFrom), "time"));
  h += row(L("Matin, au plus tard", "Morning, at the latest"), input("amTo", hhmm(cfg.amTo), "time"));
  h += row(L("Après-midi, pas avant", "Afternoon, not before"), input("pmFrom", hhmm(cfg.pmFrom), "time"));
  h += row(L("Après-midi, au plus tard", "Afternoon, at the latest"), input("pmTo", hhmm(cfg.pmTo), "time"));
  h += row(L("Minutes d'avance", "Minutes ahead"), input("lead", String(cfg.lead), "number", "min=1 max=15"));
  h += row(L("Signal visuel", "Visual signal"), String("<select name=standStyle>") + option(0, (int)cfg.standStyle, L("Pulsation", "Pulse")) +
                                option(1, (int)cfg.standStyle, L("Clignotement", "Blink")) + option(2, (int)cfg.standStyle, L("Comète", "Comet")) +
                                "</select>");
  h += row(L("Arrêter de pulser après (min)", "Stop pulsing after (min)"), input("standGiveUp", String(cfg.standGiveUp), "number", "min=5 max=60"));
  h += String("<h2>") + L("Minuteurs", "Timers") + "</h2>";
  h += row(L("Proposer un minuteur", "Offer a timer"), String("<select name=prompt>") + option(0, (int)cfg.prompt, L("À l'heure pile", "On the hour")) +
                                       option(1, (int)cfg.prompt, L("Pile et demie", "Hour and half hour")) + option(2, (int)cfg.prompt, L("Jamais", "Never")) +
                                       "</select>");
  h += row(L("Minuteur proposé", "Timer offered"), String("<select name=promptPreset>") + option(0, cfg.promptPreset, L("Pomodoro", "Pomodoro")) +
                                   option(1, cfg.promptPreset, L("Travail profond", "Deep work")) + option(2, cfg.promptPreset, L("Un focus", "One focus")) +
                                   option(3, cfg.promptPreset, L("Sprint", "Sprint")) + "</select>");
  h += row(L("Pomodoro seul au début d'un créneau focus", "Start a pomodoro on focus slots"),
           input("autoFocus", "1", "checkbox", cfg.autoFocus ? "checked" : ""));
  h += row(L("Minuteur jaune au début d'un rendez-vous", "Yellow timer when a meeting starts"),
           input("autoMeeting", "1", "checkbox", cfg.autoMeeting ? "checked" : ""));
  h += row(L("Pomodoro : focus (min)", "Pomodoro: focus (min)"), input("pomoFocus", String(cfg.pomoFocus), "number", "min=5 max=60"));
  h += row(L("Pomodoro : pause (min)", "Pomodoro: break (min)"), input("pomoPause", String(cfg.pomoPause), "number", "min=1 max=30"));
  h += row(L("Pomodoro : nombre de focus", "Pomodoro: focus count"), input("pomoCycles", String(cfg.pomoCycles), "number", "min=1 max=8"));
  h += row(L("Pomodoro : longue pause finale (min)", "Pomodoro: final long break (min)"), input("pomoLong", String(cfg.pomoLong), "number", "min=0 max=30"));
  h += String("<h2>") + L("Écran", "Screen") + "</h2>";
  h += row(L("Heure", "Time"), String("<select name=hand>") +
                                    option(6, (int)cfg.hand, L("En chiffres", "Digital")) +
                                    option(0, (int)cfg.hand, L("Aiguille bâton", "Baton hand")) +
                                    option(1, (int)cfg.hand, L("Aiguille fine", "Thin hand")) +
                                    option(2, (int)cfg.hand, L("Aiguille dauphine", "Dauphine hand")) +
                                    option(3, (int)cfg.hand, L("Aiguille à contrepoids", "Counterweight hand")) +
                                    option(4, (int)cfg.hand, L("Pastille", "Dot")) +
                                    option(5, (int)cfg.hand, L("Faisceau", "Beam")) + "</select>");
  h += row(L("Couleur du focus", "Focus colour"), input("focusColor", colorHex(cfg.focusColor), "color"));
  h += row(L("Couleur des pauses", "Break colour"), input("pauseColor", colorHex(cfg.pauseColor), "color"));
  h += row(L("Luminosité de jour", "Day brightness"), input("brightness", String(cfg.brightness), "range", "min=20 max=255"));
  h += row(L("Luminosité de nuit", "Night brightness"), input("nightBrightness", String(cfg.nightBrightness), "range", "min=10 max=255"));
  h += row(L("Nuit à partir de", "Night from"), input("nightFrom", hhmm(cfg.nightFrom), "time"));
  h += row(L("Nuit jusqu'à", "Night until"), input("nightTo", hhmm(cfg.nightTo), "time"));
  h += String("<h2>") + L("Sons", "Sounds") + "</h2>";
  h += row(L("Lancement", "Timer start"), soundSelect("sndStart", cfg.sndStart));
  h += row(L("Fin d'un focus", "End of focus"), soundSelect("sndFocusEnd", cfg.sndFocusEnd));
  h += row(L("Fin d'une pause", "End of break"), soundSelect("sndPauseEnd", cfg.sndPauseEnd));
  h += row(L("Fin de séquence", "End of sequence"), soundSelect("sndDone", cfg.sndDone));
  h += row(L("Fin d'un rendez-vous", "End of meeting"), soundSelect("sndMeetingEnd", cfg.sndMeetingEnd));
  h += row(L("Volume", "Volume"), input("volume", String(cfg.volume), "range", "min=0 max=100"));
  h += String("<button>") + L("Enregistrer", "Save") + "</button></form><p>" + L("Écouter un son :", "Play a sound:");
  for (uint8_t i = 0; i < chimeCount(); i++) h += String(" <a href='/play?id=") + i + "'>" + chimeName(i) + "</a>";
  h += String("</p><h2>") + L("Agenda", "Calendar") + "</h2>";
  if (paired()) {
    h += String("<p>") + L("Mac appairé : ", "Paired Mac: ") + "<b>" + html(pairedName()) + "</b></p>" +
         "<form method=post action=/unpair><button>" + L("Oublier ce Mac", "Forget this Mac") + "</button></form>";
  } else {
    h += String("<p>") +
         L("Aucun Mac appairé. Ouvrez l'app Desk Timer sur le Mac pour l'appairer.",
           "No Mac paired. Open the Desk Timer app on your Mac to pair it.") + "</p>";
  }
  h += F("</html>");
  server.send(200, "text/html; charset=utf-8", h);
}

template <typename T>
void readNum(const char *name, T &field, int lo, int hi) {
  if (server.hasArg(name)) field = (T)constrain(server.arg(name).toInt(), lo, hi);
}

void handleSave() {
  if (!sameOrigin()) return server.send(403, "text/plain", "Forbidden");
  if (server.hasArg("lang")) cfg.lang = (Lang)constrain(server.arg("lang").toInt(), 0, kLangCount - 1);
  // Fuseau : seulement une règle de la liste, ou celle déjà enregistrée ; appliqué tout de suite.
  if (server.hasArg("tz")) {
    const String tz = server.arg("tz");
    bool ok = tz == cfg.tz;
    for (const Zone &z : kZones) ok |= tz == z.posix;
    if (ok && tz != cfg.tz) {
      strlcpy(cfg.tz, tz.c_str(), sizeof(cfg.tz));
      applyTimeZone();
    }
  }
  if (server.hasArg("name")) strlcpy(cfg.name, server.arg("name").c_str(), sizeof(cfg.name));
  cfg.checkin = parseHhmm(server.arg("checkin"), cfg.checkin);
  cfg.amFrom = parseHhmm(server.arg("amFrom"), cfg.amFrom);
  cfg.amTo = parseHhmm(server.arg("amTo"), cfg.amTo);
  cfg.pmFrom = parseHhmm(server.arg("pmFrom"), cfg.pmFrom);
  cfg.pmTo = parseHhmm(server.arg("pmTo"), cfg.pmTo);
  readNum("lead", cfg.lead, 1, 15);
  if (server.hasArg("standStyle")) cfg.standStyle = (StandStyle)constrain(server.arg("standStyle").toInt(), 0, 2);
  readNum("standGiveUp", cfg.standGiveUp, 5, 60);
  if (server.hasArg("prompt")) cfg.prompt = (PromptMode)constrain(server.arg("prompt").toInt(), 0, 2);
  readNum("promptPreset", cfg.promptPreset, 0, 3);
  cfg.autoFocus = server.hasArg("autoFocus");
  cfg.autoMeeting = server.hasArg("autoMeeting");
  readNum("pomoFocus", cfg.pomoFocus, 5, 60);
  readNum("pomoPause", cfg.pomoPause, 1, 30);
  readNum("pomoCycles", cfg.pomoCycles, 1, 8);
  readNum("pomoLong", cfg.pomoLong, 0, 30);
  if (server.hasArg("hand")) cfg.hand = (Hand)constrain(server.arg("hand").toInt(), 0, 6);
  cfg.focusColor = parseColor(server.arg("focusColor"), cfg.focusColor);
  cfg.pauseColor = parseColor(server.arg("pauseColor"), cfg.pauseColor);
  readNum("brightness", cfg.brightness, 20, 255);
  readNum("nightBrightness", cfg.nightBrightness, 10, 255);
  cfg.nightFrom = parseHhmm(server.arg("nightFrom"), cfg.nightFrom);
  cfg.nightTo = parseHhmm(server.arg("nightTo"), cfg.nightTo);
  readNum("sndStart", cfg.sndStart, 0, chimeCount() - 1);
  readNum("sndFocusEnd", cfg.sndFocusEnd, 0, chimeCount() - 1);
  readNum("sndPauseEnd", cfg.sndPauseEnd, 0, chimeCount() - 1);
  readNum("sndDone", cfg.sndDone, 0, chimeCount() - 1);
  readNum("sndMeetingEnd", cfg.sndMeetingEnd, 0, chimeCount() - 1);
  readNum("volume", cfg.volume, 0, 100);
  saveSettings();
  server.sendHeader("Location", "/");
  server.send(303);
}

void handlePlay() {
  playChime((uint8_t)server.arg("id").toInt());
  server.sendHeader("Location", "/");
  server.send(303);
}

void startServices() {
  configTzTime(cfg.tz, "pool.ntp.org", "time.apple.com");
  if (MDNS.begin(hostName())) {
    MDNS.addService("http", "tcp", 80);
    // Annonce pour l'app Mac : identifiant de la carte et état d'appairage, rien de privé.
    MDNS.addService("desktimer", "tcp", 80);
    MDNS.addServiceTxt("desktimer", "tcp", "id", deviceId().c_str());
    MDNS.addServiceTxt("desktimer", "tcp", "paired", paired() ? "1" : "0");
  }
  static const char *kHeaders[] = {"Origin"};
  server.collectHeaders(kHeaders, 1);
  server.on("/", HTTP_GET, handleRoot);
  server.on("/save", HTTP_POST, handleSave);
  server.on("/play", HTTP_GET, handlePlay);
  server.on("/unpair", HTTP_POST, handleUnpair);
  server.on("/api/info", HTTP_GET, handleInfo);
  server.on("/api/pair/start", HTTP_POST, handlePairStart);
  server.on("/api/pair/status", HTTP_POST, handlePairStatus);
  server.on("/api/agenda", HTTP_POST, handleAgenda);
  server.begin();
  servicesStarted = true;
  Serial.printf("NET prêt : http://%s.local/ (%s)\n", hostName(), WiFi.localIP().toString().c_str());
}

}  // namespace

void netBegin() {
  snprintf(portalName, sizeof(portalName), L("Minuteur-%04X", "DeskTimer-%04X"), (unsigned)(ESP.getEfuseMac() & 0xFFFF));
  WiFi.mode(WIFI_STA);
  wm.setConfigPortalBlocking(false);
  wm.setDebugOutput(false);  // le journal de WiFiManager est bavard et passe par l'USB
  wm.setTitle(L("Minuteur de bureau", "Desk timer"));
  wm.setConnectTimeout(20);
  if (wm.autoConnect(portalName)) {
    uiSetNet(NetState::WaitingTime, nullptr);
  } else {
    uiSetNet(NetState::Portal, portalName);
    Serial.printf("NET portail Wi-Fi ouvert : %s\n", portalName);
  }
}

void netLoop() {
  wm.process();
  if (WiFi.status() != WL_CONNECTED) {
    if (!servicesStarted) uiSetNet(wm.getConfigPortalActive() ? NetState::Portal : NetState::Connecting, portalName);
    return;
  }
  if (!servicesStarted) startServices();
  server.handleClient();
  if (!timeValid()) {
    uiSetNet(NetState::WaitingTime, nullptr);
    return;
  }
  uiSetNet(NetState::Ready, nullptr);
  pairingLoop();
}

}  // namespace dt
