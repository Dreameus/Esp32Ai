#include <Arduino.h>
#include "config.h"
#include "input.h"
#include "net.h"
#include "quiz.h"
#include "storage.h"
#include "ui.h"
#include <WiFi.h>

UIManager ui;
InputManager input;
NetworkManager networkManager;
QuizEngine quiz;
StorageManager storage;

AppState state = AppState::Splash;
uint32_t lastFrame = 0;
uint32_t splashStart = 0;

size_t selectedTopic = 0;
uint16_t currentBestScore = 0;
String wifiStatus = "Waiting for Wi-Fi";
bool wifiSpinner = true;
String serialBuffer;
bool verboseLogs = false;
char pendingCD = 'C';
bool explanationVisible = false;
QuizResult lastResult = {};

void handleSerial();
void drawTopicScreen();
void enterQuiz();
void showResults();
void updateWiFi();
void processEvent(const ButtonEvent &event);
void handleAnswer(char option);

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println(F("ESP32 AI Quiz Tutor"));
  Serial.println(F("Commands: topic:<name> | wifi:<ssid>,<pass> | log:on/off"));

  ui.begin();
  input.begin();
  storage.begin();
  quiz.begin();
  networkManager.begin();
  Serial.println(String(F("OpenAI key: ")) + networkManager.redactedKey());

  String savedSsid, savedPass;
  if (storage.loadWiFiCredentials(savedSsid, savedPass)) {
    Serial.println(F("Loaded Wi-Fi credentials from storage."));
    networkManager.setCredentials(savedSsid, savedPass);
  } else {
    Serial.println(F("Using credentials from secrets.h"));
  }

  splashStart = millis();
}

void loop() {
  if (millis() - lastFrame < FRAME_INTERVAL) {
    return;
  }
  lastFrame = millis();

  handleSerial();
  input.update();

  ButtonEvent event;
  while (input.pollEvent(event)) {
    processEvent(event);
  }

  switch (state) {
    case AppState::Splash:
      if (millis() - splashStart > 1500) {
        state = AppState::WiFiConnect;
        ui.showToast("Connecting to Wi-Fi...", COLOR_ACCENT);
      }
      break;

    case AppState::WiFiConnect:
      updateWiFi();
      ui.drawWiFiStatus(wifiStatus, wifiSpinner);
      if (networkManager.isConnected()) {
        ui.showToast("Wi-Fi connected", COLOR_SUCCESS);
        state = AppState::TopicSelect;
        selectedTopic = 0;
        currentBestScore = storage.loadBestScore(quiz.getTopics()[selectedTopic]);
        drawTopicScreen();
      }
      break;

    case AppState::TopicSelect:
      // Idle; drawing handled when selection changes.
      break;

    case AppState::Quiz: {
      String error;
      if (quiz.ensureQuestion(networkManager, error) && error.length()) {
        ui.showToast(error, COLOR_ERROR);
      }
      SessionQuestion &sq = quiz.current();
      int selectedIdx = sq.answered ? (sq.selected ? sq.selected - 'A' : -1) : -1;
      ui.drawQuizQuestion(sq.data, quiz.currentIndex(), QUESTIONS_PER_SESSION, quiz.score(), sq.answered, selectedIdx, explanationVisible && sq.answered, sq.data.explanation, quiz.streak());
      break;
    }

    case AppState::Results:
      ui.drawResults(lastResult, quiz.currentTopic(), currentBestScore);
      break;
  }

  ui.update();
}

void processEvent(const ButtonEvent &event) {
  if (!event.pressed) {
    if (event.pin == PIN_BTN_C) {
      explanationVisible = false;
    }
    return;
  }

  if (verboseLogs) {
    Serial.printf("Event pin %d pressed=%d long=%d\n", event.pin, event.pressed, event.longPress);
  }

  if (state == AppState::WiFiConnect) {
    if (event.pin == PIN_BTN_C && !event.longPress) {
      WiFi.disconnect(true);
      wifiStatus = "Retrying Wi-Fi";
      wifiSpinner = true;
    }
    return;
  }

  if (state == AppState::TopicSelect) {
    if (event.pin == PIN_BTN_UP && !event.longPress) {
      if (selectedTopic > 0) {
        selectedTopic--;
        currentBestScore = storage.loadBestScore(quiz.getTopics()[selectedTopic]);
        drawTopicScreen();
      }
    } else if (event.pin == PIN_BTN_DOWN && !event.longPress) {
      if (selectedTopic + 1 < quiz.getTopics().size()) {
        selectedTopic++;
        currentBestScore = storage.loadBestScore(quiz.getTopics()[selectedTopic]);
        drawTopicScreen();
      }
    } else if (event.pin == PIN_BTN_A && !event.longPress) {
      enterQuiz();
    } else if (event.pin == PIN_BTN_C && event.longPress) {
      Serial.println(F("Enter topic:<name> over serial to add a custom topic."));
      ui.showToast("Serial: topic:<name>", COLOR_ACCENT);
    }
    return;
  }

  if (state == AppState::Quiz) {
    SessionQuestion &sq = quiz.current();
    if (event.pin == PIN_BTN_UP && !event.longPress) {
      if (quiz.canPrevious()) {
        quiz.previous();
        explanationVisible = false;
        pendingCD = 'C';
      }
    } else if (event.pin == PIN_BTN_DOWN && !event.longPress) {
      if (sq.answered) {
        if (quiz.canNext()) {
          quiz.next();
          explanationVisible = false;
          pendingCD = 'C';
        } else {
          showResults();
        }
      } else {
        ui.showToast("Answer first", COLOR_ERROR);
      }
    } else if (!event.longPress && event.pin == PIN_BTN_A) {
      handleAnswer('A');
    } else if (!event.longPress && event.pin == PIN_BTN_B) {
      handleAnswer('B');
    } else if (event.pin == PIN_BTN_C && event.longPress) {
      if (sq.answered) {
        explanationVisible = true;
      } else {
        ui.showToast("Answer to unlock hint", COLOR_ERROR);
      }
    } else if (event.pin == PIN_BTN_C && !event.longPress) {
      handleAnswer(pendingCD);
      pendingCD = (pendingCD == 'C') ? 'D' : 'C';
    }
    return;
  }

  if (state == AppState::Results) {
    if (event.pin == PIN_BTN_A && !event.longPress) {
      enterQuiz();
    } else if (event.pin == PIN_BTN_B && !event.longPress) {
      state = AppState::TopicSelect;
      currentBestScore = storage.loadBestScore(quiz.getTopics()[selectedTopic]);
      drawTopicScreen();
    } else if (event.pin == PIN_BTN_C && event.longPress) {
      ui.showToast("Serial topic:<name>", COLOR_ACCENT);
    }
  }
}

