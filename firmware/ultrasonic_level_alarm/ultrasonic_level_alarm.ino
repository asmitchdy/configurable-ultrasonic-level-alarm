#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Preferences.h>

// ---------- Pin connections ----------
const int TRIG_PIN   = 25;
const int ECHO_PIN   = 26;  // Must connect through the resistor divider
const int LED_PIN    = 27;
const int BUZZER_PIN = 18;
const int UP_PIN     = 32;
const int DOWN_PIN   = 33;

// OLED I2C pins
const int OLED_SDA = 21;
const int OLED_SCL = 22;

// ---------- OLED ----------
const int SCREEN_WIDTH = 128;
const int SCREEN_HEIGHT = 64;

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);
bool oledReady = false;

// ---------- Saved alarm limit ----------
Preferences settings;
float alarmSetpointCm = 10.0;

// ---------- Alarm behaviour ----------
const float ALARM_CLEAR_MARGIN_CM = 1.0;
bool alarmActive = false;

// ---------- Sensor fault behaviour ----------
const int SENSOR_FAULT_AFTER = 3;
int consecutiveNoEcho = 0;
bool sensorFaultActive = false;
bool lastReadingValid = false;

// ---------- Button debounce ----------
const unsigned long DEBOUNCE_MS = 35;

int upLastRaw = HIGH;
int upStableState = HIGH;
unsigned long upLastChangeMs = 0;

int downLastRaw = HIGH;
int downStableState = HIGH;
unsigned long downLastChangeMs = 0;

// ---------- Distance filter ----------
const int FILTER_SIZE = 5;
float distanceSamples[FILTER_SIZE];
int sampleCount = 0;
int nextSampleIndex = 0;

unsigned long lastSensorReadMs = 0;
unsigned long lastDisplayUpdateMs = 0;

const unsigned long SENSOR_INTERVAL_MS = 70;
const unsigned long DISPLAY_INTERVAL_MS = 200;

// Existing small correction from your earlier measurements
const float DISTANCE_CORRECTION_CM = -0.2;

// ------------------------------------------------------------

float readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(3);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // A timeout means the sensor did not return an echo.
  unsigned long duration = pulseIn(ECHO_PIN, HIGH, 30000UL);

  if (duration == 0) {
    return -1.0;
  }

  float distanceCm = (duration * 0.0343f) / 2.0f;
  distanceCm += DISTANCE_CORRECTION_CM;

  if (distanceCm < 0) {
    distanceCm = 0;
  }

  return distanceCm;
}

void addDistanceSample(float distanceCm) {
  distanceSamples[nextSampleIndex] = distanceCm;
  nextSampleIndex = (nextSampleIndex + 1) % FILTER_SIZE;

  if (sampleCount < FILTER_SIZE) {
    sampleCount++;
  }
}

float getFilteredDistanceCm() {
  float sorted[FILTER_SIZE];

  for (int i = 0; i < sampleCount; i++) {
    sorted[i] = distanceSamples[i];
  }

  // Sort the samples and use the middle value (median).
  for (int i = 0; i < sampleCount - 1; i++) {
    for (int j = i + 1; j < sampleCount; j++) {
      if (sorted[j] < sorted[i]) {
        float temp = sorted[i];
        sorted[i] = sorted[j];
        sorted[j] = temp;
      }
    }
  }

  return sorted[sampleCount / 2];
}

void saveSetpoint() {
  settings.putFloat("limitCm", alarmSetpointCm);
}

void changeSetpoint(float amount) {
  float oldSetpoint = alarmSetpointCm;

  alarmSetpointCm += amount;
  alarmSetpointCm = constrain(alarmSetpointCm, 5.0f, 20.0f);

  if (alarmSetpointCm != oldSetpoint) {
    saveSetpoint();

    Serial.print("SETPOINT_CHANGED,");
    Serial.print(alarmSetpointCm, 1);
    Serial.println(" cm");
  }
}

void updateButtons() {
  unsigned long now = millis();

  // UP: GPIO32 connects to GND while pressed.
  int upRaw = digitalRead(UP_PIN);

  if (upRaw != upLastRaw) {
    upLastChangeMs = now;
    upLastRaw = upRaw;
  }

  if ((now - upLastChangeMs) >= DEBOUNCE_MS &&
      upRaw != upStableState) {
    upStableState = upRaw;

    if (upStableState == LOW) {
      changeSetpoint(0.5f);
    }
  }

  // DOWN: GPIO33 connects to GND while pressed.
  int downRaw = digitalRead(DOWN_PIN);

  if (downRaw != downLastRaw) {
    downLastChangeMs = now;
    downLastRaw = downRaw;
  }

  if ((now - downLastChangeMs) >= DEBOUNCE_MS &&
      downRaw != downStableState) {
    downStableState = downRaw;

    if (downStableState == LOW) {
      changeSetpoint(-0.5f);
    }
  }
}

