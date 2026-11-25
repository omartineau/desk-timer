// Vidéo de démonstration du minuteur de bureau, en anglais, 1920 × 1080 à 30 images/s.
//
// Le vrai code d'écran (ui.cpp) joue une journée type, accélérée par moments. Chaque image
// compose : un fond clair, le boîtier rond avec l'écran agrandi, un repère de toucher et une
// légende dessinée avec LVGL en Montserrat. Les images partent brutes vers ffmpeg ; les sons joués
// sont notés dans chimes.txt pour être mixés ensuite.
#include <math.h>
#include <stdio.h>
#include <sys/stat.h>

#include <functional>
#include <string>
#include <vector>

#include "Arduino.h"
#include "config.h"
#include "lvgl.h"
#include "ui.h"

LV_FONT_DECLARE(video_sb64);
LV_FONT_DECLARE(video_m34);
LV_FONT_DECLARE(video_sb28);

extern int64_t simEpochMs;
extern uint32_t simMillis;
extern std::vector<uint16_t> fb;
namespace dt {
extern std::function<void(uint8_t)> chimeHook;
}

namespace {

constexpr int VW = 1920, VH = 1080, FPS = 30;
constexpr int SW = 466;                    // écran simulé
constexpr float DCX = 610, DCY = 540;      // centre du boîtier dans la vidéo
constexpr float SR = 350, BR = 386;        // rayon de l'écran et du boîtier
constexpr int CAP_X = 1080, CAP_W = 760, CAP_H = 420, CAP_Y = 540 - CAP_H / 2;
constexpr uint32_t kBg = 0xe3e6ea;

struct RGB {
  float r, g, b;
};
RGB hex(uint32_t c) { return {float((c >> 16) & 255), float((c >> 8) & 255), float(c & 255)}; }
RGB mix(RGB a, RGB b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
float smooth(float e0, float e1, float x) {
  const float t = clamp01((x - e0) / (e1 - e0));
  return t * t * (3 - 2 * t);
}

std::vector<uint8_t> background;  // fond, ombre et boîtier, calculés une fois
std::vector<uint8_t> frame;
FILE *pipeOut = nullptr;
FILE *chimeLog = nullptr;
int frameIndex = 0;

void buildBackground() {
  background.resize(VW * VH * 3);
  const RGB center = hex(0xeceef1), edge = hex(0xcdd2d8), shadow = hex(0x141823);
  const RGB bezelHi = hex(0x4a4e55), bezelMid = hex(0x2a2d32), bezelLo = hex(0x0e0f11);
  for (int y = 0; y < VH; y++) {
    for (int x = 0; x < VW; x++) {
      const float gx = (x - VW * 0.32f) / VW, gy = (y - VH * 0.45f) / VH;
      RGB c = mix(center, edge, clamp01(sqrtf(gx * gx + gy * gy) * 1.6f));
      // Ombre portée douce sous le boîtier.
      const float ds = hypotf(x - DCX, y - (DCY + 34));
      c = mix(c, shadow, 0.42f * smooth(BR + 70, BR - 30, ds));
      // Boîtier : dégradé éclairé en haut à gauche, liseré sombre autour de l'écran.
      const float d = hypotf(x - DCX, y - DCY);
      if (d <= BR + 1) {
        const float hl = hypotf(x - (DCX - BR * 0.3f), y - (DCY - BR * 0.44f)) / (2 * BR);
        RGB b = hl < 0.38f ? mix(bezelHi, bezelMid, hl / 0.38f) : mix(bezelMid, bezelLo, clamp01((hl - 0.38f) / 0.6f));
        b = mix(b, hex(0x050506), smooth(SR + 14, SR, d));
        c = mix(c, b, clamp01(BR + 1 - d));
      }
      uint8_t *p = &background[(y * VW + x) * 3];
      p[0] = (uint8_t)c.r, p[1] = (uint8_t)c.g, p[2] = (uint8_t)c.b;
    }
  }
}

RGB fbPixel(int x, int y) {
  x = x < 0 ? 0 : x >= SW ? SW - 1 : x;
  y = y < 0 ? 0 : y >= SW ? SW - 1 : y;
  const uint16_t p = fb[y * SW + x];
  return {float(((p >> 11) & 31) * 255 / 31), float(((p >> 5) & 63) * 255 / 63), float((p & 31) * 255 / 31)};
}

// --- Légendes ------------------------------------------------------------------------------

lv_obj_t *capCanvas = nullptr;
std::vector<lv_color_t> capBuf(CAP_W *CAP_H);
struct Caption {
  std::string label, title, body;
  int start = -1;
};
Caption caption;

void renderCaption() {
  lv_canvas_fill_bg(capCanvas, lv_color_hex(kBg), LV_OPA_COVER);
  lv_draw_label_dsc_t d;
  lv_coord_t y = 0;
  auto draw = [&](const std::string &s, const lv_font_t *f, uint32_t c, lv_coord_t gap) {
    if (s.empty()) return;
    lv_draw_label_dsc_init(&d);
    d.font = f;
    d.color = lv_color_hex(c);
    d.line_space = 6;
    lv_point_t size;
    lv_txt_get_size(&size, s.c_str(), f, 0, 6, CAP_W, LV_TEXT_FLAG_NONE);
    lv_canvas_draw_text(capCanvas, 0, y, CAP_W, &d, s.c_str());
    y += size.y + gap;
  };
  // Mise en page centrée verticalement : on mesure d'abord la hauteur totale.
  lv_point_t a{0, 0}, b{0, 0}, c{0, 0};
  if (!caption.label.empty()) lv_txt_get_size(&a, caption.label.c_str(), &video_sb28, 0, 6, CAP_W, LV_TEXT_FLAG_NONE);
  if (!caption.title.empty()) lv_txt_get_size(&b, caption.title.c_str(), &video_sb64, 0, 6, CAP_W, LV_TEXT_FLAG_NONE);
  if (!caption.body.empty()) lv_txt_get_size(&c, caption.body.c_str(), &video_m34, 0, 6, CAP_W, LV_TEXT_FLAG_NONE);
  y = (CAP_H - (a.y + (a.y ? 18 : 0) + b.y + 22 + c.y)) / 2;
  draw(caption.label, &video_sb28, 0x6f61d6, 18);
  draw(caption.title, &video_sb64, 0x1b1e23, 22);
  draw(caption.body, &video_m34, 0x5a6069, 0);
}

void setCaption(const char *label, const char *title, const char *body) {
  caption = {label, title, body, frameIndex};
  renderCaption();
}

// --- Composition d'une image ---------------------------------------------------------------

float tapX = 0, tapY = 0;
int tapStart = -1000;

void composeFrame() {
  frame = background;
  // Écran agrandi, échantillonnage bilinéaire, bord adouci.
  const float scale = SW / (2 * SR);
  for (int y = int(DCY - SR) - 1; y <= int(DCY + SR) + 1; y++) {
    for (int x = int(DCX - SR) - 1; x <= int(DCX + SR) + 1; x++) {
      const float d = hypotf(x + 0.5f - DCX, y + 0.5f - DCY);
      const float cover = clamp01(SR - d + 0.5f);
      if (cover <= 0) continue;
      const float sx = (x + 0.5f - (DCX - SR)) * scale - 0.5f, sy = (y + 0.5f - (DCY - SR)) * scale - 0.5f;
      const int ix = (int)floorf(sx), iy = (int)floorf(sy);
      const float fx = sx - ix, fy = sy - iy;
      const RGB top = mix(fbPixel(ix, iy), fbPixel(ix + 1, iy), fx);
      const RGB bot = mix(fbPixel(ix, iy + 1), fbPixel(ix + 1, iy + 1), fx);
      RGB c = mix(top, bot, fy);
      // Repère de toucher : un anneau blanc qui s'élargit et s'efface.
      const int age = frameIndex - tapStart;
      if (age >= 0 && age < 12) {
        const float tx = DCX - SR + tapX / 360.0f * 2 * SR, ty = DCY - SR + tapY / 360.0f * 2 * SR;
        const float r = 22 + age * 2.2f, dt = fabsf(hypotf(x - tx, y - ty) - r);
        const float a = (1 - age / 12.0f) * 0.85f * clamp01(3.5f - dt);
        c = mix(c, hex(0xffffff), a);
      }
      uint8_t *p = &frame[(y * VW + x) * 3];
      RGB under{float(p[0]), float(p[1]), float(p[2])};
      c = mix(under, c, cover);
      p[0] = (uint8_t)c.r, p[1] = (uint8_t)c.g, p[2] = (uint8_t)c.b;
    }
  }
  // Légende en fondu (0,4 s), mélangée sur le fond.
  const float alpha = clamp01((frameIndex - caption.start) / (0.4f * FPS));
  if (alpha > 0) {
    const RGB bg = hex(kBg);
    for (int y = 0; y < CAP_H; y++) {
      for (int x = 0; x < CAP_W; x++) {
        const uint16_t px = capBuf[y * CAP_W + x].full;
        RGB c{float(((px >> 11) & 31) * 255 / 31), float(((px >> 5) & 63) * 255 / 63), float((px & 31) * 255 / 31)};
        // Le fond de la légende est la couleur moyenne du fond : seul le texte se mélange.
        const float textness = clamp01((fabsf(c.r - bg.r) + fabsf(c.g - bg.g) + fabsf(c.b - bg.b)) / 60.0f);
        uint8_t *p = &frame[((CAP_Y + y) * VW + CAP_X + x) * 3];
        RGB under{float(p[0]), float(p[1]), float(p[2])};
        const RGB out = mix(under, c, alpha * textness);
        p[0] = (uint8_t)out.r, p[1] = (uint8_t)out.g, p[2] = (uint8_t)out.b;
      }
    }
  }
  fwrite(frame.data(), 1, frame.size(), pipeOut);
}

// --- Temps : l'heure de la journée peut défiler plus vite que la vidéo -----------------------

// Une image de vidéo : millis() avance de 1/30 s (animations à vitesse réelle), l'heure murale
// de `speed` fois plus, par pas d'une seconde au plus pour ne sauter aucun événement.
void step(float speed) {
  int64_t wall = (int64_t)(1000.0f / FPS * speed);
  while (wall > 0) {
    const int64_t s = wall > 1000 ? 1000 : wall;
    simEpochMs += s;
    wall -= s;
    dt::uiUpdate();
  }
  simMillis += 1000 / FPS;
  dt::uiUpdate();
  lv_timer_handler();
  lv_obj_invalidate(lv_scr_act());
  lv_refr_now(nullptr);
  composeFrame();
  frameIndex++;
}

void hold(float seconds, float speed = 1) {
  for (int i = 0; i < (int)(seconds * FPS); i++) step(speed);
}

// Avance l'heure jusqu'à hh:mm:ss en `seconds` secondes de vidéo.
void travel(const char *hhmmss, float seconds) {
  int h, m, s = 0;
  sscanf(hhmmss, "%d:%d:%d", &h, &m, &s);
  time_t now = simEpochMs / 1000;
  struct tm t;
  localtime_r(&now, &t);
  t.tm_hour = h, t.tm_min = m, t.tm_sec = s;
  const int64_t target = (int64_t)mktime(&t) * 1000;
  const int frames = (int)(seconds * FPS);
  const float speed = (target - simEpochMs) / (frames * 1000.0f / FPS);
  for (int i = 0; i < frames; i++) step(speed);
  simEpochMs = target;
}

void tap(float x, float y) {
  tapX = x, tapY = y, tapStart = frameIndex;
  dt::uiTouch(true, x, y);
  step(1);
  dt::uiTouch(false, 0, 0);
  step(1);
}

// Glisse le doigt sur le cadran du minuteur, d'une durée à une autre.
void drag(int fromMin, int toMin, float seconds) {
  const int frames = (int)(seconds * FPS);
  for (int i = 0; i <= frames; i++) {
    const float m = fromMin + (toMin - fromMin) * (i / (float)frames);
    const float a = -m / 60.0f * 6.2831853f;
    const float x = 180 + sinf(a) * 100, y = 180 - cosf(a) * 100;
    tapX = x, tapY = y, tapStart = frameIndex - 2;
    dt::uiTouch(true, x, y);
    step(1);
  }
  dt::uiTouch(false, 0, 0);
  step(1);
}

// Centre d'un créneau de « My day » sur la couronne (rayon 150).
void slotPoint(int hour, int minute, float &x, float &y) {
  const float a = fmodf(hour + minute / 60.0f + 0.25f, 12) / 12 * 6.2831853f;
  x = 180 + sinf(a) * 150, y = 180 - cosf(a) * 150;
}

}  // namespace

int runVideo(const char *outDir) {
  mkdir(outDir, 0755);
  dt::cfg.lang = dt::Lang::En;
  dt::uiSetNet(dt::NetState::Ready, nullptr);

  // Canevas de légende, sur un écran LVGL jamais affiché.
  lv_obj_t *hidden = lv_obj_create(nullptr);
  capCanvas = lv_canvas_create(hidden);
  lv_canvas_set_buffer(capCanvas, capBuf.data(), CAP_W, CAP_H, LV_IMG_CF_TRUE_COLOR);

  buildBackground();
  const std::string video = std::string(outDir) + "/video.mp4";
  const std::string cmd = "ffmpeg -loglevel error -y -f rawvideo -pix_fmt rgb24 -s 1920x1080 -r 30 -i - "
                          "-c:v libx264 -preset slow -crf 16 -pix_fmt yuv420p '" + video + "'";
  pipeOut = popen(cmd.c_str(), "w");
  chimeLog = fopen((std::string(outDir) + "/chimes.txt").c_str(), "w");
  dt::chimeHook = [](uint8_t id) { fprintf(chimeLog, "%.3f %u\n", frameIndex / (float)FPS, id); };

  // 08:59:50 : le cadran avant le bonjour.
  travel("08:59:50", 0.04f);
  setCaption("", "Desk timer", "A round companion that keeps your day in view.");
  hold(3.5f);

  travel("09:00:00", 0.4f);
  setCaption("09:00", "Good morning", "Every morning it asks if you're in.");
  hold(2.2f);
  tap(180, 224);  // Yes
  hold(0.4f);

  setCaption("My day", "Plan the day in a few taps", "Tap a half hour to mark it as a meeting or a focus slot.");
  hold(1.4f);
  float x, y;
  slotPoint(9, 30, x, y);
  tap(x, y);  // le second créneau focus redevient libre
  hold(0.8f);
  slotPoint(14, 0, x, y);
  tap(x, y);  // 14 h devient une réunion
  hold(1.4f);
  tap(180, 240);  // Let's go : le créneau focus de 9 h lance son pomodoro

  setCaption("09:00", "Focus slots start on their own", "A 25 + 5 pomodoro fills the slot. No button to press.");
  hold(2.6f);
  // Le pomodoro a démarré quelques secondes après 9 h : la fin du focus tombe vers 9:25:06.
  travel("09:25:04", 4.5f);
  setCaption("09:25", "Gentle chimes, never alarms", "A soft sound marks each focus and each break.");
  hold(2.4f);
  travel("09:30:05", 2.5f);
  hold(3.0f);  // séquence terminée
  tap(180, 180);

  setCaption("Mac app, optional", "Meetings come from your calendar",
             "Every Google calendar synced on your Mac shows up in yellow.");
  hold(1.6f);
  // 11 h – 12 h et 16 h 30 viennent du calendrier ; 14 h, saisi à la main, y figure aussi.
  dt::uiApplyAgenda("......mm....m....m......", 3);
  hold(2.8f);

  setCaption("", "Your day at a glance", "Meetings in yellow, focus in purple, time already gone is hatched.");
  dt::cfg.prompt = dt::PromptMode::Never;  // pas de proposition à 10 h pendant l'accéléré
  travel("10:54:58", 4.5f);
  dt::cfg.prompt = dt::PromptMode::Hour;

  setCaption("10:55", "Time to stand", "Just before a meeting, the edge pulses. Silent, at the corner of your eye.");
  hold(4.5f);
  tap(180, 258);  // Done
  hold(0.6f);

  travel("10:59:59", 1.6f);
  setCaption("11:00", "Every meeting gets its timer", "A yellow timer runs until the meeting ends.");
  hold(2.4f);
  travel("11:59:58", 4.0f);
  hold(4.0f);  // fin du rendez-vous
  tap(180, 180);

  setCaption("", "Any timer, any time", "Pick a preset, or drag around the dial.");
  hold(0.6f);
  tap(228, 248);  // icône minuteur
  hold(1.0f);
  tap(260, 308);  // préréglage suivant
  hold(1.2f);
  drag(50, 40, 1.2f);
  hold(1.2f);
  tap(180, 40);  // fermer

  travel("12:59:59", 2.0f);
  setCaption("13:00", "On the hour, a nudge", "It offers a pomodoro whenever nothing is running.");
  hold(3.2f);
  tap(180, 322);  // Later

  setCaption("ESP32-S3 AMOLED 1.75\"", "With or without a Mac", "English or French. Firmware, Mac app and docs included.");
  hold(4.5f);

  pclose(pipeOut);
  fclose(chimeLog);
  printf("%d images, %.1f s : %s\n", frameIndex, frameIndex / (float)FPS, video.c_str());
  return 0;
}
