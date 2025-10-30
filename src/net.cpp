#include "net.h"
#include "secrets.h"
#include <ArduinoJson.h>
#include <algorithm>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

void NetworkManager::begin() {
  ssid = WIFI_SSID;
  password = WIFI_PASS;
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
}

void NetworkManager::setCredentials(const String &s, const String &pass) {
  ssid = s;
  password = pass;
  WiFi.disconnect(true);
  retryCount = 0;
  nextAllowedAttempt = 0;
}

bool NetworkManager::ensureWiFi(StatusCallback statusCb) {
  if (isConnected()) return true;
  uint32_t now = millis();
  if (now < nextAllowedAttempt) {
    return false;
  }
  if (connectWiFi(statusCb)) {
    retryCount = 0;
    nextAllowedAttempt = now + WIFI_RETRY_DELAY_MS;
    return true;
  }
  retryCount = std::min<uint8_t>(retryCount + 1, 5);
  uint32_t backoff = WIFI_RETRY_DELAY_MS << retryCount;
  nextAllowedAttempt = now + backoff;
  return false;
}

bool NetworkManager::connectWiFi(StatusCallback statusCb) {
  if (ssid.isEmpty()) {
    if (statusCb) statusCb("No SSID configured", false);
    return false;
  }
  if (statusCb) statusCb("Connecting to " + ssid + "...", true);
  WiFi.begin(ssid.c_str(), password.c_str());
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < WIFI_CONNECT_TIMEOUT_MS) {
    if (statusCb) {
      statusCb("Connecting to " + ssid + "...", true);
    }
    vTaskDelay(pdMS_TO_TICKS(150));
  }
  if (WiFi.status() == WL_CONNECTED) {
    if (statusCb) statusCb("Wi-Fi connected", false);
    return true;
  }
  WiFi.disconnect(true);
  if (statusCb) statusCb("Wi-Fi failed", false);
  return false;
}

bool NetworkManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool NetworkManager::requestQuestion(const String &topic, QuizQuestion &outQuestion, String &error) {
  StaticJsonDocument<1024> doc;
  doc["model"] = "gpt-4o-mini";
  JsonArray messages = doc.createNestedArray("messages");
  JsonObject system = messages.createNestedObject();
  system["role"] = "system";
  system["content"] = "You are a helpful tutor. Reply using compact JSON only, matching the provided schema exactly.";
  JsonObject user = messages.createNestedObject();
  user["role"] = "user";
  user["content"] = buildPrompt(topic);
  doc["temperature"] = 0.6;
  doc["max_tokens"] = 450;

  String payload;
  serializeJson(doc, payload);

  String response;
  if (!performRequest(payload, response, error)) {
    return false;
  }

  StaticJsonDocument<2048> resp;
  DeserializationError err = deserializeJson(resp, response);
  if (err) {
    error = "API JSON parse error";
    return false;
  }
  JsonVariant content = resp["choices"][0]["message"]["content"];
  String payload;
  if (content.is<const char*>()) {
    payload = content.as<const char*>();
  } else if (content.is<JsonArray>()) {
    for (JsonObject item : content.as<JsonArray>()) {
      if (String(item["type"].as<const char*>()) == "text") {
        payload += item["text"].as<const char*>();
      }
    }
  }
  if (payload.length() == 0) {
    error = "No content";
    return false;
  }
  StaticJsonDocument<768> questionDoc;
  DeserializationError parseErr = deserializeJson(questionDoc, payload);
  if (parseErr) {
    error = "Invalid payload";
    return false;
  }
  const char *answer = questionDoc["answer"] | "";
  if (strlen(answer) != 1) {
    error = "Answer missing";
    return false;
  }
  outQuestion.topic = questionDoc["topic"].as<String>();
  outQuestion.question = questionDoc["question"].as<String>();
  const char labels[4] = {'A', 'B', 'C', 'D'};
  JsonObject opts = questionDoc["options"].as<JsonObject>();
  for (int i = 0; i < 4; ++i) {
    outQuestion.options[i] = opts[String(labels[i])].as<String>();
  }
  outQuestion.answer = answer[0];
  outQuestion.explanation = questionDoc["explanation"].as<String>();
  if (outQuestion.topic.length() == 0) {
    outQuestion.topic = topic;
  }
  return true;
}

bool NetworkManager::performRequest(const String &payload, String &response, String &error) {
  if (!isConnected()) {
    error = "Wi-Fi disconnected";
    return false;
  }
  WiFiClientSecure client;
  client.setInsecure(); // For production, load the proper root CA instead of disabling validation.
  HTTPClient http;
  http.setTimeout(API_TIMEOUT_MS);
  if (!http.begin(client, "https://api.openai.com/v1/chat/completions")) {
    error = "HTTP init failed";
    return false;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("Authorization", String("Bearer ") + OPENAI_API_KEY);

  int code = http.POST(payload);
  if (code <= 0) {
    error = "HTTP POST error";
    http.end();
    return false;
  }
  if (code != HTTP_CODE_OK) {
    error = "HTTP status " + String(code);
    response = http.getString();
    http.end();
    return false;
  }
  response = http.getString();
  http.end();
  return true;
}

String NetworkManager::buildPrompt(const String &topic) const {
  String prompt = "Generate one multiple-choice question for topic '" + topic + "'. Return strict JSON matching this schema: {\\n";
  prompt += "  \"topic\": string,\\n  \"question\": string (<=180 chars),\\n  \"options\": {\\n    \"A\": string,\\n    \"B\": string,\\n    \"C\": string,\\n    \"D\": string\\n  },\\n  \"answer\": one of [A,B,C,D],\\n  \"explanation\": string (<=160 chars)\\n}.\\n";
  prompt += "Avoid markdown, newlines ok. Correct answer must match options. Ensure strings are concise and plain text.";
  return prompt;
}

