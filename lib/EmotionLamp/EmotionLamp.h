#pragma once
// Button handling and "what should the lamp show". No Arduino code here, so it
// can be tested on a PC.
//
// The AWS shadow holds the one shared emotion. AWS numbers every change, so
// both lamps keep the change with the highest version and always agree.
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

struct Emotion {
  char name[16];
  uint32_t color;
};

class EmotionLamp {
 public:
  EmotionLamp(const Emotion* list, size_t count) : list_(list), count_(count) {}

  // Call often. Short press = next emotion, long press = off.
  void button(bool down, uint32_t now) {
    if (down != raw_) {
      raw_ = down;
      rawAt_ = now;
    }
    if (now - rawAt_ < DEBOUNCE_MS) return;
    if (raw_ && !pressed_) {
      pressed_ = true;
      longDone_ = false;
      pressedAt_ = now;
    } else if (pressed_ && raw_ && !longDone_ && now - pressedAt_ >= LONG_MS) {
      longDone_ = true;
      choose(off(), now);
    } else if (pressed_ && !raw_) {
      pressed_ = false;
      if (!longDone_) choose(next(), now);
    }
  }

  // True when the choice must be sent. It waits until the button has been still
  // for a moment, so the partner only sees the final choice, and it repeats
  // until AWS confirms.
  bool needSend(uint32_t now) const {
    if (!pending_ || now - chosenAt_ < SETTLE_MS) return false;
    return !sent_ || now - sentAt_ >= RETRY_MS;
  }
  void markSent(uint32_t now) {
    sent_ = true;
    sentAt_ = now;
  }

  // Identifies the current choice, so its confirmation can be recognised.
  uint32_t choiceNumber() const { return choice_; }

  // AWS confirmed our choice number n.
  void confirmed(uint32_t n) {
    if (n == choice_) pending_ = false;
  }

  // New shared state from the shadow. Returns true if it was newer.
  bool onShadow(uint32_t version, const char* name, uint32_t color) {
    if (version <= version_) return false;
    version_ = version;
    snprintf(shared_.name, sizeof(shared_.name), "%s", name);
    shared_.color = color;
    return true;
  }

  // Our own choice shows at once; otherwise the shared emotion.
  const Emotion& shown() const { return pending_ ? mine_ : shared_; }
  uint32_t version() const { return version_; }

 private:
  static const uint32_t DEBOUNCE_MS = 30, LONG_MS = 1000, SETTLE_MS = 1500, RETRY_MS = 3000;

  static Emotion off() { return Emotion{"off", 0}; }

  Emotion next() const {
    for (size_t i = 0; i < count_; i++)
      if (strcmp(list_[i].name, shown().name) == 0) return list_[(i + 1) % count_];
    return list_[0];
  }

  void choose(const Emotion& e, uint32_t now) {
    mine_ = e;
    pending_ = true;
    sent_ = false;
    chosenAt_ = now;
    choice_++;
  }

  const Emotion* list_;
  size_t count_;
  Emotion shared_ = off(), mine_ = off();
  uint32_t version_ = 0, choice_ = 0;
  bool pending_ = false, sent_ = false;
  bool raw_ = false, pressed_ = false, longDone_ = false;
  uint32_t rawAt_ = 0, pressedAt_ = 0, chosenAt_ = 0, sentAt_ = 0;
};
