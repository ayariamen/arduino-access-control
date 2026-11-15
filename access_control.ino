#include <Keypad.h>
#include <LiquidCrystal.h>

// =====================================
// LCD
// =====================================

LiquidCrystal lcd(A0, A1, A2, A3, A4, A5);

// =====================================
// HARDWARE PINS
// =====================================

const byte TAMPER_PIN = 2;
const byte BUZZER_PIN = 3;

// =====================================
// KEYPAD
// =====================================

const byte ROWS = 4;
const byte COLS = 4;

char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};

// Corrected keypad mapping
byte rowPins[ROWS] = {11, 10, 9, 8};
byte colPins[COLS] = {7, 6, 5, 4};

Keypad keypad = Keypad(
  makeKeymap(keys),
  rowPins,
  colPins,
  ROWS,
  COLS
);

// =====================================
// SECURITY SETTINGS
// =====================================

const byte CODE_LENGTH = 4;
const byte MAX_ATTEMPTS = 3;

const unsigned long LOCKOUT_DURATION = 30000;
const unsigned long FEEDBACK_DURATION = 2500;

char secretCode[5];
char enteredCode[5];

byte inputIndex = 0;
byte failedAttempts = 0;

bool lockedOut = false;
bool accessGranted = false;
bool tamperDetected = false;
bool showingFeedback = false;

unsigned long lockoutStart = 0;
unsigned long feedbackStart = 0;

volatile bool tamperInterruptFlag = false;

// =====================================
// ACTIVE BUZZER PATTERNS
// =====================================

// Success: one short beep
const byte successLevels[] = {HIGH, LOW};
const unsigned int successTimes[] = {180, 1};

// Failure: two short beeps
const byte failureLevels[] = {HIGH, LOW, HIGH, LOW};
const unsigned int failureTimes[] = {120, 100, 120, 1};

// Invalid input: one short beep
const byte invalidLevels[] = {HIGH, LOW};
const unsigned int invalidTimes[] = {80, 1};

const byte* activeLevels = NULL;
const unsigned int* activeTimes = NULL;

byte buzzerStep = 0;
byte buzzerStepCount = 0;

unsigned long buzzerStepStart = 0;

// =====================================
// BUZZER CONTROL
// =====================================

void startBuzzerPattern(byte pattern) {

  buzzerStep = 0;
  buzzerStepStart = millis();

  if (pattern == 1) {
    activeLevels = successLevels;
    activeTimes = successTimes;
    buzzerStepCount = 2;
  }
  else if (pattern == 2) {
    activeLevels = failureLevels;
    activeTimes = failureTimes;
    buzzerStepCount = 4;
  }
  else {
    activeLevels = invalidLevels;
    activeTimes = invalidTimes;
    buzzerStepCount = 2;
  }

  digitalWrite(BUZZER_PIN, activeLevels[0]);
}

void updateBuzzer() {

  if (tamperDetected) {
    digitalWrite(BUZZER_PIN, HIGH);
    return;
  }

  if (activeLevels == NULL) return;

  if (millis() - buzzerStepStart >= activeTimes[buzzerStep]) {

    buzzerStep++;

    if (buzzerStep >= buzzerStepCount) {

      digitalWrite(BUZZER_PIN, LOW);

      activeLevels = NULL;
      activeTimes = NULL;

      return;
    }

    digitalWrite(BUZZER_PIN, activeLevels[buzzerStep]);
    buzzerStepStart = millis();
  }
}

// =====================================
// TAMPER INTERRUPT
// =====================================

void tamperISR() {
  tamperInterruptFlag = true;
}

// =====================================
// GENERATE RANDOM CODE
// =====================================

void generateSecretCode() {

  randomSeed(analogRead(A1) ^ micros());

  for (byte i = 0; i < CODE_LENGTH; i++) {
    secretCode[i] = '0' + random(0, 10);
  }

  secretCode[4] = '\0';

  Serial.println("New security code generated.");
}

// =====================================
// CLEAR INPUT
// =====================================

void clearInput() {

  inputIndex = 0;

  for (byte i = 0; i < CODE_LENGTH; i++) {
    enteredCode[i] = '\0';
  }
}

// =====================================
// HOME SCREEN
// =====================================

void showHomeScreen() {

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("ENTER ACCESS PIN");

  lcd.setCursor(0, 1);

  for (byte i = 0; i < CODE_LENGTH; i++) {
    lcd.print(i < inputIndex ? "*" : "_");
    lcd.print(" ");
  }
}

// =====================================
// HOT AND COLD FEEDBACK
// =====================================

void calculateFeedback(byte &hot, byte &cold) {

  hot = 0;
  cold = 0;

  byte secretFrequency[10] = {0};
  byte enteredFrequency[10] = {0};

  for (byte i = 0; i < CODE_LENGTH; i++) {

    if (secretCode[i] == enteredCode[i]) {
      hot++;
    }
    else {
      secretFrequency[secretCode[i] - '0']++;
      enteredFrequency[enteredCode[i] - '0']++;
    }
  }

  for (byte i = 0; i < 10; i++) {
    cold += min(secretFrequency[i], enteredFrequency[i]);
  }
}

