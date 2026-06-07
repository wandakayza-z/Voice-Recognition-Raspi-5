#include "pitches.h"

// ── Pin Definitions ──────────────────────────────────────────
const int pirPin1   = 34; 
const int pirPin2   = 35; 
const int buzzerPin = 22;
const int ledRed    = 15;
const int ledGreen  = 4;
const int ledYellow = 2;
const int relay     = 23;

// ── FAIL MELODY: Toccata and Fugue in D Minor (Opening) ────────
int failMelody[] = {
  NOTE_A4, NOTE_G4, NOTE_A4, 0, 
  NOTE_G4, NOTE_F4, NOTE_E4, NOTE_D4, NOTE_CS4, NOTE_D4, 0,
  NOTE_A3, NOTE_G3, NOTE_A3, 0,
  NOTE_E4, NOTE_D4, NOTE_CS4, NOTE_AS3, NOTE_A3, NOTE_G3, NOTE_F3, NOTE_E3, NOTE_D3, NOTE_CS3, NOTE_D3
};

int failDurations[] = {
  16, 16, 2, 4,
  16, 16, 16, 16, 16, 2, 4,
  16, 16, 2, 4,
  16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 1
};

int successMelody[] = {
  REST,

  NOTE_E4, NOTE_DS4, NOTE_B3, NOTE_E4, NOTE_DS4, NOTE_B3,
  NOTE_E4, NOTE_DS4, NOTE_B3, NOTE_E4, NOTE_FS4, NOTE_GS4,
  NOTE_B4, NOTE_CS5, NOTE_E5, NOTE_A5, NOTE_GS5, NOTE_FS5,
  NOTE_D5, NOTE_D5, NOTE_E5, NOTE_FS5, NOTE_E5,
  NOTE_B4, NOTE_GS4, NOTE_A5, NOTE_B4,
  NOTE_DS5, NOTE_E5,
  NOTE_B4, NOTE_CS5, NOTE_E5, NOTE_A5, NOTE_GS5,
  NOTE_DS5,
  NOTE_B5, NOTE_A5, NOTE_GS5,

  NOTE_E5, NOTE_E5, NOTE_E5, NOTE_FS5, NOTE_FS5, NOTE_FS5,
  NOTE_GS5, NOTE_GS5, NOTE_GS5, NOTE_DS5, NOTE_DS5, NOTE_DS5,

  NOTE_CS5, NOTE_E4, NOTE_CS5, NOTE_B4,
  NOTE_CS5, NOTE_B4, NOTE_GS4, NOTE_A4,
  NOTE_B4, NOTE_A4, NOTE_GS4, NOTE_E4,
  NOTE_E4
};

int successDurations[] = {
 4,

  4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4,
  2, 4, 4, 4, 4,
  2, 4, 4, 4,
  2, 2,
  4, 4, 4, 4, 4,
  2,
  4, 4, 4,

  4, 4, 4, 4, 4, 4,
  4, 4, 4, 4, 4, 4,

  2, 4, 2, 4,
  2, 2, 4, 4,
  2, 2, 4, 4,
  1,
};

// ── State Machine ─────────────────────────────────────────────
enum SystemState { STANDBY, WAITING_FOR_PI, SHOW_SUCCESS, SHOW_FAIL };
SystemState state = STANDBY;

// ── Timing Variables ─────────────────────────────────────────
unsigned long stateStartTime = 0;
unsigned long lastTriggerTime = 0;

unsigned long pir1LastHigh = 0;
unsigned long pir2LastHigh = 0;
const unsigned long OVERLAP_WINDOW = 3000;

const unsigned long PI_TIMEOUT   = 10000;
const unsigned long SUCCESS_TIME = 27000;
const unsigned long FAIL_TIME    = 12000;
const unsigned long PIR_COOLDOWN = 5000;

void setup() {
  Serial.begin(115200);

  pinMode(pirPin1, INPUT);
  pinMode(pirPin2, INPUT);
  pinMode(buzzerPin, OUTPUT);
  pinMode(ledRed,    OUTPUT);
  pinMode(ledGreen,  OUTPUT);
  pinMode(ledYellow, OUTPUT);
  pinMode(relay, OUTPUT);

  for (int i = 0; i < 10; i++) {
    digitalWrite(ledYellow, HIGH); delay(500);
    digitalWrite(ledYellow, LOW);  delay(500);
  }

  digitalWrite(ledYellow, HIGH);
  Serial.println("ESP32 System Ready. Waiting for BOTH sensors...");
}

