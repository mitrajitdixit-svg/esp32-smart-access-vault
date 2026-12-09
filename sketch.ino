#include <Wire.h>
#include <Keypad.h>
#include <ESP32Servo.h>
#include <Preferences.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>

// OLED Setup
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// MPU6050 & Non-Volatile Storage
Adafruit_MPU6050 mpu;
Preferences preferences;

// Servo & Alert Pins
const int PIN_SERVO     = 18;
const int PIN_BUZZER    = 19;
const int PIN_LED_RED   = 4;
const int PIN_LED_GREEN = 2;

Servo lockServo;

// 4x4 Keypad Setup
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1', '2', '3', 'A'},
  {'4', '5', '6', 'B'},
  {'7', '8', '9', 'C'},
  {'*', '0', '#', 'D'}
};
byte rowPins[ROWS] = {13, 12, 14, 27};
byte colPins[COLS] = {26, 25, 33, 32};
Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, ROWS, COLS);

// Vault State Machine (Added SET_PIN state)
enum VaultState { LOCKED, UNLOCKED, SET_PIN, LOCKOUT, TAMPER_ALARM };
VaultState currentState = LOCKED;

// Security Credentials & Timers
String masterPIN = "2580"; // Loaded from Flash on boot
String enteredPIN = "";
int failedAttempts = 0;
unsigned long stateTimer = 0;
const unsigned long LOCKOUT_DURATION = 15000;
const float TAMPER_THRESHOLD = 14.0;

void beep(int freq, int duration) {
  tone(PIN_BUZZER, freq, duration);
}

void updateDisplay() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("== SMART ACCESS VAULT ==");
  display.drawLine(0, 10, 128, 10, SSD1306_WHITE);

  if (currentState == LOCKED) {
    display.setCursor(0, 18);
    display.println("STATUS: [ LOCKED ]");
    display.setCursor(0, 32);
    display.print("ENTER PIN: ");
    for (int i = 0; i < enteredPIN.length(); i++) display.print("*");
    display.setCursor(0, 50);
    display.println("[#] Enter   [*] Clear");
  } 
  else if (currentState == UNLOCKED) {
    display.setCursor(0, 16);
    display.setTextSize(2);
    display.println("UNLOCKED");
    display.setTextSize(1);
    display.setCursor(0, 40);
    display.println("[*] Re-Lock Vault");
    display.setCursor(0, 52);
    display.println("[A] Change Password");
  } 
  else if (currentState == SET_PIN) {
    display.setCursor(0, 16);
    display.println("SET NEW PIN (4-6 dig)");
    display.setCursor(0, 32);
    display.print("NEW PIN: ");
    display.print(enteredPIN); // Visible while setting so user avoids typos
    display.setCursor(0, 50);
    display.println("[#] Save   [*] Cancel");
  }
  else if (currentState == LOCKOUT) {
    unsigned long remaining = (LOCKOUT_DURATION - (millis() - stateTimer)) / 1000;
    display.setCursor(0, 20);
    display.println("TOO MANY ATTEMPTS!");
    display.setCursor(0, 38);
    display.printf("Retry in: %lu sec", remaining + 1);
  } 
  else if (currentState == TAMPER_ALARM) {
    display.setCursor(0, 18);
    display.println("!! TAMPER DETECTED !!");
    display.setCursor(0, 32);
    display.println("VIBRATION / TILT ALERT");
    display.setCursor(0, 48);
    display.println("Enter PIN + [#] Reset");
    display.setCursor(0, 56);
    display.print("PIN: ");
    for (int i = 0; i < enteredPIN.length(); i++) display.print("*");
  }

  display.display();
}

void lockVault() {
  currentState = LOCKED;
  enteredPIN = "";
  lockServo.write(0);
  digitalWrite(PIN_LED_RED, HIGH);
  digitalWrite(PIN_LED_GREEN, LOW);
  beep(600, 150);
}

