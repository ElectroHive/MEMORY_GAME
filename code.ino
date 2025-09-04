/***** BOARD SELECTION *****/
// Keep one, comment out the others
#define BOARD_UNO
// #define BOARD_NODEMCU   // Uncomment if you use NodeMCU

/***** GAME SETTINGS *****/
#define NUM_LEDS       5
#define START_LEVEL    3
#define MAX_LEVEL      50
#define SHOW_ON_MS     550
#define SHOW_OFF_MS    280
#define DEBOUNCE_MS    35
#define SERIAL_BAUD    115200

/***** PINS *****/
#ifdef BOARD_UNO
// Arduino UNO/Nano suggested pin mapping
int ledPins[NUM_LEDS] = {2, 3, 4, 5, 6};      // LEDs
int btnPins[NUM_LEDS] = {7, 8, 9, 10, 11};    // Buttons (INPUT_PULLUP → connect to GND)
int buzzerPin         = 12;
int okLedPin          = 13;                   // Success LED (yellow/green) - onboard LED also here
int errLedPin         = A0;                   // Can be changed (~ 4..12)
#endif

#ifdef BOARD_NODEMCU
// NodeMCU (ESP8266) - GPIO numbers, not D labels
// Board labels: D0..D8 → GPIO mapping: D1=5, D2=4, D5=14, D6=12, D7=13, D8=15
int ledPins[NUM_LEDS] = {5, 4, 14, 12, 13};   // D1,D2,D5,D6,D7
int btnPins[NUM_LEDS] = {16, 0, 2, 15, 3};    // D0,D3,D4,D8,RX* (connect to GND; avoid RX if possible)
int buzzerPin         = 1;                    // TX (prefer another pin)
int okLedPin          = 2;                    // D4 (blue LED on board)
int errLedPin         = 15;                   // D8
#endif

/***** VARIABLES *****/
int sequenceBuf[MAX_LEVEL];
int level        = START_LEVEL;
int playerIndex  = 0;

// Function to light one LED with optional tone
void lightOne(int idx, int onMs = SHOW_ON_MS, bool withTone = true) {
  digitalWrite(ledPins[idx], HIGH);
  if (withTone) tone(buzzerPin, 550 + idx * 120, onMs - 30); // Sound frequency depends on LED index
  delay(onMs);
  digitalWrite(ledPins[idx], LOW);
  delay(SHOW_OFF_MS);
}

// Read button press once (returns index, -1 if none)
int readButtonOnce() {
  for (int i = 0; i < NUM_LEDS; i++) {
    if (digitalRead(btnPins[i]) == LOW) {
      delay(DEBOUNCE_MS);          // Debounce delay
      while (digitalRead(btnPins[i]) == LOW) { delay(1); } // Wait until release
      return i;
    }
  }
  return -1;
}

// OK feedback: light success LED + tone
void okFeedback() {
  digitalWrite(okLedPin, HIGH);
  tone(buzzerPin, 1100, 180);
  delay(200);
  digitalWrite(okLedPin, LOW);
}

// Error feedback: light error LED + tone
void errFeedback() {
  digitalWrite(errLedPin, HIGH);
  tone(buzzerPin, 280, 450);
  delay(500);
  digitalWrite(errLedPin, LOW);
}

// Show the sequence for current level
void showSequence(int len) {
  Serial.print(F("[SHOW] Level=")); Serial.print(level);
  Serial.print(F("  Seq: "));
  for (int i = 0; i < len; i++) { Serial.print(sequenceBuf[i]); Serial.print(' '); }
  Serial.println();

  for (int i = 0; i < len; i++) {
    Serial.print(F("  -> LED[")); Serial.print(sequenceBuf[i]); Serial.println(F("] ON"));
    lightOne(sequenceBuf[i]);
  }
}

// Reset to start level
void resetToStart() {
  level = START_LEVEL;
  playerIndex = 0;
  Serial.println(F("[RESET] Back to level 3"));
}

// Generate a random sequence for all levels
void genSequence() {
  for (int i = 0; i < MAX_LEVEL; i++) sequenceBuf[i] = random(NUM_LEDS);
  Serial.print(F("[GEN] Seq (first 20): "));
  for (int i = 0; i < 20; i++) { Serial.print(sequenceBuf[i]); Serial.print(' '); }
  Serial.println();
}

// Wait until all buttons are released
void waitAllButtonsReleased() {
  bool any;
  do {
    any = false;
    for (int i = 0; i < NUM_LEDS; i++) if (digitalRead(btnPins[i]) == LOW) any = true;
  } while (any);
}

void setup() {
  Serial.begin(SERIAL_BAUD);
  delay(50);
  Serial.println(F("\n=== Memory Game Debug ==="));
  Serial.println(F("Buttons use INPUT_PULLUP → press = LOW, wire to GND!"));

  for (int i = 0; i < NUM_LEDS; i++) {
    pinMode(ledPins[i], OUTPUT);
    pinMode(btnPins[i], INPUT_PULLUP);
  }
  pinMode(buzzerPin, OUTPUT);
  pinMode(okLedPin, OUTPUT);
  pinMode(errLedPin, OUTPUT);

  // Quick LED test
  Serial.print(F("[TEST] LEDs: "));
  for (int i = 0; i < NUM_LEDS; i++) { Serial.print(i); Serial.print(' '); lightOne(i, 220, false); }
  Serial.println();

  randomSeed(analogRead(A0));   // Seed random generator (use millis() if A0 not free)
  genSequence();
  waitAllButtonsReleased();     // Ensure no button is pressed
}

void loop() {
  Serial.print(F("\n[LEVEL] ")); Serial.println(level);

  showSequence(level);

  playerIndex = 0;
  while (playerIndex < level) {
    int b = readButtonOnce();   // Non-blocking check
    if (b == -1) continue;

    Serial.print(F("[BTN] Pressed: ")); Serial.print(b);
    Serial.print(F("  Expected: ")); Serial.println(sequenceBuf[playerIndex]);

    if (b == sequenceBuf[playerIndex]) {
      okFeedback();
      playerIndex++;
      Serial.print(F("  -> OK (")); Serial.print(playerIndex); Serial.print('/'); Serial.print(level); Serial.println(')');

      if (playerIndex == level) {
        // Level completed
        Serial.println(F("[LEVEL UP] ✔"));
        for (int k = 0; k < 2; k++) {
          digitalWrite(okLedPin, HIGH);
          delay(120);
          digitalWrite(okLedPin, LOW);
          delay(120);
        }
        level++;
        if (level > MAX_LEVEL) level = MAX_LEVEL;

        // Prepare for next level
        playerIndex = 0;
        delay(600);   // Short pause before next level
        break;        // Exit while to show next sequence
      }

    } else {
      Serial.println(F("  -> WRONG ❌"));
      errFeedback();
      // Light all LEDs for 2 seconds as error effect
      for (int i = 0; i < NUM_LEDS; i++) digitalWrite(ledPins[i], HIGH);
      delay(1200);
      for (int i = 0; i < NUM_LEDS; i++) digitalWrite(ledPins[i], LOW);
      resetToStart();
      break;  // Go back to start level
    }
  }

  // Short delay between levels
  delay(400);
}
