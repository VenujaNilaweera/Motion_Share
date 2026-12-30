#pragma once
// ESP32-C3

#define BUTTON_PIN 9  // the BOOT button already on the board

// On-board LED: on while your partner's lamp is online
#define STATUS_LED_PIN 8
#define STATUS_LED_ON LOW  // the C3 SuperMini LED is on when the pin is LOW

// 1 = common RGB LED with 4 legs, 0 = WS2812 / NeoPixel
#define LED_IS_4PIN_RGB 1

// Used when LED_IS_4PIN_RGB is 1
#define LED_R_PIN 3
#define LED_G_PIN 4
#define LED_B_PIN 5
#define LED_COMMON_ANODE 0  // set to 1 if the long leg goes to 3.3 V

// Used when LED_IS_4PIN_RGB is 0
#define LED_DATA_PIN 3
