#pragma once

#include <Arduino.h>
#include <vector>
#include <map>
#include "config.h"
#include "net.h"
#include "storage.h"

struct SessionQuestion {
  QuizQuestion data;
  bool loaded = false;
  bool answered = false;
  char selected = 0;
  bool correct = false;
};

class QuizEngine {
 public:
  void begin();
  const std::vector<String> &getTopics() const { return topics; }
  void addTopic(const String &topic);
  void setTopic(const String &topic);
  const String &currentTopic() const { return activeTopic; }
  SessionQuestion &current();
  size_t currentIndex() const { return index; }
  bool canPrevious() const { return index > 0; }
  bool canNext() const { return index + 1 < QUESTIONS_PER_SESSION; }
  void next();
  void previous();
  bool ensureQuestion(NetworkManager &net, String &error);
  bool answer(char choice, size_t &score, size_t &streak, String &feedback);
  QuizResult finalize() const;
  size_t score() const { return correctCount; }
  size_t streak() const { return currentStreak; }
  size_t bestStreakValue() const { return bestStreak; }
  uint32_t elapsedMs() const { return millis() - sessionStart; }

 private:
  std::vector<String> topics;
  std::map<String, std::vector<QuizQuestion>> fallback;
  std::vector<SessionQuestion> session;
  String activeTopic;
  size_t index = 0;
  size_t correctCount = 0;
  size_t currentStreak = 0;
  size_t bestStreak = 0;
  uint32_t sessionStart = 0;
  std::map<String, size_t> fallbackCursor;

  QuizQuestion nextFallback();
};