void loop() {
  switch (state) {

    // ── STANDBY ─────────────────────────────────────────────
    case STANDBY: {
      if (digitalRead(pirPin1) == HIGH) {
        pir1LastHigh = millis();
      }
      if (digitalRead(pirPin2) == HIGH) {
        pir2LastHigh = millis();
      }

      bool pir1Active = (pir1LastHigh > 0) && (millis() - pir1LastHigh <= OVERLAP_WINDOW);
      bool pir2Active = (pir2LastHigh > 0) && (millis() - pir2LastHigh <= OVERLAP_WINDOW);

      if (pir1Active && pir2Active && (millis() - lastTriggerTime > PIR_COOLDOWN)) {
        
        lastTriggerTime = millis();
        pir1LastHigh = 0; 
        pir2LastHigh = 0;

        state = WAITING_FOR_PI;
        stateStartTime = millis();

        digitalWrite(ledYellow, LOW);

        Serial.println("MOTION_DETECTED");
        Serial.flush();
        Serial.println("📡 Dual Trigger Activated");
      }
      break;
    }

    // ── WAITING FOR RASPBERRY PI ─────────────────────────────
    case WAITING_FOR_PI:
      if (Serial.available() > 0) {
        String response = Serial.readStringUntil('\n');
        response.trim();

        Serial.print("📥 Received: ");
        Serial.println(response);

        if (response == "AUTH_SUCCESS") {
          state = SHOW_SUCCESS;
          stateStartTime = millis();

          // Flush buffer before blocking melody call
          while (Serial.available()) Serial.read();

          digitalWrite(ledGreen, HIGH);
          digitalWrite(relay, HIGH);
          playSuccessMelody();

          // ← FIX: break out of switch so the timeout check below never runs
          break;
        }

        else if (response == "AUTH_FAIL") {
          state = SHOW_FAIL;
          stateStartTime = millis();

          // Flush buffer before blocking melody call
          while (Serial.available()) Serial.read();

          digitalWrite(ledRed, HIGH);
          playFailMelody();

          // ← FIX: break out of switch so the timeout check below never runs
          break;
        }
      }

      // Timeout if Pi does not respond — only reached if no valid response was received
      if (millis() - stateStartTime > PI_TIMEOUT) {
        Serial.println("⏱ Timeout → FAIL");

        state = SHOW_FAIL;
        stateStartTime = millis();

        while (Serial.available()) Serial.read();

        digitalWrite(ledRed, HIGH);
        playFailMelody();
      }
      break;

    // ── SUCCESS ──────────────────────────────────────────────
    case SHOW_SUCCESS:
      if (millis() - stateStartTime > SUCCESS_TIME) {
        digitalWrite(ledGreen, LOW);
        digitalWrite(relay, LOW);
        backToStandby();
      }
      break;

    // ── FAIL ─────────────────────────────────────────────────
    case SHOW_FAIL:
      if (millis() - stateStartTime > FAIL_TIME) {
        digitalWrite(ledRed, LOW);
        backToStandby();
      }
      break;
  }
}

// ── MELODY FUNCTIONS ─────────────────────────────────────────
void playFailMelody() {
  int totalNotes = sizeof(failMelody) / sizeof(failMelody[0]);

  for (int thisNote = 0; thisNote < totalNotes; thisNote++) {
    int noteDuration = 1500 / failDurations[thisNote];
    
    if (failMelody[thisNote] == 0) {
      noTone(buzzerPin);
    } else {
      tone(buzzerPin, failMelody[thisNote], noteDuration);
    }

    int pauseBetweenNotes = noteDuration * 1.30;
    delay(pauseBetweenNotes);

    noTone(buzzerPin);
  }
}

void playSuccessMelody() {
  int totalNotes = sizeof(successMelody) / sizeof(successMelody[0]);

  for (int thisNote = 0; thisNote < totalNotes; thisNote++) {
    int noteDuration = 1000 / successDurations[thisNote];
    
    tone(buzzerPin, successMelody[thisNote], noteDuration);

    int pauseBetweenNotes = noteDuration * 1.30;
    delay(pauseBetweenNotes);

    noTone(buzzerPin);
  }
}

// ── BACK TO STANDBY ──────────────────────────────────────────
void backToStandby() {
  while (Serial.available()) Serial.read();

  delay(2000);

  // Wait for PIR to settle — but with a hard 15s timeout so we never get stuck
  unsigned long waitStart = millis();
  while ((digitalRead(pirPin1) == HIGH || digitalRead(pirPin2) == HIGH)
         && (millis() - waitStart < 3000)) {
    delay(200);
  }

  // Extra buffer after pins drop (or timeout)
  delay(1000);

  pir1LastHigh = 0;
  pir2LastHigh = 0;
  lastTriggerTime = millis();

  state = STANDBY;

  digitalWrite(ledYellow, HIGH);
  digitalWrite(ledRed,    LOW);
  digitalWrite(ledGreen,  LOW);
  digitalWrite(buzzerPin, LOW);
  digitalWrite(relay,     LOW);

  Serial.println("🔄 Back to STANDBY");
}