void unlockVault() {
  currentState = UNLOCKED;
  enteredPIN = "";
  failedAttempts = 0;
  lockServo.write(90);
  digitalWrite(PIN_LED_RED, LOW);
  digitalWrite(PIN_LED_GREEN, HIGH);
  beep(1200, 100);
  delay(120);
  beep(1600, 150);
}

void setup() {
  Serial.begin(115200);

  // Load saved PIN from ESP32 Flash Memory (defaults to "2580" on first boot)
  preferences.begin("vault-auth", false);
  masterPIN = preferences.getString("pin", "2580");

  pinMode(PIN_BUZZER, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);
  pinMode(PIN_LED_GREEN, OUTPUT);

  lockServo.attach(PIN_SERVO);

  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println("OLED failed");
    for (;;);
  }

  if (!mpu.begin()) {
    Serial.println("MPU6050 failed");
    for (;;);
  }
  mpu.setAccelerometerRange(MPU6050_RANGE_8_G);

  lockVault();
  updateDisplay();
}

void loop() {
  // 1. Tamper Detection via MPU6050
  if (currentState == LOCKED || currentState == LOCKOUT) {
    sensors_event_t a, g, temp;
    mpu.getEvent(&a, &g, &temp);
    float totalAccel = sqrt(sq(a.acceleration.x) + sq(a.acceleration.y) + sq(a.acceleration.z));

    if (totalAccel > TAMPER_THRESHOLD) {
      currentState = TAMPER_ALARM;
      enteredPIN = "";
    }
  }

  // 2. Siren & Flashing Red LED during Tamper Alarm
  if (currentState == TAMPER_ALARM) {
    if ((millis() / 200) % 2 == 0) {
      digitalWrite(PIN_LED_RED, HIGH);
      tone(PIN_BUZZER, 2000);
    } else {
      digitalWrite(PIN_LED_RED, LOW);
      tone(PIN_BUZZER, 1200);
    }
  }

  // 3. Lockout Countdown
  if (currentState == LOCKOUT) {
    if (millis() - stateTimer >= LOCKOUT_DURATION) {
      failedAttempts = 0;
      lockVault();
    }
    updateDisplay();
    delay(100);
    return;
  }

  // 4. Read Keypad Input
  char key = keypad.getKey();
  if (key) {
    beep(1000, 40);

    if (currentState == UNLOCKED) {
      if (key == '*') {
        lockVault();
      } else if (key == 'A') {
        currentState = SET_PIN;
        enteredPIN = "";
      }
    } 
    else if (currentState == SET_PIN) {
      if (key == '*') {
        // Cancel PIN change and return to UNLOCKED
        currentState = UNLOCKED;
        enteredPIN = "";
      } 
      else if (key == '#') {
        if (enteredPIN.length() >= 4) {
          masterPIN = enteredPIN;
          preferences.putString("pin", masterPIN); // Save permanently to Flash
          display.clearDisplay();
          display.setCursor(18, 28);
          display.println("NEW PIN SAVED!");
          display.display();
          beep(1500, 120);
          delay(1200);
          lockVault();
        } else {
          beep(300, 300); // Reject PINs shorter than 4 digits
        }
      } 
      else if (isDigit(key) && enteredPIN.length() < 6) {
        enteredPIN += key; // Only allow numbers 0-9 in the PIN
      }
    }
    else if (currentState == LOCKED || currentState == TAMPER_ALARM) {
      if (key == '*') {
        enteredPIN = "";
      } 
      else if (key == '#') {
        if (enteredPIN == masterPIN) {
          noTone(PIN_BUZZER);
          unlockVault();
        } else {
          enteredPIN = "";
          failedAttempts++;
          beep(300, 400);
          if (failedAttempts >= 3 && currentState == LOCKED) {
            currentState = LOCKOUT;
            stateTimer = millis();
          }
        }
      } 
      else if (isDigit(key) && enteredPIN.length() < 6) {
        enteredPIN += key;
      }
    }
  }

  updateDisplay();
  delay(50);
}
