// Simulateur de l'écran du minuteur de bureau sur le Mac.
//
// Compile ui.cpp tel qu'il tourne sur la carte, avec LVGL et les mêmes polices, sur une heure et
// des touchers simulés, puis enregistre une image PNG par étape dans le dossier donné. Sert à
// vérifier le dessin sans carte branchée.
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <zlib.h>

#include <functional>
#include <string>
#include <vector>

#include "Arduino.h"
#include "audio.h"
#include "config.h"
#include "lvgl.h"
#include "ui.h"

SerialShim Serial;

// --- Horloges simulées : heure murale et millis() avancent ensemble --------------------------

int64_t simEpochMs = 0;
uint32_t simMillis = 0;
extern "C" uint32_t millis(void) { return simMillis; }

// Remplace gettimeofday de la libc pour ui.cpp.
extern "C" int gettimeofday(struct timeval *tv, void *) {
  tv->tv_sec = simEpochMs / 1000;
  tv->tv_usec = (simEpochMs % 1000) * 1000;
  return 0;
}

// --- Sons : on note seulement ce qui serait joué ----------------------------------------------

namespace dt {
// Le mode vidéo branche ici l'enregistrement des sons joués.
std::function<void(uint8_t)> chimeHook;
void playChime(uint8_t id) {
  if (chimeHook) chimeHook(id);
  else printf("  ♪ son %u\n", id);
}
const char *chimeName(uint8_t) { return "son"; }
uint8_t chimeCount() { return 6; }
bool audioBegin() { return true; }
// L'appairage réel vit dans pairing.cpp (mbedTLS) ; le simulateur ne fait que fermer l'écran.
void pairingAnswer(bool) { uiHidePairing(); }
}  // namespace dt

// --- Affichage ------------------------------------------------------------------------------

static constexpr int W = 466, H = 466;
std::vector<uint16_t> fb(W *H);  // dernière image de l'écran, en RGB565

static void flush(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px) {
  for (int y = a->y1; y <= a->y2; y++)
    for (int x = a->x1; x <= a->x2; x++) fb[y * W + x] = (px++)->full;
  lv_disp_flush_ready(drv);
}

static void crcChunk(FILE *f, const char *type, const std::vector<uint8_t> &data) {
  const uint32_t len = data.size();
  uint8_t be[4] = {uint8_t(len >> 24), uint8_t(len >> 16), uint8_t(len >> 8), uint8_t(len)};
  fwrite(be, 1, 4, f);
  std::vector<uint8_t> buf(type, type + 4);
  buf.insert(buf.end(), data.begin(), data.end());
  fwrite(buf.data(), 1, buf.size(), f);
  const uint32_t crc = crc32(0, buf.data(), buf.size());
  uint8_t c[4] = {uint8_t(crc >> 24), uint8_t(crc >> 16), uint8_t(crc >> 8), uint8_t(crc)};
  fwrite(c, 1, 4, f);
}

// Écrit l'écran en PNG, masqué en disque comme la vraie dalle ronde.
static void savePng(const std::string &path) {
  std::vector<uint8_t> raw;
  raw.reserve((W * 3 + 1) * H);
  for (int y = 0; y < H; y++) {
    raw.push_back(0);
    for (int x = 0; x < W; x++) {
      const float dx = x - W / 2.0f + 0.5f, dy = y - H / 2.0f + 0.5f;
      const bool inside = dx * dx + dy * dy <= (W / 2.0f) * (W / 2.0f);
      const uint16_t p = inside ? fb[y * W + x] : 0;
      uint8_t r = (p >> 11) << 3, g = ((p >> 5) & 0x3f) << 2, b = (p & 0x1f) << 3;
      if (!inside) r = g = b = 205;
      raw.push_back(r), raw.push_back(g), raw.push_back(b);
    }
  }
  uLongf zlen = compressBound(raw.size());
  std::vector<uint8_t> z(zlen);
  compress2(z.data(), &zlen, raw.data(), raw.size(), 6);
  z.resize(zlen);
  FILE *f = fopen(path.c_str(), "wb");
  const uint8_t sig[8] = {137, 80, 78, 71, 13, 10, 26, 10};
  fwrite(sig, 1, 8, f);
  std::vector<uint8_t> ihdr = {0, 0, uint8_t(W >> 8), uint8_t(W), 0, 0, uint8_t(H >> 8), uint8_t(H), 8, 2, 0, 0, 0};
  crcChunk(f, "IHDR", ihdr);
  crcChunk(f, "IDAT", z);
  crcChunk(f, "IEND", {});
  fclose(f);
}

// --- Scénario ---------------------------------------------------------------------------------

static std::string outDir;
static int shot = 0;

static void pump(int64_t ms) {
  // Avance par pas de 40 ms pour l'affichage, mais saute vite les longues durées.
  while (ms > 0) {
    const int64_t step = ms > 2000 ? 1000 : std::min<int64_t>(ms, 40);
    simEpochMs += step;
    simMillis += (uint32_t)step;
    ms -= step;
    dt::uiUpdate();
    lv_timer_handler();
  }
}

static void at(const char *hhmmss) {
  int h, m, s = 0;
  sscanf(hhmmss, "%d:%d:%d", &h, &m, &s);
  time_t now = simEpochMs / 1000;
  struct tm t;
  localtime_r(&now, &t);
  t.tm_hour = h, t.tm_min = m, t.tm_sec = s;
  int64_t target = (int64_t)mktime(&t) * 1000;
  if (target <= simEpochMs) target += 24 * 3600 * 1000LL;  // heure déjà passée : le lendemain
  printf("— %s\n", hhmmss);
  pump(target - simEpochMs);
}

