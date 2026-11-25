// Sauvegarde des réglages dans la NVS. Le bloc est versionné : un changement de structure
// remet les valeurs par défaut au lieu de lire des octets décalés.
#include <Preferences.h>
#include <stddef.h>

#include "config.h"

namespace dt {

Settings cfg;

namespace {
constexpr uint32_t kVersion = 3;
Preferences prefs;
}  // namespace

void loadSettings() {
  prefs.begin("desk", true);
  const uint32_t version = prefs.getUInt("ver", 0);
  // Un bloc plus court vient d'une version qui n'avait pas encore les derniers champs : on lit
  // ce qu'il contient, les nouveaux champs gardent leur valeur par défaut.
  const size_t stored = prefs.getBytesLength("cfg");
  if ((version == 2 || version == kVersion) && stored > 0 && stored <= sizeof(Settings)) {
    prefs.getBytes("cfg", &cfg, stored);
    // Réglages enregistrés avant le choix de la langue : la carte était alors en français, elle
    // le reste malgré le passage du défaut à l'anglais.
    if (stored <= offsetof(Settings, lang)) cfg.lang = Lang::Fr;
  }
  prefs.end();
  // Le fuseau ne se règle pas depuis la page web : celui du firmware fait foi, pour qu'un
  // changement dans config.h suivi d'un flash s'applique aussi à une carte déjà réglée.
  strlcpy(cfg.tz, Settings().tz, sizeof(cfg.tz));
  // Version 2 : la nuit commençait à 22 h et la luminosité ne baissait que de moitié. Les anciennes
  // valeurs par défaut prennent les nouvelles ; une valeur choisie à la main est gardée.
  if (version == 2) {
    if (cfg.nightFrom == 22 * 60) cfg.nightFrom = 20 * 60;
    if (cfg.nightBrightness == 120) cfg.nightBrightness = 50;
  }
}

void saveSettings() {
  prefs.begin("desk", false);
  prefs.putUInt("ver", kVersion);
  prefs.putBytes("cfg", &cfg, sizeof(Settings));
  prefs.end();
}

}  // namespace dt
