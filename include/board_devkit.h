#pragma once
// ESP32 DevKit

#define BUTTON_PIN 0  // the BOOT button already on the board

// On-board LED: on while your partner's lamp is online
#define STATUS_LED_PIN 2
#define STATUS_LED_ON HIGH

// 1 = common RGB LED with 4 legs, 0 = WS2812 / NeoPixel
#define LED_IS_4PIN_RGB 1

// Used when LED_IS_4PIN_RGB is 1
#define LED_R_PIN 25
#define LED_G_PIN 26
#define LED_B_PIN 27
#define LED_COMMON_ANODE 0  // set to 1 if the long leg goes to 3.3 V

// Used when LED_IS_4PIN_RGB is 0
#define LED_DATA_PIN 25
