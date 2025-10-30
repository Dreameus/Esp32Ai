#pragma once

#include <TFT_eSPI.h>
#include <vector>
#include "config.h"

class UIManager {
  public:
    UIManager();
    void begin();

    void drawSplash();
    void drawWiFiStatus(const String &status, bool showSpinner);
    void drawTopicSelect(const std::vector<String> &topics, size_t current, uint16_t bestScore);
    void drawQuizQuestion(const QuizQuestion &question, size_t questionIndex, size_t total, size_t score, bool answered, int selectedIndex, bool showExplanation, const String &explanation, size_t streak);
    void drawResults(const QuizResult &result, const String &topic, uint16_t bestScore);
    void showToast(const String &message, uint16_t bgColor = COLOR_ACCENT);
    void update();

  private:
    TFT_eSPI tft;
    TFT_eSprite topBarSprite;
    TFT_eSprite cardSprite;
    TFT_eSprite bottomBarSprite;
    TFT_eSprite toastSprite;
    bool toastVisible = false;
    uint32_t toastStart = 0;
    String toastMessage;
    uint16_t toastColor = COLOR_ACCENT;

    void drawTopBar(const String &topic, size_t questionIndex, size_t total, size_t score, size_t streak);
    void drawBottomBar(const String &legend);
    void drawCardText(const String &title, const String &body, uint16_t accentColor, int yOffset = 0);
    std::vector<String> wrapText(const String &text, int16_t maxWidth, const GFXfont *font);
};

