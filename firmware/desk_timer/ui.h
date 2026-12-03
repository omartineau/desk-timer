#pragma once
#include <lvgl.h>

namespace dt {

enum class NetState : uint8_t { Portal, Connecting, WaitingTime, Ready };

// Interface de l'écran : logique de la journée, minuteurs et dessin.
// Les coordonnées tactiles sont exprimées dans le repère logique de la maquette (360 × 360).
void uiBegin(lv_obj_t *screen);
void uiUpdate();
void uiTouch(bool down, float x, float y);
void uiButton();
// Commandes série de diagnostic : i cadran, d journée, p choix, r pomodoro, m menu, s rappel debout,
// v durée de chaque rafraîchissement.
void uiDebugCommand(char c);
bool uiRenderLog();
void uiSetNet(NetState state, const char *portalName);
// Agenda reçu de l'app Mac : 24 lettres (« m » occupé, « . » libre) et, si l'app les envoie, les
// rendez-vous exacts sous la forme « 660-720,720-780 » (minutes depuis minuit).
void uiApplyAgenda(const char *slots, int events, const char *meetings = nullptr);
// Indique s'il faut rafraîchir vite (animation en cours) : la boucle principale ralentit sinon.
bool uiAnimating();
// Écran d'appairage avec l'app Mac : le code à comparer, puis « Oui » ou « Non ».
void uiShowPairing(uint32_t code, const char *macName);
void uiHidePairing();
// Décalage anti-marquage de l'AMOLED, actif par défaut ; le simulateur le coupe.
void uiSetPixelShift(bool on);

}  // namespace dt
