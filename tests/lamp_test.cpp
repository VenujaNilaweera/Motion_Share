// PC test of the lamp rules:
//   g++ -std=c++11 -Wall -Wextra -Ilib/EmotionLamp tests/lamp_test.cpp -o tests/lamp_test && tests/lamp_test
#include "EmotionLamp.h"

#include <cstdlib>

#define CHECK(x) \
  do { if (!(x)) { printf("FAIL line %d: %s\n", __LINE__, #x); exit(1); } } while (0)

static const Emotion LIST[] = {{"love", 0xFF0000}, {"happy", 0xFFA000}, {"sad", 0x0000FF}};

struct Lamp : EmotionLamp {
  uint32_t t;
  explicit Lamp(uint32_t start = 0) : EmotionLamp(LIST, 3), t(start) {}
  void run(bool down, uint32_t ms) {
    for (uint32_t i = 0; i < ms; i += 5) button(down, t += 5);
  }
  void press(uint32_t ms = 100) { run(true, ms); run(false, 100); }
  bool shows(const char* n) const { return strcmp(shown().name, n) == 0; }
};

int main() {
  {  // short presses step through the list and wrap round
    Lamp a;
    CHECK(a.shows("off") && !a.needSend(a.t));
    a.press(); CHECK(a.shows("love"));
    a.press(); CHECK(a.shows("happy"));
    a.press(); CHECK(a.shows("sad"));
    a.press(); CHECK(a.shows("love"));
  }
  {  // contact bounce is ignored; a long press turns off exactly once
    Lamp a;
    for (int i = 0; i < 20; i++) a.run(i % 2, 10);
    a.run(false, 100);
    CHECK(a.shows("off") && a.choiceNumber() == 0);
    a.press();
    a.press(3000);
    CHECK(a.shows("off") && a.choiceNumber() == 2 && a.shown().color == 0);
  }
  {  // sent only after the button is still, repeated until confirmed
    Lamp a;
    a.press();
    CHECK(!a.needSend(a.t));
    a.press();
    a.run(false, 1000);
    CHECK(!a.needSend(a.t));
    a.run(false, 500);
    CHECK(a.needSend(a.t));
    a.markSent(a.t);
    CHECK(!a.needSend(a.t + 2999) && a.needSend(a.t + 3000));
    CHECK(a.onShadow(7, "happy", 0xFFA000));
    a.confirmed(a.choiceNumber());
    CHECK(!a.needSend(a.t + 3000) && a.shows("happy"));
  }
  {  // a late confirmation must not cancel a newer choice
    Lamp a;
    a.press();
    uint32_t first = a.choiceNumber();
    a.press();
    a.onShadow(1, "love", 0xFF0000);
    a.confirmed(first);
    CHECK(a.shows("happy") && a.needSend(a.t + 5000));
  }
  {  // both choose at once: AWS orders them, both lamps end the same
    Lamp a, b;
    a.press();
    b.press(); b.press();
    a.onShadow(1, "love", 0xFF0000); a.confirmed(a.choiceNumber());
    a.onShadow(2, "happy", 0xFFA000);
    b.onShadow(2, "happy", 0xFFA000); b.confirmed(b.choiceNumber());
    CHECK(!b.onShadow(1, "love", 0xFF0000));  // arrives late
    CHECK(a.shows("happy") && b.shows("happy") && a.version() == b.version());
    a.press();  // stepping continues from the shared emotion
    CHECK(a.shows("sad"));
  }
  {  // long names are cut safely; millis() rollover
    Lamp a(0xFFFFFF00);
    CHECK(a.onShadow(1, "a very very very long name", 1));
    CHECK(strlen(a.shown().name) == 15);
    a.press();
    a.run(false, 1500);
    CHECK(a.shows("love") && a.needSend(a.t));
  }
  puts("All lamp tests passed");
}
