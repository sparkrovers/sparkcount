#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>

// OLED Display Settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDR 0x3C

// Sound Theme: 1 = Retro Arcade, 2 = Sci-Fi Scanner, 3 = Musical Arpeggio
#define SOUND_THEME 2

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// Pin Definitions
const int SENSOR_1_PIN = 2; // Outer sensor signal (Entry first)
const int SENSOR_2_PIN = 3; // Inner sensor signal (Exit first)
const int BUZZER_PIN   = 4; // Passive 2-pin buzzer
const int SENSOR_1_PWR = 5; // Digital power pin for IR Sensor 1
const int SENSOR_2_PWR = 6; // Digital power pin for IR Sensor 2
const int BUTTON_PIN   = 7; // 2-pin momentary push button (D7 S to D7 G)
const int DETECTED     = LOW;

// Timing Constants (in milliseconds)
const unsigned long IDLE_POLL_MS      = 50;    // Check every 50ms when idle
const unsigned long ACTIVE_POLL_MS    = 15;    // Check faster during entry/exit
const unsigned long TIMEOUT_MS        = 2000;  // Sensor sequence timeout
const unsigned long LONG_PRESS_MS     = 1500;  // Hold 1.5s for ON/OFF + Reset
const unsigned long SCREEN_TIMEOUT_MS = 15000; // Auto-sleep OLED after 15s idle

// State Machine
enum State {
  IDLE,
  WAIT_FOR_SENSOR_2,
  WAIT_FOR_SENSOR_1,
  WAIT_FOR_CLEAR
};

State currentState = IDLE;
unsigned long stateStartTime   = 0;
unsigned long lastPollTime     = 0;
unsigned long lastActivityTime = 0;

int studentCount = 0;
String lastAction = "Ready";
bool isScreenSleeping = false;

// Empty ISR just to wake the ATmega328P from Deep Sleep via D7
ISR(PCINT2_vect) {
  // Wake-up trigger only
}

// Function declarations
void checkButton();
void wakeScreen();
void sleepScreen();
void enterDeepSleep();
void playSound(bool isEntry);
void drawStaticUI();
void updateDisplay();
void playAnimation(bool isEntry);

void setup() {
  Serial.begin(9600);

  pinMode(SENSOR_1_PIN, INPUT);
  pinMode(SENSOR_2_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP); // Button connects D7 to GND

  // Set sensor power pins as outputs and start them OFF
  pinMode(SENSOR_1_PWR, OUTPUT);
  pinMode(SENSOR_2_PWR, OUTPUT);
  digitalWrite(SENSOR_1_PWR, LOW);
  digitalWrite(SENSOR_2_PWR, LOW);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDR)) {
    Serial.println(F("SSD1306 allocation failed"));
    for (;;);
  }

  display.setRotation(2); // Rotate display 180 degrees for upside-down mounting

  lastActivityTime = millis();
  updateDisplay();
  playSound(true); // Startup jingle
  Serial.println(F("System Ready."));
}

