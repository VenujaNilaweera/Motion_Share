#pragma once
#include <Arduino.h>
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

// Pins are different on each board.
#if CONFIG_IDF_TARGET_ESP32C3
#include "board_c3.h"
#elif CONFIG_IDF_TARGET_ESP32
#include "board_devkit.h"
#else
#error "Only the ESP32 DevKit and the ESP32-C3 are set up"
#endif

#define PING_MS 5000  // ping every 5 seconds

// Must match the AWS thing name and the AWS policy.
#define THING_NAME "emotion_share"
#define PING_TOPIC "emotion_share/ping"
