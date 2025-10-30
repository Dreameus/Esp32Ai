#include "ui.h"
#include <Free_Fonts.h>
#include <math.h>

UIManager::UIManager() : tft(TFT_eSPI()), topBarSprite(&tft), cardSprite(&tft), bottomBarSprite(&tft), toastSprite(&tft) {}

void UIManager::begin() {
  tft.init();
  tft.setRotation(1);
  tft.setSwapBytes(true);
  tft.fillScreen(COLOR_BG);

  topBarSprite.setColorDepth(16);
  bottomBarSprite.setColorDepth(16);
  cardSprite.setColorDepth(16);
  toastSprite.setColorDepth(16);

  topBarSprite.createSprite(SCREEN_WIDTH, 36);
  bottomBarSprite.createSprite(SCREEN_WIDTH, 40);
  cardSprite.createSprite(SCREEN_WIDTH - 10, SCREEN_HEIGHT - 36 - 40 - 10);
  toastSprite.createSprite(SCREEN_WIDTH - 40, 36);

  tft.setTextColor(COLOR_TEXT, COLOR_BG);
  drawSplash();
}

void UIManager::drawSplash() {
  tft.fillScreen(COLOR_BG);
  tft.setTextDatum(MC_DATUM);
  tft.setTextFont(4);
  tft.setTextColor(COLOR_ACCENT);
  tft.drawString("ESP32 Quiz Tutor", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - 20);
  tft.setTextFont(2);
  tft.setTextColor(COLOR_TEXT);
  tft.drawString("Loading...", SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + 10);
}

void UIManager::drawWiFiStatus(const String &status, bool showSpinner) {
  tft.fillScreen(COLOR_BG);
  drawCardText("Wi-Fi", status, COLOR_ACCENT);
  if (showSpinner) {
    static uint8_t angle = 0;
    angle = (angle + 30) % 360;
    int cx = SCREEN_WIDTH / 2;
    int cy = SCREEN_HEIGHT - 60;
    tft.drawCircle(cx, cy, 18, COLOR_ACCENT);
    int x = cx + 16 * cos(radians(angle));
    int y = cy + 16 * sin(radians(angle));
    tft.drawLine(cx, cy, x, y, COLOR_ACCENT);
  }
  drawBottomBar("Serial: change creds | BTN_C: retry");
}

void UIManager::drawTopicSelect(const std::vector<String> &topics, size_t current, uint16_t bestScore) {
  tft.fillScreen(COLOR_BG);
  drawTopBar("Topics", 0, 0, 0, 0);
  cardSprite.fillSprite(COLOR_PANEL);
  cardSprite.setTextColor(COLOR_TEXT, COLOR_PANEL);
  cardSprite.setFreeFont(&FreeSans12pt7b);
  cardSprite.setTextDatum(TL_DATUM);

  int y = 16;
  for (size_t i = 0; i < topics.size(); ++i) {
    uint16_t color = (i == current) ? COLOR_ACCENT : COLOR_MUTED;
    cardSprite.setTextColor(color, COLOR_PANEL);
    cardSprite.drawString(topics[i], 12, y);
    y += 26;
  }
  cardSprite.setFreeFont(&FreeSans9pt7b);
  cardSprite.setTextColor(COLOR_TEXT, COLOR_PANEL);
  cardSprite.drawString("Best: " + String(bestScore) + "%", 12, cardSprite.height() - 28);
  cardSprite.pushSprite(5, 40);
  drawBottomBar("UP/DOWN select  A confirm  C serial topic");
}

void UIManager::drawQuizQuestion(const QuizQuestion &question, size_t questionIndex, size_t total, size_t score, bool answered, int selectedIndex, bool showExplanation, const String &explanation, size_t streak) {
  drawTopBar(question.topic, questionIndex + 1, total, score, streak);
  cardSprite.fillSprite(COLOR_PANEL);
  cardSprite.setTextColor(COLOR_TEXT, COLOR_PANEL);
  cardSprite.setFreeFont(&FreeSans12pt7b);

  auto lines = wrapText(question.question, CONTENT_WIDTH, &FreeSans12pt7b);
  int y = 10;
  for (auto &line : lines) {
    cardSprite.drawString(line, 10, y);
    y += 22;
  }
  y += 6;
  const char labels[4] = {'A', 'B', 'C', 'D'};
  for (int i = 0; i < 4; ++i) {
    uint16_t color = COLOR_MUTED;
    if (answered) {
      if (labels[i] == question.answer) {
        color = COLOR_SUCCESS;
      } else if (i == selectedIndex) {
        color = COLOR_ERROR;
      }
    } else if (i == selectedIndex) {
      color = COLOR_ACCENT;
    }
    cardSprite.setTextColor(color, COLOR_PANEL);
    cardSprite.drawString(String(labels[i]) + ": " + question.options[i], 10, y);
    y += 20;
  }

  if (showExplanation) {
    cardSprite.fillRoundRect(8, cardSprite.height() - 80, cardSprite.width() - 16, 70, 6, COLOR_BG);
    cardSprite.drawRoundRect(8, cardSprite.height() - 80, cardSprite.width() - 16, 70, 6, COLOR_ACCENT);
    cardSprite.setTextColor(COLOR_TEXT, COLOR_BG);
    auto expl = wrapText(explanation, cardSprite.width() - 24, &FreeSans9pt7b);
    int ey = cardSprite.height() - 72;
    cardSprite.setFreeFont(&FreeSans9pt7b);
    for (auto &line : expl) {
      cardSprite.drawString(line, 14, ey);
      ey += 18;
    }
  }

  cardSprite.pushSprite(5, 40);
  drawBottomBar("A/B/C buttons answer  UP prev  DOWN next  C hold explain");
}

