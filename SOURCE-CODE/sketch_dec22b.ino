#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

// ===== Settings =====
const float sensorDistance = 0.30;  // المسافة بين الحساسين بالمتر (30 سم)
const float detectDistance = 15.0;  // مسافة الرصد بالسم
const float speedLimit     =0.3;   // أقصى سرعة مسموحة (كم/س)
const int   beepTime       = 30;
const int   violationBeep  = 400;
const unsigned long timeoutMs  = 5000; // 5 ثوانٍ لتناسب السرعات البطيئة (1 كم/س وأقل)
const unsigned long showTimeMs = 1500;

// ===== Pins =====
const int trig1 = 10;
const int echo1 = 9;
   // لو الحساس 2 لم يقرأ بدّل 4 و 5
const int trig2 = 5;
const int echo2 = 4;

const int redLED   = 6;
const int greenLED = 7;
const int buzzer1  = 8;
const int buzzer2  = A1;

// ===== Variables =====
unsigned long startTime = 0;
unsigned long carStart  = 0;
int violations = 0;
int state = 0;
int firstSensor = 0;
float carSpeed = 0;

// ===== Functions =====
float readDistance(int trig, int echo) {
  digitalWrite(trig, LOW);
  delayMicroseconds(2);
  digitalWrite(trig, HIGH);
  delayMicroseconds(10);
  digitalWrite(trig, LOW);

  // مهلة 25 مللي ثانية لقراءة أوضح وأكثر ثباتاً
  unsigned long duration = pulseIn(echo, HIGH, 25000);
  if (duration == 0) return -1;
  return (duration * 0.0343) / 2.0;
}

bool isHit(float d) {
  return (d > 0 && d < detectDistance);
}

void beep(int pin, int ms) {
  digitalWrite(pin, HIGH);
  delay(ms);
  digitalWrite(pin, LOW);
}

void beepBoth(int ms) {
  digitalWrite(buzzer1, HIGH);
  digitalWrite(buzzer2, HIGH);
  delay(ms);
  digitalWrite(buzzer1, LOW);
  digitalWrite(buzzer2, LOW);
}

void setLeds(bool red) {
  digitalWrite(redLED, red ? HIGH : LOW);
  digitalWrite(greenLED, red ? LOW : HIGH);
}

void showReady() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Radar Ready");
  lcd.setCursor(0, 1);
  lcd.print("Violations:");
  lcd.print(violations);
}

void showMeasuring() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Car detected");
  lcd.setCursor(0, 1);
  lcd.print("Measuring...");
}

void showSpeed() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Speed:");
  lcd.print(carSpeed, 1);
  lcd.print(" km/h");
  lcd.setCursor(0, 1);
  lcd.print("Violations:");
  lcd.print(violations);
}

// ===== Setup =====
void setup() {
  Serial.begin(9600);
  Wire.begin();

  pinMode(trig1, OUTPUT);
  pinMode(echo1, INPUT);
  pinMode(trig2, OUTPUT);
  pinMode(echo2, INPUT);

  pinMode(redLED, OUTPUT);
  pinMode(greenLED, OUTPUT);
  pinMode(buzzer1, OUTPUT);
  pinMode(buzzer2, OUTPUT);
  digitalWrite(buzzer1, LOW);
  digitalWrite(buzzer2, LOW);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("RADAR SYSTEM");
  lcd.setCursor(0, 1);
  lcd.print("Starting...");
  delay(1500);

  setLeds(false);
  showReady();
}

// ===== Loop =====
void loop() {
  if (state == 0) {
    float d1 = readDistance(trig1, echo1);
    delay(5);
    float d2 = readDistance(trig2, echo2);

    // طباعة القراءات للتأكد من عمل الحساسين
    Serial.print("D1: ");
    Serial.print(d1);
    Serial.print(" cm | D2: ");
    Serial.print(d2);
    Serial.println(" cm");

    if (isHit(d1)) {
      firstSensor = 1;
    } else if (isHit(d2)) {
      firstSensor = 2;
    } else {
      delay(30);
      return;
    }

    startTime = micros();
    carStart = millis();
    beep(firstSensor == 1 ? buzzer1 : buzzer2, beepTime);
    showMeasuring();
    state = 1;
  }

  else if (state == 1) {
    int secondSensor = (firstSensor == 1) ? 2 : 1;
    float d = (secondSensor == 1) ? readDistance(trig1, echo1)
                                  : readDistance(trig2, echo2);

    if (isHit(d)) {
      unsigned long dt = micros() - startTime;
      if (dt < 1000) dt = 1000;

      carSpeed = (sensorDistance / (dt / 1000000.0)) * 3.6;
      bool violation = carSpeed > speedLimit;

      if (violation) violations++;
      setLeds(violation);
      showSpeed();

      Serial.print("SPEED:");
      Serial.print(carSpeed, 1);
      Serial.print(" VIOLATIONS:");
      Serial.println(violations);
      if (violation) {
        beepBoth(violationBeep);
      } else {
        beep(secondSensor == 1 ? buzzer1 : buzzer2, beepTime);
      }

      delay(showTimeMs);
      state = 2;
    }
    else if (millis() - carStart > timeoutMs) {
      Serial.println("Timeout: reached sensor 1 only");
      showReady();
      state = 0;
    }
  }

  else if (state == 2) {
    float d1 = readDistance(trig1, echo1);
    delay(5);
    float d2 = readDistance(trig2, echo2);

    if (!isHit(d1) && !isHit(d2)) {
      setLeds(false);
      showReady();
      state = 0;
    }
  }
}