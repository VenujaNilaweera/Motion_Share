#pragma once
#include <EmotionLamp.h>

// The feelings, in the order the button steps through them. Use the same list
// on both boards. Names: up to 15 letters.
static const Emotion EMOTIONS[] = {
    {"love", 0xFF0000},      // red
    {"miss you", 0x8000FF},  // purple
    {"happy", 0xFFA000},     // yellow
    {"calm", 0x00FF00},      // green
    {"sad", 0x0000FF},       // blue
    {"need a hug", 0xFF2060} // pink
};

#define BUTTON_PIN 0      // 0 = the BOOT button already on the board
#define STATUS_LED_PIN 2  // on-board LED: ON while your partner's lamp is online

// 1 = common RGB LED with 4 legs, 0 = WS2812 / NeoPixel
#define LED_IS_4PIN_RGB 1

// Used when LED_IS_4PIN_RGB is 1
#define LED_R_PIN 25
#define LED_G_PIN 26
#define LED_B_PIN 27
#define LED_COMMON_ANODE 0  // set to 1 if the long leg goes to 3.3 V

// Used when LED_IS_4PIN_RGB is 0
#define LED_DATA_PIN 25

#define PING_MS 5000  // ping every 5 seconds

// Must match the AWS thing name and the AWS policy.
#define THING_NAME "emotion_share"
#define PING_TOPIC "emotion_share/ping"
