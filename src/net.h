#pragma once

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <functional>
#include <cstring>
#include "config.h"

using StatusCallback = std::function<void(const String &, bool)>;

class NetworkManager {
 public:
  void begin();
  void setCredentials(const String &ssid, const String &pass);
  bool ensureWiFi(StatusCallback statusCb);
  bool requestQuestion(const String &topic, QuizQuestion &outQuestion, String &error);
  String currentSSID() const { return ssid; }
  bool isConnected() const;
  String redactedKey() const {
    if (strlen(OPENAI_API_KEY) < 8) return "sk-***";
    String key = OPENAI_API_KEY;
    return key.substring(0, 5) + "***";
  }

 private:
  String ssid;
  String password;
  uint8_t retryCount = 0;
  uint32_t nextAllowedAttempt = 0;

  bool connectWiFi(StatusCallback statusCb);
  bool performRequest(const String &payload, String &response, String &error);
  String buildPrompt(const String &topic) const;
};

