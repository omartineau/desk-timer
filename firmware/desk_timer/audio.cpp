// Lecture des sons : PCM mono 22 050 Hz dupliqué sur les deux voies I2S vers l'ES8311.
//
// L'initialisation du codec suit l'exemple Waveshare 07_ES8311. L'amplificateur (broche PA)
// n'est alimenté que pendant la lecture pour éviter le souffle au repos.
#include "audio.h"

#include <Arduino.h>
#include <ESP_I2S.h>
#include <Wire.h>

#include "chimes.h"
#include "config.h"
#include "es8311.h"

namespace dt {

namespace {

constexpr int kMclk = 16, kBclk = 9, kWs = 45, kDout = 8, kDin = 10, kPa = 46;
constexpr int kCodecVolume = 80;  // volume du codec ; le réglage utilisateur agit en numérique

I2SClass i2s;
QueueHandle_t queue = nullptr;
bool ready = false;

void playerTask(void *) {
  static int16_t frame[2 * 256];
  uint8_t id;
  for (;;) {
    if (xQueueReceive(queue, &id, portMAX_DELAY) != pdTRUE || id >= CHIME_COUNT) continue;
    const ChimeData &c = kChimes[id];
    // Courbe de volume quadratique, comme dans la maquette.
    const float gain = (cfg.volume / 100.0f) * (cfg.volume / 100.0f) * 1.4f;
    digitalWrite(kPa, HIGH);
    delay(5);
    for (size_t i = 0; i < c.samples; i += 256) {
      const size_t n = min<size_t>(256, c.samples - i);
      for (size_t k = 0; k < n; k++) {
        const int32_t v = constrain((int32_t)(c.pcm[i + k] * gain), -32768, 32767);
        frame[2 * k] = frame[2 * k + 1] = (int16_t)v;
      }
      i2s.write((const uint8_t *)frame, n * 4);
      // Un nouveau son interrompt le précédent.
      if (uxQueueMessagesWaiting(queue)) break;
    }
    memset(frame, 0, sizeof(frame));
    i2s.write((const uint8_t *)frame, sizeof(frame));
    if (!uxQueueMessagesWaiting(queue)) digitalWrite(kPa, LOW);
  }
}

}  // namespace

bool audioBegin() {
  pinMode(kPa, OUTPUT);
  digitalWrite(kPa, LOW);
  i2s.setPins(kBclk, kWs, kDout, kDin, kMclk);
  if (!i2s.begin(I2S_MODE_STD, CHIME_RATE, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO, I2S_STD_SLOT_BOTH)) {
    Serial.println("AUDIO_I2S_ERROR");
    return false;
  }
  es8311_handle_t codec = es8311_create(0, ES8311_ADDRRES_0);
  const es8311_clock_config_t clk = {
      .mclk_inverted = false,
      .sclk_inverted = false,
      .mclk_from_mclk_pin = true,
      .mclk_frequency = CHIME_RATE * 256,
      .sample_frequency = CHIME_RATE,
  };
  if (!codec || es8311_init(codec, &clk, ES8311_RESOLUTION_16, ES8311_RESOLUTION_16) != ESP_OK ||
      es8311_sample_frequency_config(codec, clk.mclk_frequency, clk.sample_frequency) != ESP_OK ||
      es8311_voice_volume_set(codec, kCodecVolume, nullptr) != ESP_OK) {
    Serial.println("AUDIO_CODEC_ERROR");
    return false;
  }
  queue = xQueueCreate(4, sizeof(uint8_t));
  xTaskCreatePinnedToCore(playerTask, "chimes", 4096, nullptr, 3, nullptr, 0);
  ready = true;
  return true;
}

void playChime(uint8_t id) {
  if (!ready) return;
  xQueueReset(queue);
  xQueueSend(queue, &id, 0);
}

const char *chimeName(uint8_t id) { return id < CHIME_COUNT ? L(kChimes[id].name, kChimes[id].name_en) : "?"; }
uint8_t chimeCount() { return CHIME_COUNT; }

}  // namespace dt
