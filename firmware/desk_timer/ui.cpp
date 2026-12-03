// Écran du minuteur de bureau : logique de la journée, minuteurs et dessin.
//
// Portage de la maquette `prototypes/desk_timer/index.html`. Le dessin garde le repère logique
// de la maquette (360 × 360, centre 180,180), mis à l'échelle de la dalle 466 × 466. Un seul
// objet LVGL plein écran est redessiné à la demande : chaque écran est une fonction qui trace
// arcs, disques, traits et textes, comme le canvas de la maquette.
#include "ui.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/time.h>
#include <time.h>

#include <functional>
#include <vector>

#include "audio.h"
#include "config.h"
#include "pairing.h"

LV_FONT_DECLARE(font_m14);
LV_FONT_DECLARE(font_m16);
LV_FONT_DECLARE(font_m18);
LV_FONT_DECLARE(font_m24);
LV_FONT_DECLARE(font_m30);
LV_FONT_DECLARE(font_sb20);
LV_FONT_DECLARE(font_sb24);
LV_FONT_DECLARE(font_sb30);
LV_FONT_DECLARE(font_sb40);
LV_FONT_DECLARE(font_sb50);
LV_FONT_DECLARE(font_l84);
// Chinois et japonais : mêmes tailles, avec seulement les caractères de l'écran ; le latin et les
// chiffres viennent de la police Montserrat correspondante (voir tools/desk_timer_fonts.sh).
#define DT_CJK_FONTS(X) X(m14) X(m16) X(m18) X(m24) X(m30) X(sb20) X(sb24) X(sb30) X(sb50)
#define DT_DECLARE_CJK(n) LV_FONT_DECLARE(font_##n##_zh) LV_FONT_DECLARE(font_##n##_ja)
DT_CJK_FONTS(DT_DECLARE_CJK)

