/*
  Plant Dancer Illusion
  ----------------------
  Hardware:
    - Arduino Uno
    - KY-040 rotary encoder (strobe Hz AND motor strength — no pot needed)
    - WS2812 / NeoPixel RGB LED ring (strobe)
    - DLX-FZ-725MM hollow cup motor (1-6V, 8000-20000 RPM)
      or pancake/coin motor (same drive circuit)
    - REQUIRED motor driver parts:
        1x NPN transistor  2N2222 / PN2222A / 2N3904
        1x 1k ohm resistor (transistor base)
        1x diode            1N4148 or 1N4001 (across motor)
    - WS2812 support parts:
        1x 330–470 ohm resistor (data line)
        1x 100–1000 µF electrolytic capacitor across ring 5V/GND

  Library (Arduino Library Manager):
    - "Adafruit NeoPixel" by Adafruit

  Controls (KY-040):
    - Turn dial  = adjust the active setting
    - Click once = switch between STROBE Hz and MOTOR strength
    Defaults to STROBE mode on boot.

  How the illusion works:
  - The motor shakes the plant.
  - The ring flashes white near that shake rate.
  - Close frequencies = frozen / slow "dancing" plant (visual aliasing).

  IMPORTANT: Do NOT wire the motor to an Arduino pin.
  Power the motor from 5V through a transistor switch (see below).

  Wiring (Arduino Uno):
  ----------------------
  KY-040 encoder:
    CLK -> D2
    DT  -> D3
    SW  -> D4
    +   -> 5V
    GND -> GND

  WS2812 ring (your 3 pins: DI, SW, GND):
    DI  -> 330–470 ohm -> D8   (data in)
    SW  -> Arduino 5V          (power / supply — same as VCC/5V)
    GND -> Arduino GND
    Cap across SW and GND (near the ring), + to SW
    External 5V OK for larger rings; still share GND with Uno

  Motor via transistor (required):
    D5 (PWM) -> 1k ohm -> transistor BASE
    Motor +  -> Arduino 5V
    Motor -  -> transistor COLLECTOR
    transistor EMITTER -> GND
    Diode across motor: STRIPE/cathode on Motor +
*/

#include <Adafruit_NeoPixel.h>

enum ControlMode : uint8_t {
  MODE_STROBE = 0,
  MODE_MOTOR = 1
};

// ---------- Pins ----------
const int ENCODER_CLK_PIN = 2;
const int ENCODER_DT_PIN = 3;
const int ENCODER_SW_PIN = 4;
const int NEOPIXEL_PIN = 8;
const int MOTOR_PWM_PIN = 5;

// ---------- WS2812 ring ----------
// Change LED_COUNT to match your ring (common: 8, 12, 16, 24)
const int LED_COUNT = 16;
const uint8_t STROBE_BRIGHTNESS = 180;  // 0–255; lower if USB browns out

