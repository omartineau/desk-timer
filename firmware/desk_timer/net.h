#pragma once

namespace dt {

// Wi-Fi (portail de configuration au premier démarrage), heure NTP, passerelle calendrier
// trouvée en Bonjour, et page de réglages sur http://minuteur.local/.
void netBegin();
void netLoop();

}  // namespace dt
