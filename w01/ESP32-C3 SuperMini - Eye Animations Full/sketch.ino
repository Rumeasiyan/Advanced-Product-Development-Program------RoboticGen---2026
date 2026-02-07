#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define I2C_ADDRESS   0x3C

Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// IMPORTANT: You must edit FluxGarage_RoboEyes.h to accept this new display type!
#include "FluxGarage_RoboEyes.h"

#define SDA_PIN     8
#define SCL_PIN     9
#define LED_PIN     10
#define BUZZER_PIN  2

roboEyes roboEyes;

// -------------------- LED PATTERNS --------------------
enum LedMode : uint8_t {
  LED_OFF = 0,
  LED_ON,
  LED_BLINK_SLOW,
  LED_BLINK_FAST,
  LED_HEARTBEAT,
  LED_TRIPLE
};

LedMode ledMode = LED_BLINK_SLOW;

void setLedMode(LedMode mode) { ledMode = mode; }

void updateLed() {
  static uint32_t t0 = 0;
  static uint8_t phase = 0;
  uint32_t now = millis();

  switch (ledMode) {
    case LED_OFF: digitalWrite(LED_PIN, LOW); break;
    case LED_ON:  digitalWrite(LED_PIN, HIGH); break;

    case LED_BLINK_SLOW:
      if (now - t0 >= 600) { t0 = now; digitalWrite(LED_PIN, !digitalRead(LED_PIN)); }
      break;

    case LED_BLINK_FAST:
      if (now - t0 >= 120) { t0 = now; digitalWrite(LED_PIN, !digitalRead(LED_PIN)); }
      break;

    // on 80ms, off 120ms, on 80ms, off 720ms
    case LED_HEARTBEAT: {
      const uint16_t d[] = {80, 120, 80, 720};
      if (now - t0 >= d[phase]) {
        t0 = now;
        phase = (phase + 1) % 4;
        digitalWrite(LED_PIN, (phase == 0 || phase == 2) ? HIGH : LOW);
      }
    } break;

    // on/off quick x3, then pause
    case LED_TRIPLE: {
      const uint16_t d[] = {60, 80, 60, 80, 60, 700};
      if (now - t0 >= d[phase]) {
        t0 = now;
        phase = (phase + 1) % 6;
        digitalWrite(LED_PIN, (phase == 0 || phase == 2 || phase == 4) ? HIGH : LOW);
      }
    } break;
  }
}

// -------------------- BUZZER --------------------
void beep(uint16_t freq, uint16_t durMs) {
  if (freq == 0 || durMs == 0) return;
  tone(BUZZER_PIN, freq, durMs);
}

// -------------------- UNIQUE SEQUENCE --------------------
static const uint8_t SEQ_LEN = 11;
uint8_t stepIdx = 0;
uint32_t stepStart = 0;

uint32_t stepDurationMs(uint8_t s) {
  switch (s) {
    case 0:  return 800;   // WAKE
    case 1:  return 700;   // LOOK W
    case 2:  return 700;   // LOOK E
    case 3:  return 700;   // LOOK NE
    case 4:  return 600;   // BLINK "WINK"
    case 5:  return 2200;  // HAPPY IDLE
    case 6:  return 1200;  // LAUGH
    case 7:  return 1400;  // CONFUSED
    case 8:  return 1600;  // ANGRY
    case 9:  return 1400;  // TIRED CLOSE
    case 10: return 2400;  // SLEEP
    default: return 1000;
  }
}

void enterStep(uint8_t s) {
  // reset “macro” behaviors so each step is clean
  roboEyes.setAutoblinker(false, 2, 0);
  roboEyes.setIdleMode(false, 2, 0);
  roboEyes.setCuriosity(false);
  roboEyes.open();

  switch (s) {
    case 0: // WAKE
      roboEyes.setMood(DEFAULT);
      roboEyes.setPosition(DEFAULT);
      setLedMode(LED_ON);
      beep(880, 80);
      break;

    case 1: // LOOK WEST (curious)
      roboEyes.setMood(DEFAULT);
      roboEyes.setCuriosity(true);
      roboEyes.setPosition(W);
      setLedMode(LED_BLINK_FAST);
      beep(1200, 40);
      break;

    case 2: // LOOK EAST (curious)
      roboEyes.setMood(DEFAULT);
      roboEyes.setCuriosity(true);
      roboEyes.setPosition(E);
      setLedMode(LED_BLINK_FAST);
      beep(1350, 40);
      break;

    case 3: // LOOK NE (scan)
      roboEyes.setMood(DEFAULT);
      roboEyes.setPosition(NE);
      setLedMode(LED_BLINK_FAST);
      beep(1500, 40);
      break;

    case 4: // BLINK (acts like a wink beat)
      roboEyes.setMood(HAPPY);
      roboEyes.setPosition(DEFAULT);
      roboEyes.blink();
      setLedMode(LED_HEARTBEAT);
      beep(1600, 60);
      break;

    case 5: // HAPPY IDLE (auto blink + idle movement)
      roboEyes.setMood(HAPPY);
      roboEyes.setAutoblinker(true, 2, 2);
      roboEyes.setIdleMode(true, 2, 3);
      setLedMode(LED_HEARTBEAT);
      break;

    case 6: // LAUGH (oneshot)
      roboEyes.setMood(HAPPY);
      roboEyes.anim_laugh();
      setLedMode(LED_TRIPLE);
      beep(1000, 120);
      break;

    case 7: // CONFUSED (oneshot)
      roboEyes.setMood(DEFAULT);
      roboEyes.setCuriosity(true);
      roboEyes.anim_confused();
      setLedMode(LED_TRIPLE);
      beep(420, 180);
      break;

    case 8: // ANGRY (rapid blinking vibe)
      roboEyes.setMood(ANGRY);
      roboEyes.setPosition(DEFAULT);
      roboEyes.setAutoblinker(true, 1, 0); // faster blinks
      setLedMode(LED_ON);
      beep(220, 140);
      break;

    case 9: // TIRED (close eyes)
      roboEyes.setMood(TIRED);
      roboEyes.setPosition(DEFAULT);
      roboEyes.close();
      setLedMode(LED_BLINK_SLOW);
      beep(330, 120);
      break;

    case 10: // SLEEP
      roboEyes.setMood(TIRED);
      roboEyes.close();
      setLedMode(LED_OFF);
      break;
  }

  stepStart = millis();
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Wire.setPins(SDA_PIN, SCL_PIN);
  Wire.begin();

  if (!display.begin(I2C_ADDRESS, true)) {
    Serial.println("SH1106 allocation failed");
    for(;;);
  }

  roboEyes.begin(SCREEN_WIDTH, SCREEN_HEIGHT, 100);
  roboEyes.setPosition(DEFAULT);
  roboEyes.open();

  enterStep(0);
}

void loop() {
  roboEyes.update();
  updateLed();

  if (millis() - stepStart >= stepDurationMs(stepIdx)) {
    stepIdx = (stepIdx + 1) % SEQ_LEN;
    enterStep(stepIdx);
  }
}
