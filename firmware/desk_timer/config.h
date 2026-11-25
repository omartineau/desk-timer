// Réglages et constantes partagés du minuteur de bureau.
//
// Les valeurs par défaut reprennent celles de la maquette `prototypes/desk_timer/`. Les réglages
// sont gardés dans la NVS et modifiables depuis la page web servie par la carte.
#pragma once

#include <Arduino.h>

namespace dt {

// Journée : 24 demi-heures de 8 h à 20 h, placées comme sur un cadran de 12 heures.
constexpr int kSlots = 24;
constexpr int kDayStart = 8 * 60;

enum class Slot : uint8_t { Free, Meeting, Focus };

// Ordre des sons dans chimes.h.
enum Chime : uint8_t { kAube, kCarillon, kKalimba, kGoutte, kArpege, kVibra };

enum class StandStyle : uint8_t { Pulse, Blink, Comet };
enum class PromptMode : uint8_t { Hour, HalfHour, Never };
// Digital : l'heure en chiffres au centre, sans aiguille. Ajoutée à la fin pour garder les valeurs
// déjà enregistrées.
enum class Hand : uint8_t { Baton, Fine, Dauphine, Gare, Dot, Beam, Digital };
// Les langues s'ajoutent à la fin : la valeur enregistrée reste valable.
enum class Lang : uint8_t { Fr, En, Es, Pt, Zh, Ja };
constexpr int kLangCount = 6;

struct Settings {
  char name[24] = "";       // prénom du bonjour ; vide : « Bonjour » seul
  uint16_t checkin = 9 * 60;  // minutes depuis minuit
  uint16_t amFrom = 9 * 60 + 30, amTo = 11 * 60, pmFrom = 14 * 60 + 30, pmTo = 16 * 60;
  uint8_t lead = 5;
  StandStyle standStyle = StandStyle::Pulse;
  uint8_t standGiveUp = 20;
  PromptMode prompt = PromptMode::Hour;
  uint8_t promptPreset = 0;  // index dans presets()
  bool autoFocus = true;
  bool autoMeeting = true;
  uint8_t pomoFocus = 25, pomoPause = 5, pomoCycles = 4, pomoLong = 15;
  uint32_t focusColor = 0x9c8cf2, pauseColor = 0x5ed3b0;
  uint8_t sndStart = kAube, sndFocusEnd = kCarillon, sndPauseEnd = kKalimba, sndDone = kArpege,
          sndMeetingEnd = kGoutte;
  uint8_t volume = 70;      // 0 à 100
  uint8_t brightness = 230; // luminosité de jour, 0 à 255
  Hand hand = Hand::Digital;
  char bridge[64] = "";     // inutilisé depuis l'app Mac ; gardé pour lire les réglages enregistrés
  char tz[48] = "CET-1CEST,M3.5.0,M10.5.0/3";  // règle POSIX, choisie sur la page de réglages
  // Nuit : de la fin de la journée au matin, l'écran passe en veille et baisse sa luminosité.
  uint8_t nightBrightness = 50;
  uint16_t nightFrom = 20 * 60, nightTo = 7 * 60;
  // Les champs ajoutés se placent ici, à la fin : les réglages déjà enregistrés restent lisibles.
  Lang lang = Lang::En;  // anglais au premier démarrage ; une carte déjà réglée garde sa langue
};

extern Settings cfg;
void loadSettings();
void saveSettings();

// La nuit va de nightFrom à nightTo (minutes depuis minuit) et peut passer minuit.
inline bool isNight(int m) {
  const int from = cfg.nightFrom, to = cfg.nightTo;
  if (from == to) return false;
  return from > to ? (m >= from || m < to) : (m >= from && m < to);
}

// Texte dans la langue choisie. Chaque libellé est écrit en français et en anglais là où il sert ;
// l'espagnol, le portugais, le chinois et le japonais viennent de la table d'i18n.cpp, retrouvés
// par le texte anglais.
const char *translate(const char *en);
inline const char *L(const char *fr, const char *en) {
  return cfg.lang == Lang::Fr ? fr : cfg.lang == Lang::En ? en : translate(en);
}
// Le chinois et le japonais s'affichent avec leurs propres polices (voir ui.cpp).
inline bool cjk() { return cfg.lang == Lang::Zh || cfg.lang == Lang::Ja; }

// Palette de l'écran (RGB 24 bits).
namespace color {
constexpr uint32_t kText = 0xf2f1ec, kDim = 0x8a8d93, kFaint = 0x3a3d42, kFree = 0x24262a;
constexpr uint32_t kMeeting = 0xf5a524, kStand = 0xff5c4d, kLong = 0x4ba3f5, kSun = 0xefb45a;
constexpr uint32_t kFace = 0x141518, kTick = 0x6b6f76, kIconBg = 0x16171a, kLegendFree = 0x55585e;
}  // namespace color

}  // namespace dt