namespace dt {

namespace {

// ---------------------------------------------------------------------------------------------
// Temps
// ---------------------------------------------------------------------------------------------

constexpr int64_t kMin = 60000;

int64_t nowMs() {
  struct timeval tv;
  gettimeofday(&tv, nullptr);
  return (int64_t)tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

struct tm localAt(int64_t ms) {
  time_t s = ms / 1000;
  struct tm t;
  localtime_r(&s, &t);
  return t;
}

int minuteOfDay(int64_t ms) {
  struct tm t = localAt(ms);
  return t.tm_hour * 60 + t.tm_min;
}

int dayKey(int64_t ms) {
  struct tm t = localAt(ms);
  return (t.tm_year + 1900) * 1000 + t.tm_yday;
}

String hhmm(int m) {
  char b[8];
  snprintf(b, sizeof(b), "%02d:%02d", (m / 60) % 24, m % 60);
  return String(b);
}

void logLine(const String &msg) {
  Serial.printf("[%s] %s\n", hhmm(minuteOfDay(nowMs())).c_str(), msg.c_str());
}

// ---------------------------------------------------------------------------------------------
// Modèle : journée, minuteurs, rappels
// ---------------------------------------------------------------------------------------------

enum class Kind : uint8_t { Focus, Pause, Long, Meeting };

struct Phase {
  Kind kind;
  uint16_t min;
};

struct Preset {
  const char *id;
  String name, detail;
  std::vector<Phase> phases;
};

enum class Screen : uint8_t { Idle, Checkin, Plan, Picker, Running, Prompt, Done, Away, Night };
enum class Presence : uint8_t { Unknown, Here, Away };

// Rendez-vous exact envoyé par l'app Mac, en minutes depuis minuit. Les demi-heures de la
// couronne ne suffisent pas : deux rendez-vous qui se suivent y forment un seul bloc.
struct Meeting {
  uint16_t start, end;
};
constexpr int kMaxMeetings = 24;

struct Day {
  int key = 0;
  Presence presence = Presence::Unknown;
  bool checkinAsked = false;
  Slot slots[kSlots];
  Meeting meetings[kMaxMeetings];
  uint8_t meetingCount = 0;  // 0 : journée saisie à la main, les blocs de la couronne font foi
  bool standDone[2] = {false, false};
} day;

struct Timer {
  bool active = false;
  Preset preset;
  uint8_t idx = 0;
  int64_t start = 0;
  int64_t pausedAt = 0;  // 0 : en marche
  int meetingFrom = -1;  // minute de début du rendez-vous suivi par le minuteur jaune, sinon -1
} timer;

struct Stand {
  bool active = false;
  uint8_t slot = 0;
  int64_t since = 0, snoozeUntil = 0;
} stand;

struct {
  Screen screen = Screen::Idle;
  int pickerIndex = 0;
  int freeMin = 20;
  bool promptActive = false;
  int64_t promptSince = 0;
  bool menuOpen = false;
  bool standOpen = false;
  uint32_t doneSince = 0;  // millis()
  bool doneMeeting = false;
  int doneCount = 0, doneFocusMin = 0;
  bool dragging = false;
  NetState net = NetState::Connecting;
  String portal;
  int64_t lastMinute = -1;  // dernière minute traitée, en minutes depuis 1970
  int64_t awakeUntil = 0;   // la nuit, un toucher garde le cadran allumé jusque-là
  bool dirty = true;
  bool press = false;        // une zone tactile est surlignée
  uint32_t pressUntil = 0;   // 0 : doigt encore posé ; sinon fin du court éclat après le relâcher
  bool pairing = false;  // écran d'appairage par-dessus tout le reste
  uint32_t pairCode = 0;
  String pairName;
} dev;

void defaultSlots() {
  for (auto &s : day.slots) s = Slot::Free;
  auto set = [](int from, int to, Slot v) {
    for (int m = from; m < to; m += 30) day.slots[(m - kDayStart) / 30] = v;
  };
  set(9 * 60, 10 * 60, Slot::Focus);
  set(15 * 60 + 30, 17 * 60, Slot::Focus);
}

bool hasSlot(int m) { return m >= kDayStart && m < kDayStart + kSlots * 30; }
Slot slotAt(int m) { return hasSlot(m) ? day.slots[(m - kDayStart) / 30] : Slot::Free; }
bool isSlot(int m, Slot v) { return hasSlot(m) && slotAt(m) == v; }

// Rendez-vous connu de l'app Mac qui couvre une partie de la demi-heure commençant en `slot`.
bool listedInSlot(int slot) {
  for (int i = 0; i < day.meetingCount; i++)
    if (day.meetings[i].start < slot + 30 && day.meetings[i].end > slot) return true;
  return false;
}

// Un rendez-vous commence-t-il à la minute `m` ? D'abord ceux de l'app Mac, à la minute près ;
// puis les blocs jaunes saisis à la main dans « Ma journée », à la demi-heure. Un créneau repassé
// en libre ou en focus à la main n'en lance plus.
bool meetingStartsAt(int m) {
  if (!isSlot(m, Slot::Meeting)) return false;
  for (int i = 0; i < day.meetingCount; i++)
    if (day.meetings[i].start == m) return true;
  return m % 30 == 0 && !isSlot(m - 30, Slot::Meeting) && !listedInSlot(m);
}

// Fin du rendez-vous qui commence en `from` : celle donnée par l'app Mac, sinon la fin du bloc.
int meetingEnd(int from) {
  for (int i = 0; i < day.meetingCount; i++)
    if (day.meetings[i].start == from) return day.meetings[i].end;
  int end = (from / 30) * 30 + 30;
  while (isSlot(end, Slot::Meeting)) end += 30;
  return end;
}

// Prochain début de rendez-vous après la minute `after`, ou -1.
int nextMeetingStart(int after) {
  int best = -1;
  for (int x = ((after + 1 + 29) / 30) * 30; x < kDayStart + kSlots * 30; x += 30)
    if (meetingStartsAt(x)) {
      best = x;
      break;
    }
  for (int i = 0; i < day.meetingCount; i++) {
    const int s = day.meetings[i].start;
    if (s > after && (best < 0 || s < best) && meetingStartsAt(s)) best = s;
  }
  return best;
}

std::vector<Preset> presets() {
  std::vector<Preset> out;
  Preset pomo{"pomodoro", L("Pomodoro", "Pomodoro"), String(cfg.pomoFocus) + "/" + cfg.pomoPause + " × " + cfg.pomoCycles, {}};
  for (int i = 0; i < cfg.pomoCycles; i++) {
    pomo.phases.push_back({Kind::Focus, cfg.pomoFocus});
    if (i < cfg.pomoCycles - 1) pomo.phases.push_back({Kind::Pause, cfg.pomoPause});
    else if (cfg.pomoLong > 0) pomo.phases.push_back({Kind::Long, cfg.pomoLong});
  }
  out.push_back(pomo);
  out.push_back({"deep", L("Travail profond", "Deep work"), "50/10 × 2",
                 {{Kind::Focus, 50}, {Kind::Pause, 10}, {Kind::Focus, 50}, {Kind::Pause, 10}}});
  out.push_back({"focus", L("Un focus", "One focus"), String(cfg.pomoFocus) + L(" min", " min"), {{Kind::Focus, cfg.pomoFocus}}});
  out.push_back({"sprint", L("Sprint", "Sprint"), String(15) + L(" min", " min"), {{Kind::Focus, 15}}});
  out.push_back({"free", L("Libre", "Free"), L("glisser pour régler", "drag to set"), {{Kind::Focus, 20}}});
  return out;
}

struct StandSlot {
  int at, target;
  String why;
};

// Rappel « debout » : dans chaque fenêtre, viser le premier rendez-vous qui commence à une heure
// pile ou une demie, sinon la fin de la fenêtre ; tomber `lead` minutes avant, jamais en réunion.
StandSlot standFor(int from, int to) {
  StandSlot r{0, -1, "aucun rendez-vous dans la fenêtre"};
  for (int m = ((from + 29) / 30) * 30; m <= to; m += 30) {
    if (isSlot(m, Slot::Meeting) && (!isSlot(m - 30, Slot::Meeting) || meetingStartsAt(m))) {
      r.target = m;
      r.why = "avant le rendez-vous de " + hhmm(m);
      break;
    }
  }
  if (r.target < 0) r.target = (to / 30) * 30;
  r.at = r.target - cfg.lead;
  while (isSlot(r.at, Slot::Meeting) && r.at > from) {
    r.target -= 30;
    r.at = r.target - cfg.lead;
    r.why = "avant la réunion en cours";
  }
  return r;
}
StandSlot standPlan(int k) { return k == 0 ? standFor(cfg.amFrom, cfg.amTo) : standFor(cfg.pmFrom, cfg.pmTo); }

const char *phaseName(Kind k) {
  switch (k) {
    case Kind::Focus: return L("Focus", "Focus");
    case Kind::Long: return L("Longue pause", "Long break");
    case Kind::Meeting: return L("Rendez-vous", "Meeting");
    default: return L("Pause", "Break");
  }
}
uint32_t phaseColor(Kind k) {
  switch (k) {
    case Kind::Focus: return cfg.focusColor;
    case Kind::Long: return color::kLong;
    case Kind::Meeting: return color::kMeeting;
    default: return cfg.pauseColor;
  }
}

void go(Screen s) {
  dev.press = false;  // le nouvel écran est entièrement redessiné
  dev.screen = s;
  dev.menuOpen = false;
  dev.dirty = true;
}

int64_t phaseRemaining() {
  const int64_t now = timer.pausedAt ? timer.pausedAt : nowMs();
  return (int64_t)timer.preset.phases[timer.idx].min * kMin - (now - timer.start);
}

void startTimer(const Preset &p, int64_t at) {
  timer.active = true;
  timer.preset = p;
  if (strcmp(p.id, "free") == 0) timer.preset.phases = {{Kind::Focus, (uint16_t)dev.freeMin}};
  timer.idx = 0;
  timer.start = at;
  timer.pausedAt = 0;
  timer.meetingFrom = -1;
  dev.promptActive = false;
  go(Screen::Running);
  playChime(cfg.sndStart);
  logLine("Minuteur lancé : " + p.name);
}
void startTimer(const Preset &p) { startTimer(p, nowMs()); }

void stopTimer(const char *why) {
  logLine(why);
  timer.active = false;
  go(Screen::Idle);
}

struct Block {
  int start, end;
};
bool blockAt(int m, Slot kind, Block &b) {
  if (!isSlot(m, kind)) return false;
  b.start = (m / 30) * 30;
  b.end = b.start + 30;
  while (isSlot(b.start - 30, kind)) b.start -= 30;
  while (isSlot(b.end, kind)) b.end += 30;
  return true;
}

// Pomodoro qui remplit le créneau focus de `from` à sa fin.
void startFocusBlock(int from, int64_t at) {
  Block b;
  if (!blockAt(from, Slot::Focus, b)) return;
  const int cycle = cfg.pomoFocus + cfg.pomoPause;
  const int n = (b.end - from) / cycle;
  if (n < 1) return;
  if (timer.active) {
    logLine("Créneau focus : un minuteur tourne déjà, rien lancé");
    return;
  }
  Preset p{"block", L("Pomodoro", "Pomodoro"), String(cfg.pomoFocus) + "/" + cfg.pomoPause + " × " + n, {}};
  for (int i = 0; i < n; i++) {
    p.phases.push_back({Kind::Focus, cfg.pomoFocus});
    p.phases.push_back({Kind::Pause, cfg.pomoPause});
  }
  startTimer(p, at);
}

// Minuteur jaune de rendez-vous, prioritaire sur un minuteur en cours, y compris le rendez-vous
// précédent quand deux se suivent.
void startMeeting(int from, int64_t at) {
  const int end = meetingEnd(from);
  if (end <= from) return;
  if (timer.active) logLine("Minuteur remplacé par le rendez-vous");
  timer.active = false;
  startTimer({"meeting", L("Rendez-vous", "Meeting"), L("jusqu'à ", "until ") + hhmm(end), {{Kind::Meeting, (uint16_t)(end - from)}}}, at);
  timer.meetingFrom = from;
}

void onNewDay(int key) {
  day.key = key;
  day.presence = Presence::Unknown;
  day.checkinAsked = false;
  day.standDone[0] = day.standDone[1] = false;
  day.meetingCount = 0;
  defaultSlots();
  // Un minuteur laissé en pause ne doit pas bloquer la nouvelle journée (bonjour, rappels, focus).
  if (timer.active && timer.pausedAt) {
    timer.active = false;
    go(Screen::Idle);
    logLine("Minuteur en pause arrêté");
  }
  logLine("Nouvelle journée");
}

// Nuit : la journée finie, l'écran passe en veille et ferme ce qui restait ouvert (bonjour sans
// réponse, « Ma journée », proposition). Un minuteur en cours va à son terme ; un toucher rallume
// le cadran quelques minutes. Le matin, le cadran revient seul.
constexpr int64_t kAwakeMs = 2 * kMin;
void checkNight(int64_t t) {
  if (!isNight(minuteOfDay(t))) {
    if (dev.screen == Screen::Night) {
      go(Screen::Idle);
      logLine("Fin de la nuit");
    }
    return;
  }
  // Un minuteur qui tourne va à son terme ; un minuteur en pause n'empêche pas la nuit.
  if (dev.screen == Screen::Night || (timer.active && !timer.pausedAt) || dev.pairing || dev.dragging ||
      t < dev.awakeUntil)
    return;
  if (timer.active) {
    timer.active = false;
    logLine("Minuteur en pause arrêté pour la nuit");
  }
  stand.active = false;
  dev.standOpen = false;
  dev.promptActive = false;
  go(Screen::Night);
  logLine("Nuit");
}

// Évalué une fois par minute : nuit, bonjour, rappels, minuteurs automatiques, propositions.
void onMinute(int64_t t) {
  dev.dirty = true;  // l'heure affichée change à chaque minute, même avant le bonjour
  const int key = dayKey(t);
  if (key != day.key) onNewDay(key);
  const int m = minuteOfDay(t);
  checkNight(t);

  // Le bonjour vient à l'heure prévue, ou dès que possible après : carte allumée en cours de journée,
  // minuteur qui courait à l'heure prévue. Sans réponse, ni rappels debout ni points sur le cadran.
  if (m >= cfg.checkin && hasSlot(m) && day.presence == Presence::Unknown && !day.checkinAsked && !timer.active &&
      dev.screen != Screen::Night) {
    day.checkinAsked = true;
    go(Screen::Checkin);
    logLine("Bonjour affiché");
  }
  if (day.presence != Presence::Here) return;

  for (int k = 0; k < 2; k++) {
    const StandSlot p = standPlan(k);
    if (m == p.at && !day.standDone[k] && !stand.active && !isNight(m)) {
      stand = {true, (uint8_t)k, t, 0};
      dev.dirty = true;
      logLine("Rappel debout, " + p.why);
    }
  }
  if (stand.active) {
    if (stand.snoozeUntil && t >= stand.snoozeUntil) stand.snoozeUntil = 0;
    if (t - stand.since >= (int64_t)cfg.standGiveUp * kMin) {
      logLine("Rappel debout abandonné sans réponse");
      day.standDone[stand.slot] = true;
      stand.active = false;
      dev.standOpen = false;
    }
    dev.dirty = true;
  }

  const int64_t minuteStart = t - (t % kMin);
  if (cfg.autoFocus && m % 30 == 0 && isSlot(m, Slot::Focus) && !isSlot(m - 30, Slot::Focus))
    startFocusBlock(m, minuteStart);
  if (cfg.autoMeeting && meetingStartsAt(m)) startMeeting(m, minuteStart);

  const bool boundary = m % 60 == 0 || (cfg.prompt == PromptMode::HalfHour && m % 30 == 0);
  if (cfg.prompt != PromptMode::Never && boundary && !timer.active && dev.screen == Screen::Idle &&
      hasSlot(m) && slotAt(m) != Slot::Meeting) {
    dev.promptActive = true;
    dev.promptSince = t;
    go(Screen::Prompt);
    logLine("Proposition de minuteur");
  }
  if (dev.screen == Screen::Prompt && dev.promptActive && t - dev.promptSince >= 3 * kMin) {
    dev.promptActive = false;
    go(Screen::Idle);
  }
  dev.dirty = true;  // l'aiguille et la couronne avancent
}

void tickTimer() {
  if (!timer.active || timer.pausedAt) return;
  while (timer.active && phaseRemaining() <= 0) {
    const Phase ended = timer.preset.phases[timer.idx];
    const int64_t over = -phaseRemaining();
    timer.idx++;
    if (timer.idx >= timer.preset.phases.size()) {
      const bool meeting = strcmp(timer.preset.id, "meeting") == 0;
      playChime(meeting ? cfg.sndMeetingEnd : cfg.sndDone);
      dev.doneMeeting = meeting;
      dev.doneCount = 0;
      dev.doneFocusMin = 0;
      for (auto &p : timer.preset.phases)
        if (p.kind == Kind::Focus) dev.doneCount++, dev.doneFocusMin += p.min;
      timer.active = false;
      logLine(meeting ? "Rendez-vous terminé" : "Séquence terminée");
      dev.doneSince = millis();
      go(Screen::Done);
      return;
    }
    timer.start = nowMs() - over;
    playChime(ended.kind == Kind::Focus ? cfg.sndFocusEnd : cfg.sndPauseEnd);
    dev.dirty = true;
  }
}

// ---------------------------------------------------------------------------------------------
// Dessin : primitives dans le repère logique de la maquette
// ---------------------------------------------------------------------------------------------

constexpr float C = 180, R = 180, TAU = 6.28318530718f;
constexpr float kScale = 466.0f / 360.0f;

lv_obj_t *canvasObj = nullptr;
lv_draw_ctx_t *ctx = nullptr;  // nul pendant la passe de mise en page (zones tactiles seules)
int shiftX = 0, shiftY = 0;    // léger décalage anti-marquage de l'AMOLED
bool pixelShift = true;        // coupé par le simulateur : en accéléré, il ferait trembler l'image

inline lv_coord_t px(float v) { return (lv_coord_t)lroundf(v * kScale); }
inline lv_coord_t PX(float v) { return px(v) + shiftX; }
inline lv_coord_t PY(float v) { return px(v) + shiftY; }
inline lv_color_t col(uint32_t hex) { return lv_color_hex(hex); }
inline lv_opa_t opa(float a) { return (lv_opa_t)constrain((int)lroundf(a * 255), 0, 255); }

void pt(float a, float r, float &x, float &y, float cx = C, float cy = C) {
  x = cx + sinf(a) * r;
  y = cy - cosf(a) * r;
}

// Arc centré sur le rayon r, d'épaisseur w ; angles en radians, 0 en haut, sens horaire.
void arcAt(float cx, float cy, float a0, float a1, float r, float w, uint32_t c, float alpha = 1, bool round = false) {
  if (!ctx || a1 <= a0 || alpha <= 0) return;
  lv_draw_arc_dsc_t d;
  lv_draw_arc_dsc_init(&d);
  d.color = col(c);
  d.width = max<lv_coord_t>(1, px(w));
  d.opa = opa(alpha);
  d.rounded = round;
  int s, e;
  if (a1 - a0 >= TAU - 0.002f) {
    s = 0, e = 360;
  } else {
    s = (int)lroundf(a0 * 180 / PI - 90), e = (int)lroundf(a1 * 180 / PI - 90);
    s = ((s % 360) + 360) % 360;
    e = ((e % 360) + 360) % 360;
    if (s == e) return;
  }
  lv_point_t center{PX(cx), PY(cy)};
  lv_draw_arc(ctx, &d, &center, (uint16_t)(px(r) + d.width / 2), (uint16_t)s, (uint16_t)e);
}
void arc(float a0, float a1, float r, float w, uint32_t c, float alpha = 1, bool round = false) {
  arcAt(C, C, a0, a1, r, w, c, alpha, round);
}
// Secteur plein (part de tarte) du centre au rayon r.
void sector(float a0, float a1, float r, uint32_t c, float alpha = 1) {
  if (!ctx || a1 <= a0) return;
  lv_draw_arc_dsc_t d;
  lv_draw_arc_dsc_init(&d);
  d.color = col(c);
  d.width = px(r);
  d.opa = opa(alpha);
  int s, e;
  if (a1 - a0 >= TAU - 0.002f) {
    s = 0, e = 360;
  } else {
    s = (((int)lroundf(a0 * 180 / PI - 90)) % 360 + 360) % 360;
    e = (((int)lroundf(a1 * 180 / PI - 90)) % 360 + 360) % 360;
    if (s == e) return;
  }
  lv_point_t center{PX(C), PY(C)};
  lv_draw_arc(ctx, &d, &center, (uint16_t)px(r), (uint16_t)s, (uint16_t)e);
}
void disc(float x, float y, float r, uint32_t c, float alpha = 1) {
  if (!ctx) return;
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.bg_color = col(c);
  d.bg_opa = opa(alpha);
  d.radius = LV_RADIUS_CIRCLE;
  lv_area_t a{(lv_coord_t)(PX(x) - px(r)), (lv_coord_t)(PY(y) - px(r)), (lv_coord_t)(PX(x) + px(r)), (lv_coord_t)(PY(y) + px(r))};
  lv_draw_rect(ctx, &d, &a);
}
void line(float x1, float y1, float x2, float y2, float w, uint32_t c, float alpha = 1, bool round = true) {
  if (!ctx) return;
  lv_draw_line_dsc_t d;
  lv_draw_line_dsc_init(&d);
  d.color = col(c);
  d.width = max<lv_coord_t>(1, px(w));
  d.opa = opa(alpha);
  d.round_start = d.round_end = round;
  lv_point_t p1{PX(x1), PY(y1)}, p2{PX(x2), PY(y2)};
  lv_draw_line(ctx, &d, &p1, &p2);
}
void poly(const float *xy, int n, uint32_t c, float alpha = 1) {
  if (!ctx) return;
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.bg_color = col(c);
  d.bg_opa = opa(alpha);
  lv_point_t pts[8];
  for (int i = 0; i < n && i < 8; i++) pts[i] = {PX(xy[2 * i]), PY(xy[2 * i + 1])};
  lv_draw_polygon(ctx, &d, pts, n);
}
void roundRect(float x, float y, float w, float h, float r, uint32_t c, float alpha = 1, bool outline = false,
               float border = 1.5f) {
  if (!ctx) return;
  lv_draw_rect_dsc_t d;
  lv_draw_rect_dsc_init(&d);
  d.radius = px(r);
  if (outline) {
    d.bg_opa = LV_OPA_TRANSP;
    d.border_color = col(c);
    d.border_width = max<lv_coord_t>(1, px(border));
    d.border_opa = opa(alpha);
  } else {
    d.bg_color = col(c);
    d.bg_opa = opa(alpha);
  }
  lv_area_t a{PX(x), PY(y), (lv_coord_t)(PX(x + w) - 1), (lv_coord_t)(PY(y + h) - 1)};
  lv_draw_rect(ctx, &d, &a);
}

// Police à utiliser pour la langue de l'écran.
const lv_font_t *localFont(const lv_font_t *f) {
  if (!cjk()) return f;
  const bool zh = cfg.lang == Lang::Zh;
#define DT_PICK_CJK(n) \
  if (f == &font_##n) return zh ? &font_##n##_zh : &font_##n##_ja;
  DT_CJK_FONTS(DT_PICK_CJK)
#undef DT_PICK_CJK
  return f;
}

int textWidth(const char *s, const lv_font_t *f) {
  f = localFont(f);
  lv_point_t size;
  lv_txt_get_size(&size, s, f, 0, 0, LV_COORD_MAX, LV_TEXT_FLAG_NONE);
  return size.x;
}
// Texte centré verticalement sur y ; align : 0 centre, -1 à gauche de x.
void txt(const String &s, float x, float y, const lv_font_t *f, uint32_t c = color::kText, int align = 0, float alpha = 1) {
  if (!ctx) return;
  f = localFont(f);
  lv_draw_label_dsc_t d;
  lv_draw_label_dsc_init(&d);
  d.color = col(c);
  d.font = f;
  d.opa = opa(alpha);
  const int w = textWidth(s.c_str(), f) + 2;
  const lv_coord_t x1 = align == 0 ? PX(x) - w / 2 : PX(x);
  const lv_coord_t y1 = PY(y) - f->line_height / 2;
  lv_area_t a{x1, y1, (lv_coord_t)(x1 + w), (lv_coord_t)(y1 + f->line_height)};
  lv_draw_label(ctx, &d, &a, s.c_str(), nullptr);
}

void pill(float x, float y, float w, float h, uint32_t c, const char *label, const lv_font_t *f = &font_sb20,
          uint32_t textColor = 0x111111, bool outline = false) {
  roundRect(x - w / 2, y - h / 2, w, h, h / 2, c, 1, outline);
  txt(label, x, y + 1, f, outline ? c : textColor);
}

// ---------------------------------------------------------------------------------------------
// Zones tactiles, reconstruites par une passe de mise en page avant chaque toucher
// ---------------------------------------------------------------------------------------------

struct Hit {
  uint8_t type;  // 0 rectangle, 1 disque, 2 portion de couronne
  float a, b, c, d, e, f;
  std::function<void()> fn;
};
std::vector<Hit> hits;

void onRect(float x, float y, float w, float h, std::function<void()> fn) {
  if (!ctx) hits.push_back({0, x - w / 2, y - h / 2, w, h, 0, 0, fn});
}
void onCircle(float x, float y, float r, std::function<void()> fn) {
  if (!ctx) hits.push_back({1, x, y, r, 0, 0, 0, fn});
}
void onRing(float r0, float r1, float a0, float a1, std::function<void()> fn) {
  if (!ctx) hits.push_back({2, r0, r1, a0, a1, 0, 0, fn});
}

// ---------------------------------------------------------------------------------------------
// Éléments communs
// ---------------------------------------------------------------------------------------------

// Heure du cadran : 14:05 en français, 2:05 en anglais (cadran de 12 heures).
String clockText(int m) {
  char b[8];
  const int h = m / 60 % 24, mm = m % 60;
  if (cfg.lang == Lang::En) snprintf(b, sizeof(b), "%d:%02d", h % 12 == 0 ? 12 : h % 12, mm);
  else snprintf(b, sizeof(b), "%02d:%02d", h, mm);
  return String(b);
}

// Repères du cadran : 9h, 12h, 15h, 18h en français et en portugais ; 9, 12, 3, 6 en anglais, comme
// une horloge ; 9, 12, 15, 18 ailleurs.
String hourLabel(int h) {
  if (cfg.lang == Lang::En) return String(h > 12 ? h - 12 : h);
  if (cfg.lang == Lang::Fr || cfg.lang == Lang::Pt) return String(h) + "h";
  return String(h);
}

float slotAngle(int i) { return fmodf(8 + i / 2.0f, 12) / 12 * TAU; }
uint32_t slotColor(Slot v) {
  return v == Slot::Meeting ? color::kMeeting : v == Slot::Focus ? cfg.focusColor : color::kFree;
}
float clockAngle(int minute) { return fmodf(minute / 60.0f, 12) / 12 * TAU; }

void dayRing(float r, float w) {
  const int nowM = minuteOfDay(nowMs());
  for (int i = 0; i < kSlots; i++) {
    const float a0 = slotAngle(i), a1 = a0 + TAU / 24;
    arc(a0 + 0.02f, a1 - 0.02f, r, w, slotColor(day.slots[i]));
  }
  // Temps écoulé : assombri et hachuré jusqu'à la minute en cours.
  const int elapsed = constrain(nowM - kDayStart, 0, kSlots * 30);
  if (elapsed > 0) {
    const float a0 = slotAngle(0), a1 = a0 + elapsed / (float)(kSlots * 30) * TAU;
    arc(a0, a1, r, w + 1, 0x000000, 0.35f);
    for (float a = a0; a + 0.03f <= a1; a += 0.04f) {
      float x1, y1, x2, y2;
      pt(a, r - w / 2, x1, y1);
      pt(a + 0.03f, r + w / 2, x2, y2);
      line(x1, y1, x2, y2, 1.6f, 0x000000, 0.75f, false);
    }
  }
  if (day.presence == Presence::Here) {
    for (int k = 0; k < 2; k++) {
      float x, y;
      pt(clockAngle(standPlan(k).at), r + w / 2 + 6, x, y);
      disc(x, y, 3.2f, day.standDone[k] ? color::kFaint : color::kStand);
    }
  }
  if (hasSlot(nowM)) {
    float x1, y1, x2, y2;
    pt(clockAngle(nowM), r - w / 2 - 2, x1, y1);
    pt(clockAngle(nowM), r + w / 2 + 2, x2, y2);
    line(x1, y1, x2, y2, 3, color::kText);
  }
}

// Cadran façon minuteur à secteur : 60 minutes, 0 en haut, graduations dans le sens antihoraire.
void timerFace(float minutes, uint32_t c, float r, bool labels, uint64_t skip, float alpha = 1) {
  for (int i = 0; i < 60; i++) {
    const float a = -i / 60.0f * TAU;
    const bool big = i % 5 == 0;
    float x1, y1, x2, y2;
    pt(a, r + 8, x1, y1);
    pt(a, r + (big ? 18 : 13), x2, y2);
    line(x1, y1, x2, y2, big ? 2 : 1, big ? color::kTick : color::kFaint, alpha, false);
    if (labels && big && !(skip & (1ULL << i))) {
      float lx, ly;
      pt(a, r + 31, lx, ly);
      txt(String(i), lx, ly, &font_m14, color::kDim, 0, alpha);
    }
  }
  disc(C, C, r, color::kFace, alpha);
  const float m = constrain(minutes, 0.0f, 60.0f);
  if (m > 0) sector(-m / 60 * TAU, 0, r, c, alpha);
  // Au-delà d'une heure (long rendez-vous), le disque reste plein et un anneau fin autour porte
  // les minutes en plus ; il se vide jusqu'à l'heure restante, puis le secteur prend le relais.
  const float extra = constrain(minutes - 60, 0.0f, 60.0f);
  if (extra > 0) arc(-extra / 60 * TAU, 0, r + 4, 4, c, alpha);
  if (m > 0 && m < 60) {
    float ex, ey;
    pt(-m / 60 * TAU, r, ex, ey);
    line(C, C, ex, ey, 2, 0x000000, 0.35f * alpha, false);
  }
}

void seqBar(const std::vector<Phase> &phases, int current, float y, float w = 120) {
  int total = 0;
  for (auto &p : phases) total += p.min;
  float x = C - w / 2;
  for (size_t i = 0; i < phases.size(); i++) {
    const float pw = phases[i].min / (float)total * w;
    roundRect(x + 1, y - 3, max(2.0f, pw - 2), 6, 3, phaseColor(phases[i].kind), (int)i < current ? 0.3f : 1);
    if ((int)i == current) roundRect(x + 1, y + 6, max(2.0f, pw - 2), 2, 1, color::kText);
    x += pw;
  }
}

String fmtRemain(int64_t ms) {
  const int64_t s = max<int64_t>(0, (ms + 999) / 1000);
  char b[12];
  // Une heure ou plus : heures et minutes (« 1h20 »), les secondes n'y apprendraient rien.
  const int64_t min = (s + 59) / 60;
  if (s >= 3600) snprintf(b, sizeof(b), "%dh%02d", (int)(min / 60), (int)(min % 60));
  else snprintf(b, sizeof(b), "%d:%02d", (int)(s / 60), (int)(s % 60));
  return String(b);
}

void standOverlay(uint32_t t) {
  if (!stand.active || stand.snoozeUntil) return;
  // Modulo 220 s, multiple des trois périodes : un float garde ainsi sa précision après des jours.
  const float ph = (t % 220000) / 1000.0f;
  if (cfg.standStyle == StandStyle::Comet) {
    const float a = fmodf(ph * 0.55f, 1) * TAU;
    for (int i = 0; i < 24; i++) arc(a - (i + 1) * 0.045f, a - i * 0.045f, R - 7, 10, color::kStand, (1 - i / 24.0f) * 0.95f);
  } else {
    const float alpha = cfg.standStyle == StandStyle::Blink ? ((int)(ph * 1.2f) % 2 ? 1 : 0.08f)
                                                           : 0.18f + 0.82f * (0.5f - 0.5f * cosf(ph * TAU / 2.2f));
    arc(0, TAU, R - 7, 12, color::kStand, alpha);
    arc(0, TAU, R - 18, 10, color::kStand, alpha * 0.35f);
  }
}

// ---------------------------------------------------------------------------------------------
// Aiguilles
// ---------------------------------------------------------------------------------------------

void handPoly(float a, std::initializer_list<float> local, uint32_t c) {
  float xy[16];
  int n = 0;
  const float cs = cosf(a), sn = sinf(a);
  auto it = local.begin();
  while (it != local.end() && n < 8) {
    const float lx = *it++, ly = *it++;
    xy[2 * n] = C + lx * cs - ly * sn;
    xy[2 * n + 1] = C + lx * sn + ly * cs;
    n++;
  }
  poly(xy, n, c);
}
void handLine(float a, float from, float to, float w, uint32_t c) {
  // from/to : distances le long de l'aiguille, positives vers la pointe
  float x1, y1, x2, y2;
  pt(a, from, x1, y1);
  pt(a, to, x2, y2);
  line(x1, y1, x2, y2, w, c);
}
void drawHand(float a) {
  switch (cfg.hand) {
    case Hand::Dauphine:
      handPoly(a, {0, -126, -6.5f, -26, 0, 12}, color::kText);
      handPoly(a, {0, -126, 6.5f, -26, 0, 12}, 0xa9aaa5);
      disc(C, C, 4, 0x000000);
      disc(C, C, 2.2f, 0xa9aaa5);
      break;
    case Hand::Gare: {
      handLine(a, -34, 128, 2.2f, color::kText);
      float rx, ry;
      pt(a, -26, rx, ry);
      arcAt(rx, ry, 0, TAU, 7, 2.2f, color::kText);
      disc(C, C, 3.5f, color::kText);
      break;
    }
    case Hand::Dot: {
      float x, y;
      pt(a, 128, x, y);
      disc(x, y, 7, color::kText);
      disc(C, C, 2.5f, color::kFaint);
      break;
    }
    case Hand::Beam:
      for (int i = 0; i < 6; i++) {
        const float r0 = 132 * i / 6.0f, r1 = 132 * (i + 1) / 6.0f;
        arc(a - 0.11f, a + 0.11f, (r0 + r1) / 2, r1 - r0, color::kText, 0.06f * (i + 1));
      }
      handLine(a, 60, 132, 2, color::kText);
      break;
    case Hand::Fine:
      handLine(a, -12, 128, 3, color::kText);
      disc(C, C, 5, color::kText);
      disc(C, C, 2, 0x000000);
      break;
    case Hand::Baton:
    default:
      handPoly(a, {-3.2f, 14, 3.2f, 14, 2.2f, -124, -2.2f, -124}, color::kText);
      handPoly(a, {-2.2f, -124, 2.2f, -124, 2.1f, -104, -2.1f, -104}, color::kSun);
      disc(C, C, 6, color::kText);
      disc(C, C, 2.5f, 0x000000);
      break;
  }
}

// ---------------------------------------------------------------------------------------------
// Écrans
// ---------------------------------------------------------------------------------------------

void iconDay(float x, float y) {
  const float hy = y + 4;
  arcAt(x, hy, -TAU / 4, TAU / 4, 2.75f, 5.5f, color::kSun);  // demi-soleil plein
  for (int deg : {-90, -55, -125, -20, -160}) {
    const float r = deg * PI / 180;
    line(x + cosf(r) * 8.5f, hy + sinf(r) * 8.5f, x + cosf(r) * 11, hy + sinf(r) * 11, 1.6f, color::kSun);
  }
  line(x - 11, hy, x + 11, hy, 1.6f, color::kDim);
}
void iconTimer(float x, float y) {
  arcAt(x, y, 0, TAU, 9, 1.6f, color::kDim);
  arcAt(x, y, -TAU * 0.3f, 0, 3.25f, 6.5f, cfg.focusColor);
}

void drawIdle() {
  dayRing(160, 14);
  for (int h = 8; h <= 20; h++) {
    const float a = (h % 12) / 12.0f * TAU;
    float x1, y1, x2, y2;
    pt(a, 147, x1, y1);
    pt(a, 137, x2, y2);
    line(x1, y1, x2, y2, 2, color::kTick);
    if (h % 3 == 0 && h < 20) {
      float lx, ly;
      pt(a, 122, lx, ly);
      txt(hourLabel(h), lx, ly, &font_m16, color::kDim);
    }
  }
  // Prochain événement, discret, en haut du cadran.
  const int m = minuteOfDay(nowMs());
  int bestAt = 100000;
  String label;
  uint32_t dot = 0;
  auto consider = [&](int at, const char *what, uint32_t c) {
    if (at > m && at < bestAt) bestAt = at, label = String(what) + " " + hhmm(at), dot = c;
  };
  if (day.presence == Presence::Here) {
    for (int k = 0; k < 2; k++)
      if (!day.standDone[k]) consider(standPlan(k).at, L("Debout", "Stand"), color::kStand);
    const int meeting = nextMeetingStart(m);
    if (meeting >= 0) consider(meeting, L("Rendez-vous", "Meeting"), color::kMeeting);
    if (cfg.autoFocus)
      for (int x = ((m + 1 + 29) / 30) * 30; x < kDayStart + kSlots * 30; x += 30)
        if (isSlot(x, Slot::Focus) && !isSlot(x - 30, Slot::Focus)) { consider(x, L("Pomodoro", "Pomodoro"), cfg.focusColor); break; }
  }
  // Heure en chiffres : au centre, le prochain événement juste dessous. Avec une aiguille : en haut.
  const bool digital = cfg.hand == Hand::Digital;
  if (digital) txt(clockText(m), C, 162, &font_l84);
  const float eventY = digital ? 212 : 108;
  if (label.length()) {
    const float w = textWidth(label.c_str(), &font_m16) / kScale;
    disc(C - w / 2 - 4, eventY, 3.5f, dot);
    txt(label, C + 5, eventY, &font_m16);
  }
  // Deux petites icônes.
  const bool here = day.presence == Presence::Here;
  const float iconY = digital ? 262 : 248;
  disc(C - 48, iconY, 19, color::kIconBg);
  iconDay(C - 48, iconY);
  onCircle(C - 48, iconY, 24, [here] { go(here ? Screen::Plan : Screen::Checkin); });
  disc(C + 48, iconY, 19, color::kIconBg);
  iconTimer(C + 48, iconY);
  onCircle(C + 48, iconY, 24, [] { go(Screen::Picker); });

  if (!digital) drawHand(clockAngle(m));
}

void drawCheckin(uint32_t t) {
  const float breathe = 0.5f + 0.5f * sinf((t % 5655) / 5655.0f * TAU);  // période ≈ 5,65 s
  arc(0, TAU, 150, 2, cfg.focusColor, 0.25f + 0.2f * breathe);
  txt(cfg.name[0] ? String(L("Bonjour ", "Morning, ")) + cfg.name : String(L("Bonjour", "Good morning")), C, 104, &font_m30,
      color::kDim);
  txt(L("Tu es là ?", "Are you in?"), C, 148, &font_sb50);
  disc(C, 224, 44, cfg.focusColor);
  txt(L("Oui", "Yes"), C, 225, &font_sb24, 0x141414);
  onCircle(C, 224, 48, [] {
    day.presence = Presence::Here;
    logLine("Présence confirmée");
    go(Screen::Plan);
  });
  // Loin du « Oui » : un toucher de travers couperait les rappels de la journée.
  txt(L("Pas aujourd'hui", "Not today"), C, 318, &font_m18, color::kDim);
  onRect(C, 318, 170, 40, [] {
    day.presence = Presence::Away;
    logLine("Absent aujourd'hui");
    go(Screen::Away);
  });
}

void drawPlan() {
  dayRing(150, 30);
  for (int h : {9, 12, 15, 18}) {
    float x, y;
    pt((h % 12) / 12.0f * TAU, 117, x, y);
    txt(hourLabel(h), x, y, &font_m14, color::kDim);
  }
  for (int i = 0; i < kSlots; i++) {
    onRing(128, 172, slotAngle(i), slotAngle(i) + TAU / 24, [i] {
      day.slots[i] = day.slots[i] == Slot::Free ? Slot::Meeting : day.slots[i] == Slot::Meeting ? Slot::Focus : Slot::Free;
      dev.dirty = true;
    });
  }
  txt(L("Ma journée", "My day"), C, 112, &font_sb24);
  txt(L("Toucher un créneau", "Tap a slot"), C, 134, &font_m14, color::kDim);
  const char *names[3] = {L("Réunion", "Meeting"), L("Focus", "Focus"), L("Libre", "Free")};
  const uint32_t colors[3] = {color::kMeeting, cfg.focusColor, color::kLegendFree};
  float widths[3], total = 0;
  for (int i = 0; i < 3; i++) total += (widths[i] = 13 + textWidth(names[i], &font_m14) / kScale);
  total += 28;
  float lx = C - total / 2;
  for (int i = 0; i < 3; i++) {
    disc(lx + 4.5f, 162, 4.5f, colors[i]);
    txt(names[i], lx + 13, 162, &font_m14, color::kText, -1);
    lx += widths[i] + 14;
  }
  disc(C - 70, 192, 4.5f, color::kStand);
  txt(L("Debout ", "Stand ") + hhmm(standPlan(0).at) + L(" et ", " and ") + hhmm(standPlan(1).at), C - 60, 192, &font_m16, color::kText, -1);
  pill(C, 240, 128, 40, color::kText, L("C'est parti", "Let's go"));
  onRect(C, 240, 128, 40, [] {
    logLine("Journée validée");
    go(Screen::Idle);
    if (cfg.autoFocus && !timer.active) startFocusBlock(minuteOfDay(nowMs()), nowMs());
  });
}

int pickerMinutes() {
  auto list = presets();
  const Preset &p = list[dev.pickerIndex];
  return strcmp(p.id, "free") == 0 ? dev.freeMin : p.phases[0].min;
}
void drawPicker() {
  auto list = presets();
  const Preset &p = list[dev.pickerIndex];
  timerFace(pickerMinutes(), cfg.focusColor, 108, true, (1ULL << 0) | (1ULL << 25) | (1ULL << 30) | (1ULL << 35));
  disc(C, C, 46, 0x000000);
  txt(String(pickerMinutes()), C, C - 8, &font_sb40);
  txt(L("Lancer", "Start"), C, C + 19, &font_m16, cfg.focusColor);
  onCircle(C, C, 46, [] {
    auto l = presets();
    startTimer(l[dev.pickerIndex]);
  });
  roundRect(C - 96, 280, 192, 58, 26, 0x000000, 0.78f);
  txt(p.name, C, 296, &font_sb20);
  txt(p.detail, C, 313, &font_m14, color::kDim);
  // chevrons
  line(C - 78, 301, C - 84, 308, 2, color::kText);
  line(C - 84, 308, C - 78, 315, 2, color::kText);
  line(C + 78, 301, C + 84, 308, 2, color::kText);
  line(C + 84, 308, C + 78, 315, 2, color::kText);
  onRect(C - 80, 308, 44, 48, [] { dev.pickerIndex = (dev.pickerIndex + 4) % 5; dev.dirty = true; });
  onRect(C + 80, 308, 44, 48, [] { dev.pickerIndex = (dev.pickerIndex + 1) % 5; dev.dirty = true; });
  if (p.phases.size() > 1) seqBar(p.phases, -1, 328, 100);
  txt("×", C, 40, &font_m30, color::kDim);
  onCircle(C, 40, 22, [] { go(Screen::Idle); });
}

void drawRunning() {
  const Phase &ph = timer.preset.phases[timer.idx];
  const int64_t rem = phaseRemaining();
  timerFace(rem / (float)kMin, phaseColor(ph.kind), 118, true, timer.preset.phases.size() > 1 ? (1ULL << 30) : 0);
  disc(C, C, 44, 0x000000);
  txt(fmtRemain(rem), C, C - 4, &font_sb30);
  const bool standing = stand.active && !stand.snoozeUntil;
  txt(standing ? L("Debout ?", "Stand up?") : timer.pausedAt ? L("en pause", "paused") : phaseName(ph.kind), C, C + 19, &font_m14,
      standing ? color::kStand : timer.pausedAt ? cfg.focusColor : color::kDim);
  if (timer.preset.phases.size() > 1) seqBar(timer.preset.phases, timer.idx, 330);
  if (!dev.menuOpen) {
    onCircle(C, C, 180, [standing] {
      if (standing) dev.standOpen = true;
      else dev.menuOpen = true;
      dev.dirty = true;
    });
    return;
  }
  // Boutons espacés de 62 : chacun garde sa place, même quand « Phase suivante » manque.
  disc(C, C, R, 0x000000, 0.82f);
  pill(C, 114, 150, 44, color::kText, timer.pausedAt ? L("Reprendre", "Resume") : L("Mettre en pause", "Pause"));
  onRect(C, 114, 150, 44, [] {
    if (timer.pausedAt) timer.start += nowMs() - timer.pausedAt, timer.pausedAt = 0;
    else timer.pausedAt = nowMs();
    dev.menuOpen = false;
    dev.dirty = true;
  });
  if (timer.idx + 1 < timer.preset.phases.size()) {
    pill(C, 176, 150, 44, color::kText, L("Phase suivante", "Next phase"), &font_sb20, 0x111111, true);
    onRect(C, 176, 150, 44, [] {
      timer.start = nowMs() - (int64_t)timer.preset.phases[timer.idx].min * kMin;
      timer.pausedAt = 0;
      dev.menuOpen = false;
    });
  }
  pill(C, 238, 150, 44, color::kStand, L("Arrêter", "Stop"), &font_sb20, 0x111111, true);
  onRect(C, 238, 150, 44, [] { stopTimer("Minuteur arrêté"); });
  txt(L("Fermer", "Close"), C, 304, &font_m18, color::kDim);
  onRect(C, 304, 130, 40, [] { dev.menuOpen = false; dev.dirty = true; });
}

void drawPrompt() {
  auto list = presets();
  const Preset &p = list[min<int>(cfg.promptPreset, 3)];
  timerFace(p.phases[0].min, cfg.focusColor, 112, false, 0, 0.5f);
  disc(C, C, R, 0x000000, 0.6f);
  txt(hhmm(minuteOfDay(dev.promptSince)), C, 76, &font_m24, color::kDim);
  txt(L("On lance un", "Start a"), C, 110, &font_m30);
  String n = p.name;
  n.toLowerCase();
  txt(n + L(" ?", "?"), C, 140, &font_sb30);
  txt(p.detail, C, 166, &font_m16, color::kDim);
  // Trois choix espacés de 58 à 60 : assez pour viser du doigt sur un écran de 4,5 cm.
  pill(C, 204, 140, 44, cfg.focusColor, L("Lancer", "Start"), &font_sb20);
  onRect(C, 204, 140, 44, [] {
    auto l = presets();
    startTimer(l[min<int>(cfg.promptPreset, 3)]);
  });
  txt(L("Choisir un autre", "Pick another"), C, 262, &font_m18);
  onRect(C, 262, 190, 36, [] { dev.promptActive = false; go(Screen::Picker); });
  txt(L("Plus tard", "Later"), C, 322, &font_m18, color::kDim);
  onRect(C, 322, 150, 36, [] { dev.promptActive = false; go(Screen::Idle); });
  const float left = 1 - (nowMs() - dev.promptSince) / (3.0f * kMin);
  if (left > 0) arc(0, TAU * left, 172, 3, color::kFaint, 1, true);
}

constexpr uint32_t kDoneShowMs = 5000;
void drawDone() {
  const float left = 1 - (millis() - dev.doneSince) / (float)kDoneShowMs;
  if (left > 0) arc(0, TAU * left, 172, 3, color::kFaint, 1, true);
  onCircle(C, C, 180, [] { go(Screen::Idle); });
  disc(C, 120, 34, dev.doneMeeting ? color::kMeeting : cfg.pauseColor);
  line(C - 14, 120, C - 4, 131, 5, 0x0b0b0b);
  line(C - 4, 131, C + 15, 110, 5, 0x0b0b0b);
  txt(dev.doneMeeting ? L("Rendez-vous terminé", "Meeting over") : L("Séquence terminée", "Sequence done"), C, 186, &font_sb30);
  if (!dev.doneMeeting)
    txt(String(dev.doneCount) + L(" focus, ", " focus, ") + dev.doneFocusMin + L(" min de travail", " min of work"), C, 214, &font_m18, color::kDim);
}

void drawAway() {
  txt(hhmm(minuteOfDay(nowMs())), C, C - 6, &font_m30, color::kLegendFree);
  txt(L("Rappels coupés aujourd'hui", "Reminders off today"), C, C + 30, &font_m14, color::kLegendFree);
  onCircle(C, C, 150, [] {
    day.presence = Presence::Here;
    go(Screen::Plan);
  });
}

// Nuit : l'heure en gris sous un croissant, rien d'autre à l'écran. Toucher rallume le cadran.
void drawNight() {
  disc(C, 104, 15, color::kLegendFree);
  disc(C + 7, 98, 13, 0x000000);
  txt(clockText(minuteOfDay(nowMs())), C, 178, &font_l84, color::kLegendFree);
  onCircle(C, C, 180, [] { go(Screen::Idle); });
}

void drawStand() {
  const StandSlot plan = standPlan(stand.slot);
  const float x = C, y = 104;
  disc(x, y - 30, 9, color::kStand);
  line(x, y - 16, x, y + 18, 5, color::kStand);
  line(x, y - 8, x - 16, y + 6, 5, color::kStand);
  line(x, y - 8, x + 16, y + 6, 5, color::kStand);
  line(x, y + 18, x - 11, y + 42, 5, color::kStand);
  line(x, y + 18, x + 11, y + 42, 5, color::kStand);
  txt(L("On passe debout ?", "Time to stand?"), C, 176, &font_sb30);
  txt(L("Bureau monté avant ", "Desk up before ") + hhmm(plan.target), C, 202, &font_m18, color::kDim);
  if (timer.active)
    txt(String(phaseName(timer.preset.phases[timer.idx].kind)) + L(" en cours, encore ", " running, ") + fmtRemain(phaseRemaining()) + L("", " left"), C, 223,
        &font_m14, color::kDim);
  pill(C, 258, 140, 44, color::kStand, L("C'est fait", "Done"));
  onRect(C, 258, 140, 44, [] {
    day.standDone[stand.slot] = true;
    stand.active = false;
    dev.standOpen = false;
    logLine("Debout : c'est fait");
    dev.dirty = true;
  });
  txt(L("Dans 5 min", "In 5 min"), C, 320, &font_m18, color::kDim);
  onRect(C, 320, 140, 36, [] {
    stand.snoozeUntil = nowMs() + 5 * kMin;
    dev.standOpen = false;
    dev.dirty = true;
  });
}

void drawNet() {
  if (dev.net == NetState::Portal) {
    txt(L("Wi-Fi à configurer", "Set up Wi-Fi"), C, 120, &font_sb30);
    txt(L("Avec le téléphone, rejoindre", "On your phone, join"), C, 165, &font_m18, color::kDim);
    txt(dev.portal, C, 195, &font_sb24, cfg.focusColor);
    txt(L("puis choisir le réseau du bureau", "then pick your office network"), C, 225, &font_m18, color::kDim);
  } else {
    const float a = (millis() % 1000) / 1000.0f * TAU;
    arc(a, a + 1.2f, 150, 3, cfg.focusColor, 1, true);
    txt(dev.net == NetState::Connecting ? L("Connexion au Wi-Fi", "Connecting to Wi-Fi") : L("Mise à l'heure", "Setting the time"), C, C, &font_m24, color::kDim);
  }
}

// Appairage : le même code doit s'afficher sur le Mac. « Oui » enregistre la clé.
void drawPair() {
  txt(L("Appairer ce Mac ?", "Pair this Mac?"), C, 92, &font_sb24);
  txt(dev.pairName, C, 120, &font_m16, color::kDim);
  char code[8];
  snprintf(code, sizeof(code), "%03u %03u", (unsigned)(dev.pairCode / 1000), (unsigned)(dev.pairCode % 1000));
  txt(code, C, 176, &font_l84);
  txt(L("Même code sur le Mac ?", "Same code on the Mac?"), C, 226, &font_m16, color::kDim);
  pill(C - 66, 280, 108, 44, cfg.focusColor, L("Appairer", "Pair"));
  onRect(C - 66, 280, 108, 44, [] { pairingAnswer(true); });
  pill(C + 66, 280, 108, 44, color::kText, L("Annuler", "Cancel"), &font_sb20, 0x111111, true);
  onRect(C + 66, 280, 108, 44, [] { pairingAnswer(false); });
}

bool standCardVisible() {
  return stand.active && !stand.snoozeUntil && dev.screen != Screen::Checkin && dev.screen != Screen::Plan &&
         (!timer.active || dev.standOpen);
}

void drawPress();  // plus bas, avec les zones tactiles

void drawScreen(uint32_t t) {
  if (dev.net != NetState::Ready) {
    drawNet();
    return;
  }
  if (dev.pairing) {
    drawPair();
    return;
  }
  if (standCardVisible()) {
    drawStand();
  } else {
    switch (dev.screen) {
      case Screen::Idle: drawIdle(); break;
      case Screen::Checkin: drawCheckin(t); break;
      case Screen::Plan: drawPlan(); break;
      case Screen::Picker: drawPicker(); break;
      case Screen::Running: timer.active ? drawRunning() : drawIdle(); break;
      case Screen::Prompt: drawPrompt(); break;
      case Screen::Done: drawDone(); break;
      case Screen::Away: drawAway(); break;
      case Screen::Night: drawNight(); break;
    }
  }
  standOverlay(t);
  drawPress();
}

void drawEvent(lv_event_t *e) {
  ctx = lv_event_get_draw_ctx(e);
  drawScreen(millis());
  ctx = nullptr;
}

void layoutPass() {
  hits.clear();
  ctx = nullptr;
  drawScreen(millis());
}

bool contains(const Hit &h, float x, float y, float slop = 0) {
  if (h.type == 0) return x >= h.a - slop && x <= h.a + h.c + slop && y >= h.b - slop && y <= h.b + h.d + slop;
  if (h.type == 1) return hypotf(x - h.a, y - h.b) <= h.c + slop;
  const float d = hypotf(x - C, y - C);
  float a = atan2f(x - C, -(y - C));
  if (a < 0) a += TAU;
  const float a0 = fmodf(h.c, TAU), a1 = a0 + (h.d - h.c);
  return d >= h.a - slop && d <= h.b + slop && ((a >= a0 && a < a1) || (a + TAU >= a0 && a + TAU < a1));
}

int findHit(float x, float y) {
  for (int i = (int)hits.size() - 1; i >= 0; i--)
    if (contains(hits[i], x, y)) return i;
  return -1;
}

// --- Retour visuel : la zone sous le doigt s'éclaire, et seule cette zone est redessinée -------

Hit pressHit;

// Une zone qui couvre presque tout l'écran (toucher pour ouvrir un menu) n'est pas surlignée :
// l'écran qui s'ouvre suffit comme réponse.
bool pressShown(const Hit &h) { return !(h.type == 1 && h.c >= 100); }

void invalidateLogical(float x1, float y1, float x2, float y2) {
  if (!canvasObj) return;
  lv_area_t a{(lv_coord_t)max(0, PX(x1) - 3), (lv_coord_t)max(0, PY(y1) - 3), (lv_coord_t)min(465, PX(x2) + 3),
              (lv_coord_t)min(465, PY(y2) + 3)};
  lv_obj_invalidate_area(canvasObj, &a);
}

void invalidateHit(const Hit &h) {
  // Marge de 5 : le contour d'appui dépasse la zone de 3 unités.
  if (h.type == 0) return invalidateLogical(h.a - 5, h.b - 5, h.a + h.c + 5, h.b + h.d + 5);
  if (h.type == 1) return invalidateLogical(h.a - h.c - 3, h.b - h.c - 3, h.a + h.c + 3, h.b + h.c + 3);
  float x1 = 1e9, y1 = 1e9, x2 = -1e9, y2 = -1e9;
  for (float a : {h.c, (h.c + h.d) / 2, h.d})
    for (float r : {h.a, h.b}) {
      float x, y;
      pt(a, r, x, y);
      x1 = min(x1, x), y1 = min(y1, y), x2 = max(x2, x), y2 = max(y2, y);
    }
  invalidateLogical(x1, y1, x2, y2);
}

void drawPress() {
  if (!dev.press || !pressShown(pressHit)) return;
  const Hit &h = pressHit;
  // Voile clair (visible sur fond sombre) et contour de la couleur du focus (visible sur un
  // bouton clair), pour qu'un appui se voie quel que soit le bouton.
  const uint32_t ring = cfg.focusColor;
  if (h.type == 0) {
    const float r = min(h.c, h.d) / 2;
    roundRect(h.a, h.b, h.c, h.d, r, 0xffffff, 0.18f);
    roundRect(h.a - 3, h.b - 3, h.c + 6, h.d + 6, r + 3, ring, 1, true, 3);
  } else if (h.type == 1) {
    disc(h.a, h.b, h.c - 3, 0xffffff, 0.18f);
    arcAt(h.a, h.b, 0, TAU, h.c - 1, 3, ring);
  } else {
    arc(h.c, h.d, (h.a + h.b) / 2, h.b - h.a, 0xffffff, 0.45f);
  }
}

int dialMinutes(float x, float y) {
  float a = atan2f(x - C, -(y - C));
  a = fmodf(-a + TAU, TAU);
  int m = (int)lroundf(a / TAU * 60);
  if (m == 0) m = 60;
  return constrain(m, 1, 60);
}

// Rafraîchissement : vite pendant une animation, à la seconde pendant un minuteur.
uint32_t lastInvalidate = 0;
float lastEdge = NAN;  // angle du bord du secteur au dernier dessin du minuteur
int lastShiftSlot = -1;

}  // namespace

// ---------------------------------------------------------------------------------------------
// API
// ---------------------------------------------------------------------------------------------

void uiBegin(lv_obj_t *screen) {
  lv_obj_set_style_bg_color(screen, lv_color_black(), 0);
  lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
  canvasObj = lv_obj_create(screen);
  lv_obj_remove_style_all(canvasObj);
  lv_obj_set_size(canvasObj, 466, 466);
  lv_obj_set_pos(canvasObj, 0, 0);
  lv_obj_clear_flag(canvasObj, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_event_cb(canvasObj, drawEvent, LV_EVENT_DRAW_MAIN, nullptr);
  defaultSlots();
}

void uiSetPixelShift(bool on) {
  pixelShift = on;
  lastShiftSlot = -1;
}

bool uiAnimating() {
  if (dev.net != NetState::Ready && dev.net != NetState::Portal) return true;
  return (stand.active && !stand.snoozeUntil) || dev.screen == Screen::Checkin || dev.screen == Screen::Done ||
         dev.dragging;
}

void uiShowPairing(uint32_t code, const char *macName) {
  dev.pairing = true;
  dev.pairCode = code;
  dev.pairName = macName;
  dev.dirty = true;
}

void uiHidePairing() {
  dev.pairing = false;
  dev.dirty = true;
}

void uiSetNet(NetState state, const char *portalName) {
  if (state != dev.net) dev.dirty = true;
  dev.net = state;
  dev.portal = portalName ? portalName : "";
}

void uiApplyAgenda(const char *slots, int events, const char *meetings) {
  int changed = 0;
  for (int i = 0; i < kSlots && slots[i]; i++) {
    const bool busy = slots[i] == 'm';
    if (busy && day.slots[i] != Slot::Meeting) day.slots[i] = Slot::Meeting, changed++;
    if (!busy && day.slots[i] == Slot::Meeting) day.slots[i] = Slot::Free, changed++;
  }
  // « 660-720,720-780 » : début et fin de chaque rendez-vous, en minutes depuis minuit. Absent
  // (app plus ancienne), la carte retombe sur les blocs de la couronne.
  Meeting list[kMaxMeetings];
  int n = 0;
  for (const char *p = meetings ? meetings : ""; *p && n < kMaxMeetings;) {
    char *e;
    const long a = strtol(p, &e, 10);
    if (e == p || *e != '-') break;
    p = e + 1;
    const long b = strtol(p, &e, 10);
    if (e == p) break;
    p = *e == ',' ? e + 1 : e;
    if (a >= 0 && b > a && b <= 24 * 60) list[n++] = {(uint16_t)a, (uint16_t)b};
  }
  if (n != day.meetingCount || memcmp(list, day.meetings, n * sizeof(Meeting)) != 0) changed++;
  memcpy(day.meetings, list, n * sizeof(Meeting));
  day.meetingCount = n;
  // Rendez-vous en cours déplacé, prolongé ou annulé : le minuteur jaune suit l'agenda.
  if (timer.active && timer.meetingFrom >= 0) {
    const int from = timer.meetingFrom;
    if (!meetingStartsAt(from)) {
      stopTimer("Rendez-vous en cours annulé dans l'agenda");
    } else {
      const int end = meetingEnd(from);
      if (end > from && end - from != timer.preset.phases[0].min) {
        timer.preset.phases[0].min = end - from;
        timer.preset.detail = L("jusqu'à ", "until ") + hhmm(end);
        logLine("Rendez-vous en cours : fin à " + hhmm(end));
      }
    }
  }
  if (changed) {
    logLine(String("Agenda : ") + events + " rendez-vous, " + changed + " créneaux mis à jour");
    dev.dirty = true;
  }
}

void uiUpdate() {
  if (dev.net != NetState::Ready) {
    if (millis() - lastInvalidate > 40) lv_obj_invalidate(canvasObj), lastInvalidate = millis();
    return;
  }
  const int64_t now = nowMs();
  const int64_t minute = now / kMin;
  // Le minuteur qui finit à cette minute se termine avant les lancements automatiques : un
  // rendez-vous ou un créneau focus qui suit immédiatement peut alors partir.
  tickTimer();
  if (dev.lastMinute < 0) {
    // Premier passage après la mise à l'heure : la journée commence ici.
    day.key = dayKey(now);
    dev.lastMinute = minute;
    checkNight(now);
  } else if (minute != dev.lastMinute) {
    dev.lastMinute = minute;
    onMinute(now);
  }
  if (dev.screen == Screen::Done && millis() - dev.doneSince >= kDoneShowMs) go(Screen::Idle);

  // Décalage de 2 px toutes les cinq minutes pour ménager l'AMOLED.
  const int shiftSlot = pixelShift ? (minuteOfDay(now) / 5) % 4 : 0;
  if (shiftSlot != lastShiftSlot) {
    lastShiftSlot = shiftSlot;
    const int dx[4] = {0, 2, 2, 0}, dy[4] = {0, 0, 2, 2};
    shiftX = pixelShift ? dx[shiftSlot] - 1 : 0;
    shiftY = pixelShift ? dy[shiftSlot] - 1 : 0;
    dev.dirty = true;
  }

  // Fin du court éclat laissé sur un bouton dont l'action ne change pas d'écran.
  if (dev.press && dev.pressUntil && millis() >= dev.pressUntil) {
    dev.press = false;
    invalidateHit(pressHit);
  }

  // Rafraîchissement : tout l'écran après un changement, 10 images/s pendant une animation, et
  // chaque seconde pendant un minuteur, seulement le centre et le bord du secteur qui avance.
  const bool runningOnly = timer.active && dev.screen == Screen::Running && !dev.menuOpen && !standCardVisible() &&
                           !dev.pairing;
  const uint32_t since = millis() - lastInvalidate;
  if (dev.dirty || (uiAnimating() && since >= 100) || (!timer.active && since >= 60000) ||
      (timer.active && !runningOnly && !dev.menuOpen && since >= 1000) || (runningOnly && isnan(lastEdge) && since >= 1000)) {
    lv_obj_invalidate(canvasObj);
    lastInvalidate = millis();
    dev.dirty = false;
    lastEdge = runningOnly ? -constrain(phaseRemaining() / (float)kMin, 0.0f, 60.0f) / 60 * TAU : NAN;
  } else if (runningOnly && since >= 1000) {
    const float edge = -constrain(phaseRemaining() / (float)kMin, 0.0f, 60.0f) / 60 * TAU;
    invalidateLogical(C - 46, C - 46, C + 46, C + 46);
    float xa, ya, xb, yb;
    pt(lastEdge, 120, xa, ya);
    pt(edge, 120, xb, yb);
    invalidateLogical(min(C, min(xa, xb)), min(C, min(ya, yb)), max(C, max(xa, xb)), max(C, max(ya, yb)));
    lastEdge = edge;
    lastInvalidate = millis();
  }
}

// Appui : la zone sous le doigt s'éclaire aussitôt ; l'action part au relâcher, sauf si le doigt
// a glissé hors de la zone entre-temps.
void uiTouch(bool down, float x, float y) {
  static bool wasDown = false;
  if (dev.net != NetState::Ready) {
    wasDown = false;
    return;
  }
  if (down) dev.awakeUntil = nowMs() + kAwakeMs;
  if (down && !wasDown) {
    const float d = hypotf(x - C, y - C);
    // Glisser sur le cadran (rayon 108 et ses graduations) règle la durée ; la croix, au-dessus,
    // reste un bouton.
    if (dev.screen == Screen::Picker && !standCardVisible() && !dev.pairing && d > 50 && d < 128 && y < 280) {
      dev.dragging = true;
      dev.pickerIndex = 4;  // Libre
      dev.freeMin = dialMinutes(x, y);
      dev.dirty = true;
    } else {
      layoutPass();
      const int i = findHit(x, y);
      if (dev.press) invalidateHit(pressHit);
      dev.press = i >= 0;
      if (dev.press) {
        pressHit = hits[i];
        dev.pressUntil = 0;
        invalidateHit(pressHit);
      }
    }
  } else if (down && dev.dragging) {
    dev.freeMin = dialMinutes(x, y);
    dev.dirty = true;
  } else if (down && dev.press && !dev.pressUntil && !contains(pressHit, x, y, 14)) {
    dev.press = false;  // doigt sorti de la zone : appui annulé
    invalidateHit(pressHit);
  } else if (!down && wasDown) {
    if (dev.dragging) {
      dev.dragging = false;
    } else if (dev.press && !dev.pressUntil) {
      dev.pressUntil = millis() + 160;
      auto fn = pressHit.fn;  // l'action peut changer d'écran et vider les zones
      fn();
      dev.dirty = true;
    }
  }
  wasDown = down;
}

bool renderLog = false;
bool uiRenderLog() { return renderLog; }

void uiDebugCommand(char c) {
  switch (c) {
    case 'i': timer.active = false; stand.active = false; go(Screen::Idle); break;
    case 'd': go(Screen::Plan); break;
    case 'p': go(Screen::Picker); break;
    case 'r': { auto l = presets(); startTimer(l[0]); break; }
    case 'm': if (timer.active) { go(Screen::Running); dev.menuOpen = true; } break;
    case 's': stand = {true, 0, nowMs(), 0}; break;
    case 'v': renderLog = !renderLog; Serial.printf("RENDER journal %s\n", renderLog ? "actif" : "coupé"); return;
    default: return;
  }
  dev.dirty = true;
  Serial.printf("DEBUG écran %c\n", c);
}

// Bouton Key1 : l'action évidente de l'écran affiché.
void uiButton() {
  if (dev.net != NetState::Ready) return;
  dev.awakeUntil = nowMs() + kAwakeMs;
  // Pendant l'appairage, Key1 ne fait rien : la demande peut venir de n'importe quelle machine du
  // réseau, et seul un toucher sur « Appairer », après avoir comparé le code, doit l'accepter.
  if (dev.pairing) return;
  if (standCardVisible() || (stand.active && !stand.snoozeUntil && timer.active)) {
    day.standDone[stand.slot] = true;
    stand.active = false;
    dev.standOpen = false;
    logLine("Debout : c'est fait (bouton)");
  } else {
    switch (dev.screen) {
      case Screen::Idle: go(Screen::Picker); break;
      case Screen::Picker: {
        auto l = presets();
        startTimer(l[dev.pickerIndex]);
        break;
      }
      case Screen::Running: dev.menuOpen = !dev.menuOpen; break;
      case Screen::Checkin:
        day.presence = Presence::Here;
        go(Screen::Plan);
        break;
      case Screen::Plan:
        go(Screen::Idle);
        if (cfg.autoFocus && !timer.active) startFocusBlock(minuteOfDay(nowMs()), nowMs());
        break;
      case Screen::Prompt: {
        auto l = presets();
        startTimer(l[min<int>(cfg.promptPreset, 3)]);
        break;
      }
      default: go(Screen::Idle); break;
    }
  }
  dev.dirty = true;
}

}  // namespace dt
