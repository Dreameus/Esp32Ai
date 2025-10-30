#pragma once

#include <Arduino.h>
#include <LittleFS.h>
#include <map>

class StorageManager {
 public:
  bool begin();
  uint16_t loadBestScore(const String &topic);
  void saveBestScore(const String &topic, uint16_t score);
  bool loadWiFiCredentials(String &ssid, String &pass);
  void saveWiFiCredentials(const String &ssid, const String &pass);

 private:
  std::map<String, uint16_t> cache;
  bool loadedScores = false;
  void loadScores();
  void persistScores();
};