void updateAlarm(float distanceCm) {
  // Turn on at or below the chosen limit.
  if (distanceCm <= alarmSetpointCm) {
    alarmActive = true;
  }
  // Clear only after moving 1 cm above the limit.
  else if (distanceCm >= alarmSetpointCm + ALARM_CLEAR_MARGIN_CM) {
    alarmActive = false;
  }

  digitalWrite(LED_PIN, alarmActive ? HIGH : LOW);
  digitalWrite(BUZZER_PIN, alarmActive ? HIGH : LOW);
}

void drawOLED(float distanceCm, bool hasReading) {
  if (!oledReady) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.println("LEVEL ALARM");

  display.setCursor(0, 16);
  display.print("Distance: ");

  if (hasReading) {
    display.print(distanceCm, 1);
    display.println(" cm");
  } else {
    display.println("CHECK SENSOR");
  }

  display.setCursor(0, 32);
  display.print("Limit:    ");
  display.print(alarmSetpointCm, 1);
  display.println(" cm");

  display.setCursor(0, 48);
  display.print("Status: ");

  if (!hasReading) {
    display.println("CHECK SENSOR");
  } else if (alarmActive) {
    display.println("HIGH LEVEL");
  } else {
    display.println("NORMAL");
  }

  display.display();
}

void setup() {
  Serial.begin(115200);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  pinMode(UP_PIN, INPUT_PULLUP);
  pinMode(DOWN_PIN, INPUT_PULLUP);

  digitalWrite(TRIG_PIN, LOW);
  digitalWrite(LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);

  // Load saved limit, or use 10 cm the first time.
  settings.begin("levelAlarm", false);
  alarmSetpointCm = settings.getFloat("limitCm", 10.0f);
  alarmSetpointCm = constrain(alarmSetpointCm, 5.0f, 20.0f);

  Wire.begin(OLED_SDA, OLED_SCL);
  oledReady = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  if (oledReady) {
    display.clearDisplay();
    display.display();
  } else {
    Serial.println("OLED not found; continuing with Serial Monitor.");
  }

  Serial.println();
  Serial.println("Ultrasonic level alarm started");
  Serial.print("Remembered alarm limit: ");
  Serial.print(alarmSetpointCm, 1);
  Serial.println(" cm");
  Serial.println("time_ms,distance_cm,setpoint_cm,status");
}

void loop() {
  updateButtons();

  unsigned long now = millis();

  if (now - lastSensorReadMs >= SENSOR_INTERVAL_MS) {
    lastSensorReadMs = now;

    float newDistanceCm = readDistanceCm();

    if (newDistanceCm >= 0) {
      lastReadingValid = true;
      consecutiveNoEcho = 0;
      sensorFaultActive = false;

      addDistanceSample(newDistanceCm);

      float filteredDistanceCm = getFilteredDistanceCm();
      updateAlarm(filteredDistanceCm);

      Serial.print(millis());
      Serial.print(",");
      Serial.print(filteredDistanceCm, 1);
      Serial.print(",");
      Serial.print(alarmSetpointCm, 1);
      Serial.print(",");
      Serial.println(alarmActive ? "HIGH LEVEL" : "NORMAL");
    } else {
      lastReadingValid = false;

      if (consecutiveNoEcho < SENSOR_FAULT_AFTER) {
        consecutiveNoEcho++;
      }

      if (consecutiveNoEcho >= SENSOR_FAULT_AFTER) {
        sensorFaultActive = true;
      }

      // Keep an existing level alarm active. If the sensor has
      // missed three echoes, also warn about the sensor fault.
      bool warningActive = alarmActive || sensorFaultActive;

      digitalWrite(LED_PIN, warningActive ? HIGH : LOW);
      digitalWrite(BUZZER_PIN, warningActive ? HIGH : LOW);

      Serial.print(millis());
      Serial.print(",NO_ECHO,");
      Serial.print(alarmSetpointCm, 1);

      if (sensorFaultActive) {
        Serial.println(",SENSOR_FAULT");
      } else {
        Serial.println(",NO_ECHO");
      }
    }
  }

  if (now - lastDisplayUpdateMs >= DISPLAY_INTERVAL_MS) {
    lastDisplayUpdateMs = now;

    if (lastReadingValid && sampleCount > 0) {
      drawOLED(getFilteredDistanceCm(), true);
    } else {
      drawOLED(0, false);
    }
  }
}
