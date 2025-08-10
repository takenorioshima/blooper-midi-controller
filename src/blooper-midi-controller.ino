#include <SoftwareSerial.h>
#include <MIDI.h>
#include <JC_Button.h>
#include <RotaryEncoder.h>

const int PIN_LED = 13;
const int PIN_BUTTON = 4;
const int PIN_RX = 8;
const int PIN_TX = 9;
const int PIN_ENCODER_S1 = 2;
const int PIN_ENCODER_S2 = 3;

const uint8_t MIDI_CH = 2;

// Button and encoder setup
Button button(PIN_BUTTON);
RotaryEncoder encoder(PIN_ENCODER_S1, PIN_ENCODER_S2, RotaryEncoder::LatchMode::TWO03);
int encoderLastPos = 0;

// Clock settings
volatile int bpm = 120;
unsigned long lastClockTime = 0;
int pulseCount = 0;
bool isPlaying = false;

unsigned long ledOnTime = 0;
bool ledState = false;

// MIDI setup
SoftwareSerial softSerial(PIN_RX, PIN_TX);
MIDI_CREATE_INSTANCE(SoftwareSerial, softSerial, midiA);

void setup()
{
  Serial.begin(115200);
  midiA.begin(MIDI_CH);
  button.begin();
  encoder.setPosition(0);
  encoderLastPos = encoder.getPosition();
  Serial.println(bpm);
  pinMode(PIN_LED, OUTPUT);
}

void loop()
{
  // Start / Stop button handling
  button.read();
  if (button.wasReleased())
  {
    isPlaying = !isPlaying;
    if (isPlaying)
    {
      midiA.sendRealTime(midi::Start);
      pulseCount = 0;
      lastClockTime = millis();
      Serial.println("MIDI Start");
    }
    else
    {
      midiA.sendRealTime(midi::Stop);
      pulseCount = 0;
      lastClockTime = millis();
      Serial.println("MIDI Stop");
    }
  }

  // Rotary encoder handling
  encoder.tick();
  int encoderNewPos = encoder.getPosition() * 0.5;
  if (encoderNewPos != encoderLastPos)
  {
    int delta = encoderNewPos - encoderLastPos;
    bpm -= delta;
    bpm = constrain(bpm, 40, 240);
    encoderLastPos = encoderNewPos;

    Serial.print("BPM: ");
    Serial.println(bpm);
  }

  // Send MIDI clock
  if (isPlaying)
  {
    unsigned long interval = 60000UL / (bpm * 24);
    if (millis() - lastClockTime >= interval)
    {
      lastClockTime += interval;
      midiA.sendRealTime(midi::Clock);

      // Count pulse
      pulseCount++;
      if (pulseCount >= 24)
      {
        pulseCount = 0;
        digitalWrite(PIN_LED, HIGH);
        ledState = true;
        ledOnTime = millis();
      }
      Serial.println(pulseCount);
    }
  }

  // Turn off LED
  if (ledState && millis() - ledOnTime >= 50)
  {
    digitalWrite(PIN_LED, LOW);
    ledState = false;
  }
}