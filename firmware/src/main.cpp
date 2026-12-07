// Savells Bot - milestone 1: an animated face.
//
// Change the expression by:
//   - pressing the BOOT button (next expression)
//   - tapping the screen (touch version of the board only)
//   - typing an expression name in the serial monitor, e.g. "happy"
#include <Arduino.h>
#include <TFT_eSPI.h>

#include "face.h"
#include "pins.h"

TFT_eSPI tft;
Face face(tft);

static void showEmotion(Emotion e) {
  face.setEmotion(e);
  Serial.printf("emotion: %s\n", emotionName(e));
}

static void nextEmotion() {
  int next = (static_cast<int>(face.emotion()) + 1) %
             static_cast<int>(Emotion::Count);
  showEmotion(static_cast<Emotion>(next));
}

static void printHelp() {
  Serial.println("Type an expression name and press Enter:");
  for (int i = 0; i < static_cast<int>(Emotion::Count); i++) {
    Serial.printf("  %s\n", emotionName(static_cast<Emotion>(i)));
  }
}

static void handleSerial() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\n' || c == '\r') {
      line.trim();
      if (line.length() > 0) {
        Emotion e;
        if (emotionFromName(line, e)) {
          showEmotion(e);
        } else {
          printHelp();
        }
      }
      line = "";
    } else if (line.length() < 32) {
      line += c;
    }
  }
}

static void handleButton() {
  static bool wasDown = false;
  static uint32_t lastChangeMs = 0;
  bool down = digitalRead(PIN_BOOT_BUTTON) == LOW;
  uint32_t now = millis();
  if (down != wasDown && now - lastChangeMs > 40) {
    wasDown = down;
    lastChangeMs = now;
    if (down) nextEmotion();
  }
}

static void handleTouch() {
#if BOT_USE_TOUCH
  static bool wasTouched = false;
  static uint32_t lastPollMs = 0;
  uint32_t now = millis();
  if (now - lastPollMs < 50) return;
  lastPollMs = now;
  bool touched = tft.getTouchRawZ() > 400;
  if (touched && !wasTouched) nextEmotion();
  wasTouched = touched;
#endif
}

void setup() {
  Serial.begin(115200);

  // Keep the speaker amplifier off (it hisses when idle) and the RGB LED dark.
  pinMode(PIN_AUDIO_ENABLE, OUTPUT);
  digitalWrite(PIN_AUDIO_ENABLE, HIGH);
  for (int pin : {PIN_LED_RED, PIN_LED_GREEN, PIN_LED_BLUE}) {
    pinMode(pin, OUTPUT);
    digitalWrite(pin, HIGH);
  }
  pinMode(PIN_BOOT_BUTTON, INPUT_PULLUP);

  tft.init();
  tft.setRotation(BOT_ROTATION);
  tft.fillScreen(TFT_BLACK);

  if (!face.begin()) {
    Serial.println("Not enough memory for the face sprites");
    tft.setTextColor(TFT_RED, TFT_BLACK);
    tft.drawString("Out of memory", 10, 10, 2);
    while (true) delay(1000);
  }
  Serial.println("\nSavells Bot is awake.");
  printHelp();
}

void loop() {
  handleSerial();
  handleButton();
  handleTouch();
  face.update();
}