void UIManager::drawResults(const QuizResult &result, const String &topic, uint16_t bestScore) {
  drawTopBar(topic + " results", result.total, result.total, result.correct, result.streak);
  cardSprite.fillSprite(COLOR_PANEL);
  cardSprite.setTextColor(COLOR_TEXT, COLOR_PANEL);
  cardSprite.setFreeFont(&FreeSans12pt7b);

  String summary = "Score: " + String(result.correct) + "/" + String(result.total) + " (" + String((result.correct * 100) / result.total) + "%)";
  auto lines = wrapText(summary, CONTENT_WIDTH, &FreeSans12pt7b);
  int y = 20;
  for (auto &line : lines) {
    cardSprite.drawString(line, 10, y);
    y += 24;
  }
  String streakText = "Streak: " + String(result.streak);
  cardSprite.drawString(streakText, 10, y + 6);
  y += 36;
  String best = "Best: " + String(bestScore) + "%";
  cardSprite.drawString(best, 10, y);
  y += 30;
  cardSprite.drawString("Time: " + String(result.elapsedMs / 1000.0f, 2) + "s", 10, y);

  cardSprite.pushSprite(5, 40);
  drawBottomBar("A retry  B topics  C new topic serial");
}

void UIManager::showToast(const String &message, uint16_t bgColor) {
  toastMessage = message;
  toastColor = bgColor;
  toastStart = millis();
  toastVisible = true;
}

void UIManager::update() {
  if (!toastVisible) return;
  if (millis() - toastStart > TOAST_DURATION_MS) {
    toastVisible = false;
    return;
  }
  toastSprite.fillSprite(toastColor);
  toastSprite.setTextColor(COLOR_TEXT, toastColor);
  toastSprite.setTextDatum(MC_DATUM);
  toastSprite.setFreeFont(&FreeSans9pt7b);
  toastSprite.drawString(toastMessage, toastSprite.width() / 2, toastSprite.height() / 2);
  toastSprite.pushSprite(20, 8);
}

void UIManager::drawTopBar(const String &topic, size_t questionIndex, size_t total, size_t score, size_t streak) {
  topBarSprite.fillSprite(COLOR_BG);
  topBarSprite.setTextColor(COLOR_TEXT, COLOR_BG);
  topBarSprite.setFreeFont(&FreeSans9pt7b);
  topBarSprite.setTextDatum(TL_DATUM);
  topBarSprite.drawString(topic, 6, 6);
  if (total > 0) {
    String status = String(score) + "/" + String(total) + "  Q" + String(questionIndex) + "/" + String(total);
    topBarSprite.drawString(status, SCREEN_WIDTH - 110, 6);
  }
  if (streak > 1) {
    topBarSprite.setTextColor(COLOR_ACCENT, COLOR_BG);
    topBarSprite.drawString("Streak " + String(streak), SCREEN_WIDTH / 2 - 30, 6);
  }
  topBarSprite.pushSprite(0, 0);
}

void UIManager::drawBottomBar(const String &legend) {
  bottomBarSprite.fillSprite(COLOR_BG);
  bottomBarSprite.setTextDatum(MC_DATUM);
  bottomBarSprite.setFreeFont(&FreeSans9pt7b);
  bottomBarSprite.setTextColor(COLOR_TEXT, COLOR_BG);
  bottomBarSprite.drawString(legend, bottomBarSprite.width() / 2, bottomBarSprite.height() / 2);
  bottomBarSprite.pushSprite(0, SCREEN_HEIGHT - bottomBarSprite.height());
}

void UIManager::drawCardText(const String &title, const String &body, uint16_t accentColor, int yOffset) {
  cardSprite.fillSprite(COLOR_PANEL);
  cardSprite.setTextColor(accentColor, COLOR_PANEL);
  cardSprite.setFreeFont(&FreeSansBold12pt7b);
  cardSprite.drawString(title, 12, 16 + yOffset);
  cardSprite.setTextColor(COLOR_TEXT, COLOR_PANEL);
  cardSprite.setFreeFont(&FreeSans12pt7b);
  auto lines = wrapText(body, cardSprite.width() - 20, &FreeSans12pt7b);
  int y = 46 + yOffset;
  for (auto &line : lines) {
    cardSprite.drawString(line, 12, y);
    y += 22;
  }
  cardSprite.pushSprite(5, 40);
}

std::vector<String> UIManager::wrapText(const String &text, int16_t maxWidth, const GFXfont *font) {
  std::vector<String> lines;
  if (!font) {
    lines.push_back(text);
    return lines;
  }
  cardSprite.setFreeFont(font);
  int32_t start = 0;
  while (start < text.length()) {
    int32_t end = start;
    int32_t lastSpace = -1;
    while (end < text.length()) {
      char c = text.charAt(end);
      if (c == ' ' || c == '\n') lastSpace = end;
      String candidate = text.substring(start, end + 1);
      int16_t width = cardSprite.textWidth(candidate);
      if (c == '\n') {
        lines.push_back(text.substring(start, end));
        start = end + 1;
        break;
      }
      if (width > maxWidth) {
        if (lastSpace >= start) {
          lines.push_back(text.substring(start, lastSpace));
          start = lastSpace + 1;
        } else {
          lines.push_back(text.substring(start, end));
          start = end;
        }
        break;
      }
      end++;
      if (end == text.length()) {
        lines.push_back(text.substring(start, end));
        start = end;
        break;
      }
    }
  }
  if (lines.empty()) {
    lines.push_back(text);
  }
  return lines;
}

