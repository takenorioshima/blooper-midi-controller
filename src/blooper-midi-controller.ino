#include <SoftwareSerial.h>
#include <MIDI.h>
#include <JC_Button.h>

const int LED_PIN = 13;
const uint8_t MIDI_CH = 2;

Button button(4);

volatile int bpm = 120;
unsigned long lastClockTime = 0;
int pulseCount = 0;

bool isPlaying = false;

unsigned long ledOnTime = 0;
bool ledState = false;

SoftwareSerial softSerial(2, 3); // RX, TX
MIDI_CREATE_INSTANCE(SoftwareSerial, softSerial, midiA);

void setup() {
  midiA.begin(MIDI_CHANNEL_OMNI);
  button.begin();
  Serial.begin(115200);
  Serial.println("Start");
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  button.read();
  if (button.wasReleased()) {
    isPlaying = !isPlaying;
    if (isPlaying) {
      midiA.sendRealTime(midi::Start);
      pulseCount = 0;
      lastClockTime = millis();
      Serial.println("MIDI Start");
    } else {
      midiA.sendRealTime(midi::Stop);
      pulseCount = 0;
      lastClockTime = millis();
      Serial.println("MIDI Stop");
    }
  }

  // Send MIDI clock
  if (isPlaying) {
    unsigned long interval = 60000UL / (bpm * 24);
    if (millis() - lastClockTime >= interval) {
      lastClockTime += interval;
      midiA.sendRealTime(midi::Clock);

      // Count pulse
      pulseCount++;
      if (pulseCount >= 24) {
        pulseCount = 0;
        digitalWrite(LED_PIN, HIGH);
        ledState = true;
        ledOnTime = millis();
      }
      Serial.println(pulseCount);
    }
  }

  // Turn off LED
  if (ledState && millis() - ledOnTime >= 50) {
    digitalWrite(LED_PIN, LOW);
    ledState = false;
  }
}