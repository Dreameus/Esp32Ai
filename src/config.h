#pragma once

#include <Arduino.h>

// Pin definitions
static constexpr int PIN_TFT_CS = 5;
static constexpr int PIN_TFT_DC = 2;
static constexpr int PIN_TFT_RST = 4;
static constexpr int PIN_TFT_MOSI = 23;
static constexpr int PIN_TFT_SCLK = 18;
static constexpr int PIN_TFT_MISO = 19;

static constexpr int PIN_BTN_UP = 12;
static constexpr int PIN_BTN_DOWN = 13;
static constexpr int PIN_BTN_A = 14;
static constexpr int PIN_BTN_B = 27;
static constexpr int PIN_BTN_C = 26;

// Button timings
static constexpr uint32_t BUTTON_DEBOUNCE_MS = 35;
static constexpr uint32_t BUTTON_LONGPRESS_MS = 500;

// UI constants
static constexpr uint16_t COLOR_BG = 0x1082;      // Dark slate
static constexpr uint16_t COLOR_PANEL = 0x2945;   // Panel grey
static constexpr uint16_t COLOR_ACCENT = 0xFD20;  // Orange
static constexpr uint16_t COLOR_SUCCESS = 0x07E0; // Green
static constexpr uint16_t COLOR_ERROR = 0xF800;   // Red
static constexpr uint16_t COLOR_TEXT = TFT_WHITE;
static constexpr uint16_t COLOR_MUTED = 0x7BEF;

static constexpr int SCREEN_WIDTH = 240;
static constexpr int SCREEN_HEIGHT = 320;
static constexpr int CONTENT_WIDTH = 220;

static constexpr uint8_t FPS_TARGET = 30;
static constexpr uint32_t FRAME_INTERVAL = 1000 / FPS_TARGET;

static constexpr size_t MAX_TOPICS = 6;

// Quiz settings
static constexpr size_t QUESTIONS_PER_SESSION = 5;
static constexpr uint32_t API_TIMEOUT_MS = 12000;
static constexpr uint8_t API_MAX_RETRIES = 3;

// Networking
static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 20000;
static constexpr uint32_t WIFI_RETRY_DELAY_MS = 3000;

// Toast timings
static constexpr uint32_t TOAST_DURATION_MS = 2200;

// Storage
static constexpr char STORAGE_FILE[] = "/scores.json";
static constexpr char WIFI_FILE[] = "/wifi.json";

// Misc
static constexpr size_t MAX_SERIAL_INPUT = 64;

enum class AppState {
    Splash,
    WiFiConnect,
    TopicSelect,
    Quiz,
    Results
};

struct ButtonEvent {
    int pin;
    bool pressed;
    bool longPress;
};

struct QuizQuestion {
    String topic;
    String question;
    String options[4];
    char answer;
    String explanation;
};

struct QuizResult {
    size_t total;
    size_t correct;
    size_t streak;
    uint32_t elapsedMs;
};

struct TopicScore {
    String topic;
    uint16_t bestScore;
};

