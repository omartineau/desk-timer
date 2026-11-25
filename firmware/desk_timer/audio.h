#pragma once
#include <stdint.h>

namespace dt {

// Codec ES8311 et sortie I2S. Les sons sont joués par une tâche dédiée : l'appel ne bloque pas.
bool audioBegin();
void playChime(uint8_t id);
const char *chimeName(uint8_t id);
uint8_t chimeCount();

}  // namespace dt
