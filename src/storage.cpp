#include "storage.h"
#include "config.h"
#include <ArduinoJson.h>

bool StorageManager::begin() {
  if (!LittleFS.begin(true)) {
    return false;
  }
  loadScores();
  return true;
}

uint16_t StorageManager::loadBestScore(const String &topic) {
  if (!loadedScores) {
    loadScores();
  }
  if (cache.count(topic)) {
    return cache[topic];
  }
  return 0;
}

void StorageManager::saveBestScore(const String &topic, uint16_t score) {
  if (cache.count(topic) == 0 || cache[topic] < score) {
    cache[topic] = score;
    persistScores();
  }
}

bool StorageManager::loadWiFiCredentials(String &ssid, String &pass) {
  if (!LittleFS.exists(WIFI_FILE)) return false;
  File file = LittleFS.open(WIFI_FILE, "r");
  if (!file) return false;
  StaticJsonDocument<256> doc;
  auto err = deserializeJson(doc, file);
  file.close();
  if (err) return false;
  ssid = doc["ssid"].as<String>();
  pass = doc["pass"].as<String>();
  return ssid.length() > 0;
}

void StorageManager::saveWiFiCredentials(const String &ssid, const String &pass) {
  StaticJsonDocument<256> doc;
  doc["ssid"] = ssid;
  doc["pass"] = pass;
  File file = LittleFS.open(WIFI_FILE, "w");
  if (!file) return;
  serializeJson(doc, file);
  file.close();
}

void StorageManager::loadScores() {
  cache.clear();
  loadedScores = true;
  if (!LittleFS.exists(STORAGE_FILE)) return;
  File file = LittleFS.open(STORAGE_FILE, "r");
  if (!file) return;
  StaticJsonDocument<512> doc;
  if (deserializeJson(doc, file) == DeserializationError::Ok) {
    for (JsonPair kv : doc.as<JsonObject>()) {
      cache[String(kv.key().c_str())] = kv.value().as<uint16_t>();
    }
  }
  file.close();
}

void StorageManager::persistScores() {
  StaticJsonDocument<512> doc;
  for (auto &kv : cache) {
    doc[kv.first] = kv.second;
  }
  File file = LittleFS.open(STORAGE_FILE, "w");
  if (!file) return;
  serializeJson(doc, file);
  file.close();
}

