// Minuteur de bureau — Waveshare ESP32-S3-Touch-AMOLED-1.75C (466 × 466).
//
// Un cadran de montre qui montre la journée (rendez-vous du calendrier en jaune, créneaux focus
// en violet), demande le matin « Tu es là ? », lance seul un pomodoro au début d'un créneau focus
// et un minuteur jaune au début d'un rendez-vous, et rappelle sans bruit de passer debout.
// La maquette de référence est `prototypes/desk_timer/index.html`.
//
// Matériel : dalle CO5300 en QSPI, tactile CST9217, codec ES8311, bouton Key1 sur GPIO0.
// La carte est posée prise USB en haut : affichage et tactile tournés de 180°.
// Affichage par LVGL 8 : un seul objet plein écran redessiné à la demande (voir ui.cpp).

#include <Arduino.h>
#include <Arduino_GFX_Library.h>
#include <Wire.h>
#include <lvgl.h>
#include <time.h>

#include "TouchDrvCSTXXX.hpp"
#include "audio.h"
#include "config.h"
#include "net.h"
#include "pairing.h"
#include "pin_config.h"
#include "ui.h"

namespace {

constexpr uint8_t kButtonPin = 0;  // Key1 ; Key2 coupe l'alimentation, il n'est pas utilisé
constexpr float kToLogical = 360.0f / LCD_WIDTH;

Arduino_DataBus *bus = new Arduino_ESP32QSPI(LCD_CS, LCD_SCLK, LCD_SDIO0, LCD_SDIO1, LCD_SDIO2, LCD_SDIO3);
Arduino_CO5300 *display = new Arduino_CO5300(bus, LCD_RESET, 0, LCD_WIDTH, LCD_HEIGHT, 6, 0, 0, 0);
TouchDrvCST92xx touch;
bool touchReady = false;

lv_disp_draw_buf_t drawBuf;
lv_disp_drv_t dispDrv;

// La dalle CO5300 n'accepte que des zones alignées sur deux pixels.
void rounder(lv_disp_drv_t *, lv_area_t *a) {
  if (a->x1 % 2) a->x1--;
  if (a->y1 % 2) a->y1--;
  if (a->x2 % 2 == 0) a->x2++;
  if (a->y2 % 2 == 0) a->y2++;
}

void flush(lv_disp_drv_t *drv, const lv_area_t *a, lv_color_t *px) {
  display->draw16bitRGBBitmap(a->x1, a->y1, (uint16_t *)&px->full, a->x2 - a->x1 + 1, a->y2 - a->y1 + 1);
  lv_disp_flush_ready(drv);
}

void beginDisplay() {
  display->begin();
  display->setBrightness(dt::cfg.brightness);
  display->fillScreen(0x0000);
  lv_init();
  // Deux tampons de 40 lignes (37 Ko chacun) en mémoire interne pour le DMA : assez pour un
  // dessin fluide, en laissant au Wi-Fi la mémoire interne dont il a besoin.
  const size_t pixels = LCD_WIDTH * 40;
  auto *b1 = (lv_color_t *)heap_caps_malloc(pixels * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  auto *b2 = (lv_color_t *)heap_caps_malloc(pixels * sizeof(lv_color_t), MALLOC_CAP_DMA | MALLOC_CAP_INTERNAL);
  lv_disp_draw_buf_init(&drawBuf, b1, b2, pixels);  // b2 nul : LVGL travaille avec un seul tampon
  lv_disp_drv_init(&dispDrv);
  dispDrv.hor_res = LCD_WIDTH;
  dispDrv.ver_res = LCD_HEIGHT;
  dispDrv.flush_cb = flush;
  dispDrv.rounder_cb = rounder;
  dispDrv.draw_buf = &drawBuf;
  // Carte posée prise USB en haut : tout l'affichage est tourné de 180°. La rotation est faite
  // par LVGL, la dalle CO5300 n'offrant pas de miroir matériel fiable.
  dispDrv.sw_rotate = 1;
  dispDrv.rotated = LV_DISP_ROT_180;
  // Diagnostic : durée de chaque rafraîchissement de l'écran.
  dispDrv.monitor_cb = [](lv_disp_drv_t *, uint32_t ms, uint32_t px) {
    if (dt::uiRenderLog()) Serial.printf("RENDER %u ms %u px\n", ms, px);
  };
  lv_disp_drv_register(&dispDrv);
}

void beginTouch() {
  pinMode(TP_INT, INPUT_PULLUP);
  touch.setPins(TP_RST, TP_INT);
  touchReady = touch.begin(Wire, 0x5A, IIC_SDA, IIC_SCL);
  if (touchReady) {
    touch.setMaxCoordinates(LCD_WIDTH, LCD_HEIGHT);
    touch.setMirrorXY(true, true);
  } else {
    Serial.println("TOUCH_ERROR");
  }
}

// Tactile lu par une tâche à part, sur le cœur 0, toutes les 10 ms : un appui n'est jamais perdu
// pendant que l'écran se dessine. Le CST9217 n'annonce un doigt que par une brève impulsion sur
// sa broche INT (pas un niveau tenu) : on interroge donc directement la position du doigt.
struct TouchEvent {
  bool down;
  float x, y;
};
QueueHandle_t touchQueue = nullptr;

void touchTask(void *) {
  bool down = false;
  int misses = 0;
  float lx = 0, ly = 0;
  for (;;) {
    int16_t x[5], y[5];
    if (touch.getPoint(x, y, 1) > 0) {
      misses = 0;
      // Même rotation de 180° que l'affichage.
      const float nx = (LCD_WIDTH - 1 - x[0]) * kToLogical, ny = (LCD_HEIGHT - 1 - y[0]) * kToLogical;
      const bool moved = fabsf(nx - lx) > 1.5f || fabsf(ny - ly) > 1.5f;
      lx = nx, ly = ny;
      if (!down || moved) {
        TouchEvent e{true, lx, ly};
        xQueueSend(touchQueue, &e, down ? 0 : pdMS_TO_TICKS(20));  // un glissé peut se perdre, pas un appui
      }
      down = true;
    } else if (down && ++misses >= 3) {
      // Trois lectures vides de suite (30 ms) avant de conclure au relâcher : une lecture manquée
      // ne coupe pas un appui en deux.
      down = false;
      TouchEvent e{false, lx, ly};
      xQueueSend(touchQueue, &e, pdMS_TO_TICKS(20));
    }
    vTaskDelay(pdMS_TO_TICKS(10));
  }
}

void pollTouch() {
  TouchEvent e;
  while (touchQueue && xQueueReceive(touchQueue, &e, 0) == pdTRUE) dt::uiTouch(e.down, e.x, e.y);
}

void pollButton() {
  static bool wasDown = false;
  static uint32_t lastEdge = 0;
  const bool down = digitalRead(kButtonPin) == LOW;
  if (down && !wasDown && millis() - lastEdge > 250) {
    lastEdge = millis();
    dt::uiButton();
  }
  wasDown = down;
}

// Luminosité de nuit entre les heures réglées (par défaut 20 h à 7 h), sinon celle de jour.
void updateBrightness() {
  static uint32_t last = 0;
  static uint8_t current = 0;
  if (millis() - last < 2000) return;
  last = millis();
  time_t now = time(nullptr);
  struct tm t;
  localtime_r(&now, &t);
  const int m = t.tm_hour * 60 + t.tm_min;
  const bool night = now > 1700000000 && dt::isNight(m);
  const uint8_t target = night ? dt::cfg.nightBrightness : dt::cfg.brightness;
  if (target != current) display->setBrightness(current = target);
}

}  // namespace

void setup() {
  Serial.begin(115200);
  // Carte branchée sur un Mac qui ne lit pas le port : sans ce réglage, chaque ligne du journal
  // attend jusqu'à 2 s que quelqu'un la lise, et l'écran se fige d'autant. Mieux vaut la perdre.
  Serial.setTxTimeoutMs(0);
  Serial.println("DESK_TIMER_BOOT");
  dt::loadSettings();
  dt::pairingBegin();
  pinMode(kButtonPin, INPUT_PULLUP);
  Wire.begin(IIC_SDA, IIC_SCL);
  beginDisplay();
  beginTouch();
  dt::uiBegin(lv_scr_act());
  if (!dt::audioBegin()) Serial.println("AUDIO indisponible, le minuteur reste muet");
  dt::netBegin();
  touchQueue = xQueueCreate(32, sizeof(TouchEvent));
  if (touchReady) xTaskCreatePinnedToCore(touchTask, "touch", 3072, nullptr, 2, nullptr, 0);
  Serial.printf("DESK_TIMER_READY heap=%u psram=%u\n", ESP.getFreeHeap(), ESP.getFreePsram());
}

void loop() {
  while (Serial.available()) dt::uiDebugCommand((char)Serial.read());
  dt::netLoop();
  pollTouch();
  pollButton();
  updateBrightness();
  dt::uiUpdate();
  lv_timer_handler();
  delay(dt::uiAnimating() ? 2 : 10);
}
