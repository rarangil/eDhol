#include <Arduino.h>

#if !defined(ARDUINO_TEENSY41) || !defined(USB_MIDI_SERIAL)
#error "Select Teensy 4.1 with USB Type: Serial + MIDI."
#endif

namespace {
constexpr uint8_t kMidiChannel = 1;
constexpr uint8_t kSampleIntervalMs = 10;
constexpr uint8_t kDriverA = 28;
constexpr uint8_t kDriverB = 29;
// Enable only for the alternating-output bench test on a wired Seraph.
constexpr bool kAlternateDriverOutputs = false;

struct AnalogInput {
  uint8_t pin;
  uint8_t cc;
  bool inverted;
  bool streamAboveThreshold;
  int previous;
  int value;
};

AnalogInput analogInputs[] = {
    {A15, 16, true, true, 0, 0},  // Accelerometer X
    {A16, 17, true, true, 0, 0},  // Accelerometer Y
    {A17, 18, true, true, 0, 0},  // Accelerometer Z
    {A0, 19, true, false, 0, 0},  // Pot 0
    {A1, 19, true, false, 0, 0},  // Pot 1
    {A2, 19, true, false, 0, 0},  // Pot 2
    {A3, 19, true, false, 0, 0},  // Pot 3
    {A4, 19, false, true, 0, 0},  // IR 0
    {A5, 19, false, true, 0, 0},  // IR 1
};

struct Button {
  uint8_t pin;
  uint8_t previous;
};

Button buttons[] = {{0, LOW}, {1, LOW}, {2, LOW}, {3, LOW}};
bool driveA = true;
}  // namespace

void setup() {
  analogReadResolution(10);
  for (const auto &input : analogInputs) {
    pinMode(input.pin, INPUT_DISABLE);
  }
  for (const auto &button : buttons) {
    pinMode(button.pin, INPUT);
  }
  if (kAlternateDriverOutputs) {
    pinMode(kDriverA, OUTPUT);
    pinMode(kDriverB, OUTPUT);
    digitalWrite(kDriverA, LOW);
    digitalWrite(kDriverB, LOW);
  }
  Serial.begin(9600);
}

void loop() {
  if (kAlternateDriverOutputs) {
    digitalWrite(driveA ? kDriverB : kDriverA, LOW);
    digitalWrite(driveA ? kDriverA : kDriverB, HIGH);
    driveA = !driveA;
  }

  for (auto &input : analogInputs) {
    const int raw = analogRead(input.pin);
    const int scaled = input.inverted ? 1023 - raw : raw;
    input.value = scaled * 127 / 1023;
    const int average = (input.previous + input.value) / 2;
    if (abs(input.value - input.previous) > 1 ||
        (input.streamAboveThreshold && average > 10)) {
      usbMIDI.sendControlChange(input.cc, input.value, kMidiChannel);
    }
    input.previous = input.value;
  }

  for (auto &button : buttons) {
    const uint8_t value = digitalRead(button.pin);
    if (value != button.previous) {
      usbMIDI.sendControlChange(20, value, kMidiChannel);
      button.previous = value;
    }
  }

  // Limit diagnostic traffic and keep MIDI running without a serial monitor.
  static elapsedMillis sinceReport;
  if (Serial && sinceReport >= 100) {
    sinceReport = 0;
    Serial.printf("Accel: %d %d %d | Pots: %d %d %d %d | IR: %d %d | Buttons: %u %u %u %u\n",
                  analogInputs[0].value, analogInputs[1].value, analogInputs[2].value,
                  analogInputs[3].value, analogInputs[4].value, analogInputs[5].value,
                  analogInputs[6].value, analogInputs[7].value, analogInputs[8].value,
                  buttons[0].previous, buttons[1].previous, buttons[2].previous,
                  buttons[3].previous);
  }

  while (usbMIDI.read()) {
  }
  delay(kSampleIntervalMs);
}