static void tap(float x, float y) {
  dt::uiTouch(true, x, y);
  pump(40);
  dt::uiTouch(false, 0, 0);
  pump(80);
}

static void snap(const char *name) {
  lv_obj_invalidate(lv_scr_act());
  lv_refr_now(nullptr);
  char path[512];
  ++shot;
  snprintf(path, sizeof(path), "%s/%s.png", outDir.c_str(), name);
  savePng(path);
  printf("  ▣ %s\n", path);
}

int runVideo(const char *outDir);  // video.cpp

int main(int argc, char **argv) {
  const bool video = argc > 1 && std::string(argv[1]) == "--video";
  outDir = argc > 1 ? argv[1] : "sim-out";
  // Deuxième argument : langue de l'écran, en (par défaut), fr, es, pt, zh ou ja.
  static const char *const kLangs[dt::kLangCount] = {"fr", "en", "es", "pt", "zh", "ja"};
  for (int i = 0; i < dt::kLangCount && argc > 2 && !video; i++)
    if (std::string(argv[2]) == kLangs[i]) dt::cfg.lang = (dt::Lang)i;
  if (!video) mkdir(outDir.c_str(), 0755);
  strlcpy(dt::cfg.name, "Alex", sizeof(dt::cfg.name));  // prénom de démonstration du bonjour
  setenv("TZ", "CET-1CEST,M3.5.0,M10.5.0/3", 1);
  tzset();

  // Mardi 24 novembre 2026, 08:58.
  struct tm t = {};
  t.tm_year = 126, t.tm_mon = 10, t.tm_mday = 24, t.tm_hour = 8, t.tm_min = 58, t.tm_isdst = -1;
  simEpochMs = (int64_t)mktime(&t) * 1000;

  lv_init();
  static lv_disp_draw_buf_t buf;
  static std::vector<lv_color_t> px(W * H / 4);
  lv_disp_draw_buf_init(&buf, px.data(), nullptr, px.size());
  static lv_disp_drv_t drv;
  lv_disp_drv_init(&drv);
  drv.hor_res = W, drv.ver_res = H, drv.flush_cb = flush, drv.draw_buf = &buf;
  lv_disp_drv_register(&drv);
  dt::uiBegin(lv_scr_act());
  dt::uiSetPixelShift(false);  // images stables d'une étape à l'autre
  if (video) return runVideo(argc > 2 ? argv[2] : "video-out");

  char portal[24];
  snprintf(portal, sizeof(portal), dt::L("Minuteur-%04X", "DeskTimer-%04X"), 0x3F2A);
  dt::uiSetNet(dt::NetState::Portal, portal);
  pump(100);
  snap("wifi");
  dt::uiSetNet(dt::NetState::Ready, nullptr);
  pump(100);
  snap("watch_morning");

  at("09:00:05");
  snap("checkin");
  tap(180, 224);  // Oui
  snap("day");
  dt::uiTouch(true, 180, 240);  // doigt posé sur « C'est parti » : le bouton s'éclaire
  pump(40);
  snap("press");
  dt::uiTouch(true, 180, 330);  // le doigt glisse hors du bouton : l'appui est annulé
  pump(40);
  dt::uiTouch(false, 180, 330);
  pump(80);
  tap(180, 240);  // C'est parti → pomodoro du créneau 9 h – 10 h
  snap("pomodoro_start");
  at("09:12:00");
  snap("pomodoro");
  tap(180, 180);
  snap("timer_menu");
  tap(180, 304);  // Fermer

  at("10:00:06");
  snap("done");
  pump(6000);
  snap("watch_10am");

  at("10:55:01");
  pump(600);
  snap("stand");
  tap(180, 258);  // C'est fait

  dt::uiApplyAgenda("......mm.........m......", 2);  // 11 h – 12 h et 16 h 30
  at("11:20:00");
  snap("meeting");
  at("12:10:00");
  pump(6000);
  snap("watch");

  tap(228, 248);  // icône minuteur
  snap("picker");
  tap(260, 308);  // préréglage suivant
  snap("picker_deep");
  tap(180, 40);   // fermer

  at("13:00:01");
  snap("prompt");
  tap(180, 322);  // Plus tard

  at("15:55:01");
  pump(900);
  snap("stand_timer");
  tap(180, 180);  // le toucher ouvre la carte « debout »
  snap("stand_card");
  tap(180, 258);  // C'est fait
  tap(180, 180);  // menu du minuteur
  tap(180, 238);  // Arrêter
  at("16:10:00");

  dt::uiShowPairing(482913, "MacBook Pro");
  snap("pair");
  dt::uiHidePairing();

  // Fin de journée : un écran resté ouvert laisse place à la nuit, qui s'efface seule le matin.
  at("19:30:00");
  tap(132, 248);  // icône du jour : « Ma journée » reste ouvert
  snap("evening_plan");
  at("20:00:30");
  snap("night");
  tap(180, 180);  // un toucher rallume le cadran
  snap("night_awake");
  at("20:04:30");
  snap("night_again");
  at("07:00:30");
  snap("morning");

  for (int h = 0; h < 7; h++) {
    dt::cfg.hand = (dt::Hand)h;
    snap((std::string("hand_") + std::to_string(h)).c_str());
  }
  return 0;
}
