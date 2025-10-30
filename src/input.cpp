#include "input.h"

void InputManager::begin() {
  int pins[5] = {PIN_BTN_UP, PIN_BTN_DOWN, PIN_BTN_A, PIN_BTN_B, PIN_BTN_C};
  for (int i = 0; i < 5; ++i) {
    pinMode(pins[i], INPUT_PULLUP);
    states[i] = {pins[i], true, false, 0};
  }
}

void InputManager::update() {
  uint32_t now = millis();
  for (int i = 0; i < 5; ++i) {
    int pin = states[i].pin;
    bool level = digitalRead(pin);
    if (level != states[i].lastLevel) {
      if (now - states[i].lastChange >= BUTTON_DEBOUNCE_MS) {
        states[i].lastLevel = level;
        states[i].lastChange = now;
        if (!level) {
          queue.push_back({pin, true, false});
        } else {
          queue.push_back({pin, false, false});
          states[i].longPressSent = false;
        }
      }
    } else if (!level && !states[i].longPressSent && (now - states[i].lastChange >= BUTTON_LONGPRESS_MS)) {
      states[i].longPressSent = true;
      queue.push_back({pin, true, true});
    }
  }
}

bool InputManager::pollEvent(ButtonEvent &event) {
  if (queue.empty()) return false;
  event = queue.front();
  queue.pop_front();
  return true;
}

bool InputManager::isPressed(int pin) const {
  for (const auto &state : states) {
    if (state.pin == pin) {
      return !digitalRead(pin);
    }
  }
  return false;
}