void loop() {
  unsigned long now = millis();

  // 1. Always check the button first for instant response
  checkButton();

  // 2. Check OLED auto-sleep timer
  if (!isScreenSleeping && (now - lastActivityTime >= SCREEN_TIMEOUT_MS)) {
    sleepScreen();
    Serial.println(F("OLED Auto-Sleep (Timer)"));
  }

  // 3. Wait until it's time for the next sensor check
  unsigned long pollInterval = (currentState == IDLE) ? IDLE_POLL_MS : ACTIVE_POLL_MS;
  if (now - lastPollTime < pollInterval) {
    return;
  }
  lastPollTime = now;

  // 4. Power ON both IR sensors briefly
  digitalWrite(SENSOR_1_PWR, HIGH);
  digitalWrite(SENSOR_2_PWR, HIGH);
  delay(3); // Stabilize sensors

  // 5. Read both sensors
  bool s1 = (digitalRead(SENSOR_1_PIN) == DETECTED);
  bool s2 = (digitalRead(SENSOR_2_PIN) == DETECTED);

  // 6. Power OFF both IR sensors immediately
  digitalWrite(SENSOR_1_PWR, LOW);
  digitalWrite(SENSOR_2_PWR, LOW);

  // 7. Process the state machine
  switch (currentState) {
    case IDLE:
      if (s1 && !s2) {
        currentState = WAIT_FOR_SENSOR_2;
        stateStartTime = now;
      } else if (s2 && !s1) {
        currentState = WAIT_FOR_SENSOR_1;
        stateStartTime = now;
      }
      break;

    case WAIT_FOR_SENSOR_2:
      if (s2) {
        studentCount++;
        lastAction = "Entry (+1)";
        lastActivityTime = millis();
        wakeScreen();
        playSound(true);
        playAnimation(true);
        updateDisplay();
        currentState = WAIT_FOR_CLEAR;
      } else if (now - stateStartTime > TIMEOUT_MS) {
        currentState = IDLE;
      }
      break;

    case WAIT_FOR_SENSOR_1:
      if (s1) {
        if (studentCount > 0) {
          studentCount--;
        }
        lastAction = "Exit (-1)";
        lastActivityTime = millis();
        wakeScreen();
        playSound(false);
        playAnimation(false);
        updateDisplay();
        currentState = WAIT_FOR_CLEAR;
      } else if (now - stateStartTime > TIMEOUT_MS) {
        currentState = IDLE;
      }
      break;

    case WAIT_FOR_CLEAR:
      if (!s1 && !s2) {
        delay(100);
        currentState = IDLE;
      }
      break;
  }
}

void wakeScreen() {
  if (isScreenSleeping) {
    display.ssd1306_command(SSD1306_DISPLAYON);
    isScreenSleeping = false;
  }
  lastActivityTime = millis();
}

void sleepScreen() {
  if (!isScreenSleeping) {
    display.ssd1306_command(SSD1306_DISPLAYOFF);
    isScreenSleeping = true;
  }
}

void checkButton() {
  if (digitalRead(BUTTON_PIN) == LOW) {
    delay(40); // Press debounce
    if (digitalRead(BUTTON_PIN) == LOW) {
      unsigned long pressStart = millis();
      bool isLongPress = false;

      // Measure how long the button is held
      while (digitalRead(BUTTON_PIN) == LOW) {
        if (millis() - pressStart >= LONG_PRESS_MS) {
          isLongPress = true;
          break;
        }
        delay(10);
      }

      if (isLongPress) {
        Serial.println(F("Button: Long Press -> Power Off & Reset"));
        enterDeepSleep();
      } else {
        // Short press -> Toggle Screen Sleep / Awake
        Serial.println(F("Button: Short Press -> Toggle Screen"));
        if (isScreenSleeping) {
          wakeScreen();
          updateDisplay();
          tone(BUZZER_PIN, 1200, 50);
          delay(50);
          noTone(BUZZER_PIN);
        } else {
          sleepScreen();
          tone(BUZZER_PIN, 600, 50);
          delay(50);
          noTone(BUZZER_PIN);
        }

        // Release debounce so a single tap never double-triggers
        delay(150);
      }
    }
  }
}