// =====================================
// SUBMIT ACCESS CODE
// =====================================

void submitCode() {

  byte hot = 0;
  byte cold = 0;

  calculateFeedback(hot, cold);

  // Clear stored PIN immediately
  clearInput();

  Serial.println("--------------------");
  Serial.println("ACCESS ATTEMPT");

  Serial.print("HOT: ");
  Serial.println(hot);

  Serial.print("COLD: ");
  Serial.println(cold);

  if (hot == CODE_LENGTH) {

    accessGranted = true;
    failedAttempts = 0;

    lcd.clear();

    lcd.setCursor(0, 0);
    lcd.print("ACCESS GRANTED");

    lcd.setCursor(0, 1);
    lcd.print("WELCOME!");

    startBuzzerPattern(1);

    Serial.println("ACCESS GRANTED");

    return;
  }

  failedAttempts++;

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("HOT:");
  lcd.print(hot);
  lcd.print(" COLD:");
  lcd.print(cold);

  lcd.setCursor(0, 1);
  lcd.print("Attempts: ");
  lcd.print(failedAttempts);
  lcd.print("/");
  lcd.print(MAX_ATTEMPTS);

  startBuzzerPattern(2);

  Serial.print("Failed attempts: ");
  Serial.println(failedAttempts);

  showingFeedback = true;
  feedbackStart = millis();

  if (failedAttempts >= MAX_ATTEMPTS) {

    lockedOut = true;
    lockoutStart = millis();

    Serial.println("SYSTEM LOCKED FOR 30 SECONDS");
  }
}

// =====================================
// TAMPER ALARM
// =====================================

void activateTamperAlarm() {

  if (tamperDetected) return;

  tamperDetected = true;

  activeLevels = NULL;
  activeTimes = NULL;

  digitalWrite(BUZZER_PIN, HIGH);

  Serial.println("!!! TAMPER DETECTED !!!");

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("TAMPER DETECTED");

  lcd.setCursor(0, 1);
  lcd.print("SYSTEM DISABLED");
}

// =====================================
// LOCKOUT
// =====================================

void handleLockout() {

  unsigned long elapsed = millis() - lockoutStart;

  if (elapsed >= LOCKOUT_DURATION) {

    lockedOut = false;
    failedAttempts = 0;

    clearInput();
    showHomeScreen();

    Serial.println("LOCKOUT ENDED");

    return;
  }

  unsigned long remaining =
    (LOCKOUT_DURATION - elapsed + 999) / 1000;

  lcd.setCursor(0, 0);
  lcd.print("SYSTEM LOCKED   ");

  lcd.setCursor(0, 1);
  lcd.print("Wait ");
  lcd.print(remaining);
  lcd.print(" seconds   ");
}

// =====================================
// SETUP
// =====================================

void setup() {

  Serial.begin(9600);

  lcd.begin(16, 2);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  pinMode(TAMPER_PIN, INPUT_PULLUP);

  clearInput();
  generateSecretCode();

  attachInterrupt(
    digitalPinToInterrupt(TAMPER_PIN),
    tamperISR,
    FALLING
  );

  lcd.clear();

  lcd.setCursor(0, 0);
  lcd.print("ACCESS CONTROL");

  lcd.setCursor(0, 1);
  lcd.print("SYSTEM ONLINE");

  Serial.println("ACCESS CONTROL ONLINE");

  delay(1200);

  showHomeScreen();
}

// =====================================
// MAIN LOOP
// =====================================

void loop() {

  updateBuzzer();

  if (tamperInterruptFlag) {

    noInterrupts();
    tamperInterruptFlag = false;
    interrupts();

    activateTamperAlarm();
  }

  if (tamperDetected) return;

  if (accessGranted) return;

  if (lockedOut) {
    handleLockout();
    return;
  }

  if (showingFeedback) {

    if (millis() - feedbackStart >= FEEDBACK_DURATION) {

      showingFeedback = false;

      showHomeScreen();
    }

    return;
  }

  char key = keypad.getKey();

  if (!key) return;

  if (key == '*') {

    clearInput();
    showHomeScreen();

    Serial.println("INPUT CLEARED");
  }

  else if (key == '#') {

    if (inputIndex == CODE_LENGTH) {
      submitCode();
    }
    else {
      lcd.setCursor(0, 1);
      lcd.print("ENTER 4 DIGITS  ");

      startBuzzerPattern(3);
    }
  }

  else if (key >= '0' && key <= '9') {

    if (inputIndex < CODE_LENGTH) {

      enteredCode[inputIndex] = key;
      inputIndex++;

      lcd.setCursor(0, 1);

      for (byte i = 0; i < CODE_LENGTH; i++) {
        lcd.print(i < inputIndex ? "*" : "_");
        lcd.print(" ");
      }
    }
  }
}
