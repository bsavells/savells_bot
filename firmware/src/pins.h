// Board pins that are not handled by TFT_eSPI (see platformio.ini for LCD pins).
#pragma once

constexpr int PIN_BOOT_BUTTON = 0;   // BOOT button, low when pressed
constexpr int PIN_AUDIO_ENABLE = 4;  // speaker amplifier enable, active LOW
constexpr int PIN_AUDIO_DAC = 26;    // DAC output to the amplifier
constexpr int PIN_LED_RED = 22;      // RGB LED, common anode: LOW = on
constexpr int PIN_LED_GREEN = 16;
constexpr int PIN_LED_BLUE = 17;
constexpr int PIN_BATTERY_ADC = 34;