Adafruit_NeoPixel ring(LED_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

// ---------- Strobe range (Hz) ----------
const float STROBE_HZ_MIN = 5.0f;
const float STROBE_HZ_MAX = 40.0f;
const float STROBE_HZ_DEFAULT = 18.0f;
const float STROBE_HZ_STEP = 0.25f;

// ---------- Motor PWM (0 = off, 255 = full) ----------
const int MOTOR_PWM_MIN = 0;
const int MOTOR_PWM_MAX = 255;
const int MOTOR_PWM_DEFAULT = 160;
const int MOTOR_PWM_STEP = 8;

// ---------- State ----------
volatile int encoderDelta = 0;
int lastClkState = HIGH;
int lastSwitchState = HIGH;
unsigned long lastSwitchMs = 0;
const unsigned long SWITCH_DEBOUNCE_MS = 40;
ControlMode controlMode = MODE_STROBE;
float strobeHz = STROBE_HZ_DEFAULT;
int motorPwm = MOTOR_PWM_DEFAULT;
unsigned long lastStrobeToggleMs = 0;
bool ringIsOn = false;

void setup() {
  pinMode(ENCODER_CLK_PIN, INPUT_PULLUP);
  pinMode(ENCODER_DT_PIN, INPUT_PULLUP);
  pinMode(ENCODER_SW_PIN, INPUT_PULLUP);
  pinMode(MOTOR_PWM_PIN, OUTPUT);
  lastClkState = digitalRead(ENCODER_CLK_PIN);
  lastSwitchState = digitalRead(ENCODER_SW_PIN);
  analogWrite(MOTOR_PWM_PIN, motorPwm);
  ring.begin();
  ring.setBrightness(STROBE_BRIGHTNESS);
  setRingOff();
  Serial.begin(9600);
  Serial.println(F("Plant Dancer ready (WS2812 ring)"));
  Serial.println(F("Click encoder: toggle STROBE / MOTOR mode"));
  Serial.println(F("Turn dial: adjust active mode"));
  printStatus();
}

void loop() {
  readEncoder();
  handleEncoderButton();
  applyEncoderDelta();
  updateVibrationMotor();
  updateStrobeRing();
}

void readEncoder() {
  const int clkState = digitalRead(ENCODER_CLK_PIN);
  if (clkState != lastClkState && clkState == LOW) {
    if (digitalRead(ENCODER_DT_PIN) != clkState) {
      encoderDelta++;
    } else {
      encoderDelta--;
    }
  }
  lastClkState = clkState;
}

void handleEncoderButton() {
  const int switchState = digitalRead(ENCODER_SW_PIN);
  const unsigned long nowMs = millis();
  if (lastSwitchState == HIGH && switchState == LOW &&
      (nowMs - lastSwitchMs) > SWITCH_DEBOUNCE_MS) {
    lastSwitchMs = nowMs;
    if (controlMode == MODE_STROBE) {
      controlMode = MODE_MOTOR;
    } else {
      controlMode = MODE_STROBE;
    }
    printStatus();
  }
  lastSwitchState = switchState;
}

void applyEncoderDelta() {
  if (encoderDelta == 0) {
    return;
  }
  noInterrupts();
  const int steps = encoderDelta;
  encoderDelta = 0;
  interrupts();
  if (controlMode == MODE_STROBE) {
    strobeHz += steps * STROBE_HZ_STEP;
    if (strobeHz < STROBE_HZ_MIN) {
      strobeHz = STROBE_HZ_MIN;
    }
    if (strobeHz > STROBE_HZ_MAX) {
      strobeHz = STROBE_HZ_MAX;
    }
  } else {
    motorPwm += steps * MOTOR_PWM_STEP;
    if (motorPwm < MOTOR_PWM_MIN) {
      motorPwm = MOTOR_PWM_MIN;
    }
    if (motorPwm > MOTOR_PWM_MAX) {
      motorPwm = MOTOR_PWM_MAX;
    }
  }
  printStatus();
}

void updateVibrationMotor() {
  analogWrite(MOTOR_PWM_PIN, motorPwm);
}

void updateStrobeRing() {
  const unsigned long halfPeriodMs = (unsigned long)(500.0f / strobeHz);
  const unsigned long nowMs = millis();
  if (nowMs - lastStrobeToggleMs < halfPeriodMs) {
    return;
  }
  lastStrobeToggleMs = nowMs;
  ringIsOn = !ringIsOn;
  if (ringIsOn) {
    setRingWhite();
  } else {
    setRingOff();
  }
}

void setRingWhite() {
  for (int i = 0; i < LED_COUNT; i++) {
    ring.setPixelColor(i, ring.Color(255, 255, 255));
  }
  ring.show();
}

void setRingOff() {
  ring.clear();
  ring.show();
}

void printStatus() {
  if (controlMode == MODE_STROBE) {
    Serial.print(F("[STROBE] Hz: "));
    Serial.print(strobeHz, 2);
    Serial.print(F("  | motor PWM: "));
    Serial.println(motorPwm);
  } else {
    Serial.print(F("[MOTOR]  PWM: "));
    Serial.print(motorPwm);
    Serial.print(F("  | strobe Hz: "));
    Serial.println(strobeHz, 2);
  }
}
