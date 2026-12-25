#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// OLED settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
  SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET
);

// Pin connections
#define POT_PIN 34
#define RED_LED 18
#define GREEN_LED 19
#define BUZZER 25
#define BUTTON_PIN 27

// Timing settings - unchanged
const unsigned long readInterval = 4000;
const unsigned long displayInterval = 500;
const unsigned long ecgInterval = 100;
const unsigned long heartInterval = 1500;

const unsigned long buzzerOnTime = 4000;
const unsigned long buzzerOffTime = 2000;

// BPM variables
int bpm = 75;
bool normalCondition = true;

// Monitor control
bool monitorRunning = true;
bool heartVisible = true;

// Button debounce
int buttonReading = HIGH;
int lastButtonReading = HIGH;
int stableButtonState = HIGH;

unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Timers
unsigned long lastBpmRead = 0;
unsigned long lastDisplayUpdate = 0;
unsigned long lastEcgUpdate = 0;
unsigned long lastHeartUpdate = 0;
unsigned long alertStartTime = 0;

// ECG graph
const int graphWidth = 128;
int ecgData[graphWidth];

// Larger heart-shaped bitmap: 24 x 20 pixels
const unsigned char heartBitmap[] PROGMEM = {
  0x00, 0x00, 0x00,
  0x0F, 0x00, 0xF0,
  0x1F, 0xC1, 0xF8,
  0x3F, 0xE3, 0xFC,
  0x7F, 0xF7, 0xFE,
  0x7F, 0xFF, 0xFE,
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF,
  0xFF, 0xFF, 0xFF,
  0x7F, 0xFF, 0xFE,
  0x3F, 0xFF, 0xFC,
  0x1F, 0xFF, 0xF8,
  0x0F, 0xFF, 0xF0,
  0x07, 0xFF, 0xE0,
  0x03, 0xFF, 0xC0,
  0x01, 0xFF, 0x80,
  0x00, 0xFF, 0x00,
  0x00, 0x7E, 0x00,
  0x00, 0x3C, 0x00,
  0x00, 0x18, 0x00
};

// Read simulated BPM
void readBPM() {
  int potValue = analogRead(POT_PIN);

  bpm = map(potValue, 0, 4095, 40, 180);

  normalCondition = (bpm >= 60 && bpm <= 100);

  if (!normalCondition) {
    alertStartTime = millis();
  }
}

// Generate illustrative ECG-style waveform
int generateECGSample() {
  unsigned long beatDuration = 60000UL / bpm;
  unsigned long phase = millis() % beatDuration;

  int p = (int)((phase * 1000UL) / beatDuration);

  if (p < 120) return 0;
  if (p < 200) return -2;
  if (p < 260) return 2;
  if (p < 310) return -11;
  if (p < 360) return 6;
  if (p < 430) return 0;
  if (p < 550) return -3;
  if (p < 650) return 0;

  return 0;
}

// Update scrolling graph
void updateECG() {
  for (int i = 0; i < graphWidth - 1; i++) {
    ecgData[i] = ecgData[i + 1];
  }

  ecgData[graphWidth - 1] = generateECGSample();
}

// Draw ECG graph
void drawECG() {
  display.drawLine(0, 57, 127, 57, SSD1306_WHITE);

  for (int i = 1; i < graphWidth; i++) {
    int y1 = 57 + ecgData[i - 1];
    int y2 = 57 + ecgData[i];

    y1 = constrain(y1, 48, 63);
    y2 = constrain(y2, 48, 63);

    display.drawLine(i - 1, y1, i, y2, SSD1306_WHITE);
  }
}

// Draw OLED dashboard
void drawDashboard() {
  display.clearDisplay();

  // Heading
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("HEART RATE MONITOR");

  display.drawLine(0, 10, 127, 10, SSD1306_WHITE);

  // BPM reading
  display.setTextSize(2);
  display.setCursor(0, 16);
  display.print(bpm);

  display.setTextSize(1);
  display.setCursor(48, 23);
  display.print("BPM");

  // Corrected larger heart symbol
  if (heartVisible) {
    display.drawBitmap(
      100, 14,
      heartBitmap,
      24, 20,
      SSD1306_WHITE
    );
  }

  // Status
  display.setTextSize(1);
  display.setCursor(0, 39);

  if (normalCondition) {
    display.print("STATUS: NORMAL");
  } else {
    display.print("STATUS: ALERT");
  }

  // ECG graph
  drawECG();

  display.display();
}

// LED control
void updateLEDs() {
  if (normalCondition) {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(RED_LED, LOW);
  } else {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
  }
}

// Buzzer control
void updateBuzzer() {
  if (!normalCondition) {
    unsigned long elapsed = millis() - alertStartTime;
    unsigned long cycleTime = buzzerOnTime + buzzerOffTime;

    if ((elapsed % cycleTime) < buzzerOnTime) {
      tone(BUZZER, 1000);
    } else {
      noTone(BUZZER);
    }
  } else {
    noTone(BUZZER);
  }
}

// Pushbutton pause/resume
void checkButton() {
  buttonReading = digitalRead(BUTTON_PIN);

  if (buttonReading != lastButtonReading) {
    lastDebounceTime = millis();
  }

  if ((millis() - lastDebounceTime) > debounceDelay) {
    if (buttonReading != stableButtonState) {
      stableButtonState = buttonReading;

      if (stableButtonState == LOW) {
        monitorRunning = !monitorRunning;

        if (!monitorRunning) {
          noTone(BUZZER);
          digitalWrite(RED_LED, LOW);
          digitalWrite(GREEN_LED, LOW);
        } else {
          alertStartTime = millis();
        }
      }
    }
  }

  lastButtonReading = buttonReading;
}

// Pause screen
void drawPauseScreen() {
  display.clearDisplay();

  display.setTextSize(2);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(20, 18);
  display.println("MONITOR");

  display.setCursor(35, 40);
  display.println("PAUSED");

  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(RED_LED, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  Wire.begin(21, 22);

  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED initialization failed");
    while (true) {}
  }

  // Initialize graph
  for (int i = 0; i < graphWidth; i++) {
    ecgData[i] = 0;
  }

  // Intro screen
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(15, 25);
  display.println("HEART RATE MONITOR");
  display.display();

  delay(4000);

  readBPM();

  unsigned long now = millis();

  lastBpmRead = now;
  lastDisplayUpdate = now;
  lastEcgUpdate = now;
  lastHeartUpdate = now;
  alertStartTime = now;
}

void loop() {
  checkButton();

  if (!monitorRunning) {
    drawPauseScreen();
    return;
  }

  unsigned long now = millis();

  // BPM reading every 4 seconds
  if (now - lastBpmRead >= readInterval) {
    lastBpmRead = now;
    readBPM();
  }

  // ECG graph update every 100 ms
  if (now - lastEcgUpdate >= ecgInterval) {
    lastEcgUpdate = now;
    updateECG();
  }

  // Heart animation every 1500 ms
  if (now - lastHeartUpdate >= heartInterval) {
    lastHeartUpdate = now;
    heartVisible = !heartVisible;
  }

  updateLEDs();
  updateBuzzer();

  // OLED refresh every 500 ms
  if (now - lastDisplayUpdate >= displayInterval) {
    lastDisplayUpdate = now;
    drawDashboard();
  }
}
