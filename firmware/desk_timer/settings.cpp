// Sauvegarde des réglages dans la NVS. Le bloc est versionné : un changement de structure
// remet les valeurs par défaut au lieu de lire des octets décalés.
#include <Preferences.h>

#include "config.h"

namespace dt {

Settings cfg;

namespace {
constexpr uint32_t kVersion = 2;
Preferences prefs;
}  // namespace

void loadSettings() {
  prefs.begin("desk", true);
  const uint32_t version = prefs.getUInt("ver", 0);
  // Un bloc plus court vient d'une version qui n'avait pas encore les derniers champs : on lit
  // ce qu'il contient, les nouveaux champs gardent leur valeur par défaut.
  const size_t stored = prefs.getBytesLength("cfg");
  if (version == kVersion && stored > 0 && stored <= sizeof(Settings)) {
    prefs.getBytes("cfg", &cfg, stored);
  }
  prefs.end();
}

void saveSettings() {
  prefs.begin("desk", false);
  prefs.putUInt("ver", kVersion);
  prefs.putBytes("cfg", &cfg, sizeof(Settings));
  prefs.end();
}

}  // namespace dt