void handleAnswer(char option) {
  size_t score, streak;
  String feedback;
  bool correct = quiz.answer(option, score, streak, feedback);
  uint16_t color = COLOR_ERROR;
  if (feedback == "Already answered") {
    color = COLOR_MUTED;
  } else if (feedback == "Loading") {
    color = COLOR_ACCENT;
  } else if (correct) {
    color = COLOR_SUCCESS;
  }
  String message = (option >= 'A' && option <= 'D') ? String(option) + String(": ") + feedback : feedback;
  ui.showToast(message, color);
  if (verboseLogs) {
    Serial.printf("Answered %c -> %s\n", option, feedback.c_str());
  }
}

void drawTopicScreen() {
  ui.drawTopicSelect(quiz.getTopics(), selectedTopic, currentBestScore);
}

void enterQuiz() {
  explanationVisible = false;
  pendingCD = 'C';
  quiz.setTopic(quiz.getTopics()[selectedTopic]);
  state = AppState::Quiz;
}

void showResults() {
  lastResult = quiz.finalize();
  uint16_t percent = (lastResult.correct * 100) / lastResult.total;
  uint16_t previousBest = storage.loadBestScore(quiz.currentTopic());
  if (percent > previousBest) {
    storage.saveBestScore(quiz.currentTopic(), percent);
    currentBestScore = percent;
    ui.showToast("New high score!", COLOR_SUCCESS);
  } else {
    currentBestScore = previousBest;
  }
  lastResult.elapsedMs = quiz.elapsedMs();
  state = AppState::Results;
}

void updateWiFi() {
  auto cb = [&](const String &status, bool spinner) {
    wifiStatus = status;
    wifiSpinner = spinner;
  };
  networkManager.ensureWiFi(cb);
}

void handleSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r') continue;
    if (c == '\n') {
      if (serialBuffer.length() > 0) {
        String line = serialBuffer;
        serialBuffer = "";
        line.trim();
        if (line.startsWith("wifi:")) {
          int comma = line.indexOf(',');
          if (comma > 5) {
            String ssid = line.substring(5, comma);
            String pass = line.substring(comma + 1);
            ssid.trim();
            pass.trim();
            storage.saveWiFiCredentials(ssid, pass);
            networkManager.setCredentials(ssid, pass);
            wifiStatus = "Saved new Wi-Fi";
            wifiSpinner = true;
            ui.showToast("Wi-Fi saved", COLOR_SUCCESS);
            Serial.println(F("Wi-Fi credentials updated."));
          } else {
            Serial.println(F("Format wifi:<ssid>,<pass>"));
          }
        } else if (line.startsWith("topic:")) {
          String topic = line.substring(6);
          topic.trim();
          if (topic.length()) {
            quiz.addTopic(topic);
            selectedTopic = quiz.getTopics().size() - 1;
            currentBestScore = storage.loadBestScore(quiz.getTopics()[selectedTopic]);
            if (state == AppState::TopicSelect) {
              drawTopicScreen();
            }
            Serial.println(String(F("Added topic: ")) + topic);
            ui.showToast("Topic ready", COLOR_SUCCESS);
          }
        } else if (line.equalsIgnoreCase("log:on")) {
          verboseLogs = true;
          Serial.println(F("Verbose logging enabled."));
        } else if (line.equalsIgnoreCase("log:off")) {
          verboseLogs = false;
          Serial.println(F("Verbose logging disabled."));
        } else {
          Serial.println(F("Unknown command."));
        }
      }
    } else if (serialBuffer.length() < MAX_SERIAL_INPUT) {
      serialBuffer += c;
    }
  }
}
*** End of File
