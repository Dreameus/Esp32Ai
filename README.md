# ESP32 AI Quiz Tutor

An Arduino project for the ESP32-WROOM-32 that turns an ILI9341-based TFT into an AI-powered quiz and flashcard companion. The UI is rendered with [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) using double-buffered sprites for a smooth 30 FPS feel. Questions are generated live through the OpenAI API with automatic fallbacks to a curated offline bank when network service is unavailable.

## Hardware

| Component | Notes |
| --- | --- |
| ESP32 DevKit (WROOM-32) | Target board |
| 2.8" ILI9341 TFT (240×320) | Driven by TFT_eSPI |
| Five momentary buttons | Connected to ground, using `INPUT_PULLUP` |

### Wiring

| Signal | ESP32 Pin |
| --- | --- |
| TFT SCLK | 18 |
| TFT MOSI | 23 |
| TFT MISO | 19 |
| TFT CS | 5 |
| TFT DC | 2 |
| TFT RST | 4 |
| TFT VCC/LED | 3V3 |

| Button | ESP32 Pin |
| --- | --- |
| UP | 12 |
| DOWN | 13 |
| A | 14 |
| B | 27 |
| C | 26 |

Buttons are active-low and debounced in software. Button **C** also detects a 500 ms long press to reveal explanations.

## Project Layout

```
Esp32Ai/
├── src/
│   ├── main.ino              # App entry point and state machine
│   ├── config.h              # Pins, colors, timings, shared structs
│   ├── input.*               # Button polling, debounce, long-press logic
│   ├── ui.*                  # TFT_eSPI rendering, sprites, toast manager
│   ├── net.*                 # Wi-Fi manager and OpenAI HTTPS client
│   ├── quiz.*                # Quiz flow, scoring, fallback question bank
│   ├── storage.*             # LittleFS helpers for scores & Wi-Fi creds
│   └── secrets_example.h     # Template for credentials (copy to secrets.h)
├── data/                     # Placeholders for optional LittleFS assets
└── README.md
```

Create `src/secrets.h` (gitignored) based on `src/secrets_example.h` to provide:

```cpp
#define WIFI_SSID "your-ssid"
#define WIFI_PASS "your-pass"
#define OPENAI_API_KEY "sk-your-api-key"
```

The key is never printed in full; the app only logs a redacted version when verbose logging is enabled over Serial.

## TFT_eSPI Configuration

Enable a custom user setup for the ILI9341. The easiest approach is to create `TFT_eSPI/User_Setups/SetupESP32_QuizTutor.h` with:

```cpp
#define USER_SETUP_ID 0x0F00

#define ST7789_DRIVER      // or ILI9341_DRIVER depending on panel marking
#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define TFT_MOSI 23
#define TFT_MISO 19
#define TFT_SCLK 18
#define TFT_CS   5
#define TFT_DC   2
#define TFT_RST  4

#define LOAD_GLCD
#define LOAD_GFXFF
#define SMOOTH_FONT
```

Then edit `User_Setup_Select.h` inside TFT_eSPI to `#include <User_Setups/SetupESP32_QuizTutor.h>`. Rebuild the library once the setup is in place.

## Software Features

- **State machine:** Splash → Wi-Fi connect → Topic select → Quiz → Results, with retry paths.
- **OpenAI integration:** HTTPS POST to the Chat Completions endpoint (`gpt-4o-mini`) requesting strict JSON (question, options A–D, correct answer, short explanation).
- **Fallback mode:** If the API fails or Wi-Fi is offline, the engine rotates through a bundled bank of 20+ curated questions across Algorithms, C++ basics, Networks, and Math. Custom topics receive a generic scaffold question for quick editing.
- **Responsive UI:** Dedicated sprites for the top bar, main card, bottom legend, and transient toasts. Only the changed panels are pushed each frame for minimum flicker. Long-press **C** displays the explanation overlay.
- **Input handling:** Non-blocking button polling at ~1 kHz, software debounce, and long-press detection. Buttons map to navigation and answers exactly as documented in the spec.
- **Persistence:** LittleFS stores per-topic best percentages and optional Wi-Fi overrides. Scores update automatically after each quiz.
- **Serial console:** Manage the app without reflashing—`topic:<name>` adds or switches to custom topics, `wifi:<ssid>,<pass>` stores new credentials, and `log:on` toggles verbose tracing.

## Building & Uploading

1. Install the required Arduino libraries: **TFT_eSPI**, **ArduinoJson**, and ensure **LittleFS for ESP32** is available. Wi-Fi and WiFiClientSecure ship with the ESP32 core.
2. Configure TFT_eSPI as described above.
3. Copy `src/secrets_example.h` to `src/secrets.h` and fill in your Wi-Fi and OpenAI API key.
4. Select **ESP32 Dev Module** (or matching board) in the Arduino IDE / PlatformIO.
5. Upload the sketch. LittleFS is auto-formatted on first boot if empty.

## Runtime Flow

1. **Splash:** Displays within ~2 s while subsystems initialize.
2. **Wi-Fi:** Attempts stored credentials first, then falls back to `secrets.h`. Status and retry prompts appear on-screen; Serial also prints instructions. Long-press **C** to force a fresh attempt.
3. **Topic select:** Scroll with **UP/DOWN**, confirm with **A**. Long-press **C** to open the Serial instructions for adding a custom topic.
4. **Quiz:** Top bar shows topic, progress, and score. Answer with **A**, **B**, or **C** (cycles between C/D). Long-press **C** after answering to read the explanation overlay. **UP/DOWN** review previous/next questions (next requires an answer).
5. **Results:** Summary, streak, and elapsed time appear with retry/change-topic shortcuts.

## Networking Notes

- HTTPS uses `WiFiClientSecure` with `setInsecure()` for development convenience. Replace with a pinned root CA for production hardware.
- API timeouts and exponential backoff guard against transient failures.
- Bad or non-JSON responses trigger a toast and fall back to the offline bank without crashing the UI.

## Assets & Visuals

Animated captures of the UI are recommended when running on real hardware. Record a short GIF of the topic selector, quiz answering, and results screen to showcase the interaction.

## License

This repository ships without an explicit license. Add one if you plan to redistribute or commercialize the project.