void enterDeepSleep() {
  // Reset student counter to 0
  studentCount = 0;
  lastAction = "Ready";

  // Show "POWER OFF / Count Reset" message and play shutdown sound
  display.ssd1306_command(SSD1306_DISPLAYON);
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(2);
  display.setCursor(10, 16);
  display.println(F("POWER OFF"));
  display.setTextSize(1);
  display.setCursor(28, 42);
  display.println(F("Count Reset"));
  display.display();
  playSound(false);
  delay(600);

  // Turn off OLED and IR sensors
  display.ssd1306_command(SSD1306_DISPLAYOFF);
  digitalWrite(SENSOR_1_PWR, LOW);
  digitalWrite(SENSOR_2_PWR, LOW);
  noTone(BUZZER_PIN);

  // Wait for button release before going to sleep
  while (digitalRead(BUTTON_PIN) == LOW) {
    delay(20);
  }
  delay(100);

  // Stay in Deep Sleep until a valid 1.5s long press wakes it up
  while (true) {
    // Enable Pin Change Interrupt on D7 (PCINT23)
    PCIFR  |= (1 << PCIF2);   // Clear pending interrupt flags
    PCICR  |= (1 << PCIE2);   // Enable Pin Change Interrupt group 2 (D0-D7)
    PCMSK2 |= (1 << PCINT23); // Enable interrupt on D7

    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sleep_enable();
    sleep_cpu(); // Nano sleeps here until button is pressed

    // --- WAKES UP HERE ---
    sleep_disable();
    PCMSK2 &= ~(1 << PCINT23); // Disable D7 interrupt while checking

    delay(40); // Debounce
    if (digitalRead(BUTTON_PIN) == LOW) {
      unsigned long pressStart = millis();
      bool longPressConfirmed = false;

      while (digitalRead(BUTTON_PIN) == LOW) {
        if (millis() - pressStart >= LONG_PRESS_MS) {
          longPressConfirmed = true;
          break;
        }
        delay(10);
      }

      if (longPressConfirmed) {
        break; // Valid long press: turn system back ON
      }
    }
  }

  // Wake up & restore system (with count at 0)
  isScreenSleeping = false;
  currentState = IDLE;
  lastActivityTime = millis();
  display.ssd1306_command(SSD1306_DISPLAYON);
  updateDisplay();
  playSound(true);
  Serial.println(F("System Woke Up."));

  // Wait for button release so loop() doesn't re-trigger
  while (digitalRead(BUTTON_PIN) == LOW) {
    delay(20);
  }
  delay(150);
}

void playSound(bool isEntry) {
  if (SOUND_THEME == 1) {
    // --- THEME 1: RETRO ARCADE ---
    if (isEntry) {
      tone(BUZZER_PIN, 988, 70);
      delay(75);
      tone(BUZZER_PIN, 1319, 180);
      delay(180);
    } else {
      for (int f = 900; f >= 300; f -= 60) {
        tone(BUZZER_PIN, f, 20);
        delay(20);
      }
    }
  } 
  else if (SOUND_THEME == 2) {
    // --- THEME 2: SCI-FI SCANNER ---
    if (isEntry) {
      for (int f = 600; f <= 2200; f += 160) {
        tone(BUZZER_PIN, f, 15);
        delay(12);
      }
      delay(25);
      tone(BUZZER_PIN, 2600, 60);
      delay(60);
    } else {
      for (int f = 2000; f >= 400; f -= 100) {
        tone(BUZZER_PIN, f, 18);
        delay(15);
      }
    }
  } 
  else if (SOUND_THEME == 3) {
    // --- THEME 3: MUSICAL ARPEGGIO ---
    if (isEntry) {
      int notes[] = {523, 659, 784, 1047};
      for (int i = 0; i < 4; i++) {
        tone(BUZZER_PIN, notes[i], 65);
        delay(70);
      }
    } else {
      int notes[] = {784, 659, 523};
      for (int i = 0; i < 3; i++) {
        tone(BUZZER_PIN, notes[i], 85);
        delay(90);
      }
    }
  }

  noTone(BUZZER_PIN);
}

void drawStaticUI() {
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(18, 0);
  display.println(F("STUDENT COUNTER"));
  display.drawLine(0, 12, 128, 12, SSD1306_WHITE);

  display.setTextSize(3);
  display.setCursor(45, 20);
  display.println(studentCount);
}

void updateDisplay() {
  drawStaticUI();

  display.setTextSize(1);
  display.setCursor(0, 54);
  display.print(F("Status: "));
  display.println(lastAction);

  display.display();
}

void playAnimation(bool isEntry) {
  int startX = isEntry ? 0 : 108;
  int endX   = isEntry ? 108 : 0;
  int step   = isEntry ? 12 : -12;

  for (int x = startX; isEntry ? (x <= endX) : (x >= endX); x += step) {
    drawStaticUI();

    if (isEntry) {
      display.fillRect(x, 54, 12, 4, SSD1306_WHITE);
      display.fillTriangle(x + 12, 50, x + 12, 62, x + 20, 56, SSD1306_WHITE);
    } else {
      display.fillTriangle(x + 8, 50, x + 8, 62, x, 56, SSD1306_WHITE);
      display.fillRect(x + 8, 54, 12, 4, SSD1306_WHITE);
    }

    display.display();
    delay(25);
  }
}
// END OF CODE