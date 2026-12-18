#include "display.h"

#include <Arduino.h>
#include <GxEPD2_BW.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>

#include "frames.h"
#include "refresh_gate.h"

namespace {

// The bear's panel is a 1.54" black/white e-paper (GDEH0154D67-class,
// 200x200, SSD1681). A face changed needs the full waveform and flashes the
// screen; the ladder box alone updates with the fast partial waveform the
// spike (tools/partial_spike) proved usable. refresh_gate.h caps how often
// either happens.
GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(
    GxEPD2_154_D67(kPanelCsPin, kPanelDcPin, kPanelRstPin, kPanelBusyPin));

struct PanelRequest {
  Expression face;
  uint8_t bands;  // signal band 0-3, 0 = no link
};

QueueHandle_t panelQueue = nullptr;

// Top-right corner, the only region every face picture leaves free.
// Rotation 0 window updates want x and w as multiples of 8.
constexpr int16_t kLadderX = 176;
constexpr int16_t kLadderY = 8;
constexpr int16_t kLadderW = 24;
constexpr int16_t kLadderH = 16;
constexpr uint16_t kPartialsPerFull = 500;

// Phone-style ladder: band b fills the bars 0..b-1, band 0 the bare box.
void drawLadder(Adafruit_GFX& g, uint8_t bands) {
  g.fillRect(kLadderX, kLadderY, kLadderW, kLadderH, GxEPD_WHITE);
  for (uint8_t b = 0; b < 3; ++b) {
    if (b >= bands) continue;
    const int16_t h = 5 * (b + 1);
    g.fillRect(kLadderX + 1 + b * 8, kLadderY + kLadderH - h, 6, h - 1,
               GxEPD_BLACK);
  }
}

void drawFace(Adafruit_GFX& g, Expression face, uint8_t bands) {
  g.fillScreen(GxEPD_WHITE);
  g.drawXBitmap(0, 0, frames[static_cast<uint8_t>(face)], kFrameWidth,
                kFrameHeight, GxEPD_BLACK);
  drawLadder(g, bands);
}

void displayTask(void*) {
  // A non-zero baud makes GxEPD2 call Serial.begin() and log busy waits.
  display.init(0);
  display.setRotation(0);
  PanelRequest shown{Expression::Calm, 0};
  bool haveShown = false;
  uint16_t partialsSinceFull = 0;
  uint32_t lastRefreshMs = 0;
  for (;;) {
    PanelRequest req;
    xQueueReceive(panelQueue, &req, portMAX_DELAY);
    PanelRequest newer;
    while (xQueueReceive(panelQueue, &newer, 0) == pdTRUE) req = newer;

    const uint32_t waitMs = refreshWaitMs(haveShown, millis(), lastRefreshMs);
    if (waitMs) {
      vTaskDelay(pdMS_TO_TICKS(waitMs));
      while (xQueueReceive(panelQueue, &newer, 0) == pdTRUE) req = newer;
    }
    if (haveShown && req.face == shown.face && req.bands == shown.bands) {
      continue;
    }

    // A face changed everywhere, so the flashing full waveform; a ladder
    // alone updates its box silently until the spike-proven ghost budget
    // of 500 partials is spent.
    const bool partial = haveShown && req.face == shown.face &&
                         partialsSinceFull < kPartialsPerFull;
    if (partial) {
      drawLadder(display, req.bands);
      display.displayWindow(kLadderX, kLadderY, kLadderW, kLadderH);
      ++partialsSinceFull;
    } else {
      drawFace(display, req.face, req.bands);
      display.display(false);
      partialsSinceFull = 0;
    }
    shown = req;
    haveShown = true;
    lastRefreshMs = millis();
  }
}

}  // namespace

void displayBegin() {
  panelQueue = xQueueCreate(1, sizeof(PanelRequest));
  if (!panelQueue) {
    Serial.println("display: queue create failed");
    return;
  }
  if (xTaskCreatePinnedToCore(displayTask, "display", 4096, nullptr, 1, nullptr,
                              0) != pdPASS) {
    Serial.println("display: task start failed");
  }
}

void displayShow(Expression face, uint8_t bands) {
  if (panelQueue) {
    const PanelRequest req{face, bands};
    xQueueOverwrite(panelQueue, &req);
  }
}
