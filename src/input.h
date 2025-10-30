#pragma once

#include <Arduino.h>
#include <deque>
#include "config.h"

struct ButtonState {
  int pin;
  bool lastLevel;
  bool longPressSent;
  uint32_t lastChange;
};

class InputManager {
 public:
  void begin();
  void update();
  bool pollEvent(ButtonEvent &event);
  bool isPressed(int pin) const;

 private:
  ButtonState states[5];
  std::deque<ButtonEvent> queue;
};

