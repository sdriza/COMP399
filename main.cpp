#include <Servo.h>
#include <IRremote.hpp>

// Motor Pinleri
#define ENA 5
#define ENB 6
#define IN1 7
#define IN2 8
#define IN3 9
#define IN4 10

#define LEFT_ENCODER 2
#define RIGHT_ENCODER 3

//Ultrasonik Sensör
#define TRIG_PIN A2
#define ECHO_PIN A3


#define SERVO_PIN 11
#define IR_PIN A1

Servo scanServo;

// Encoder sayaçları
volatile long leftCount = 0;
volatile long rightCount = 0;

long lastLeftCount = 0;
long lastRightCount = 0;
unsigned long lastSpeedTime = 0;

int motorSpeed = 150;

// IR kumanda tuş kodları
#define IR_FORWARD  0x18
#define IR_BACKWARD 0x52
#define IR_LEFT     0x08
#define IR_RIGHT    0x5A
#define IR_STOP     0x1C
#define IR_SCAN     0x45
#define IR_SPEED_UP 0x09
#define IR_SPEED_DOWN 0x07

void leftEncoderISR() {
  leftCount++;
}

void rightEncoderISR() {
  rightCount++;
}

// Motor Hızı
void setSpeed(int spd) {
  motorSpeed = constrain(spd, 0, 255);

  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
}

// Motor Hraketleri
void ileri() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  setSpeed(motorSpeed);
}

void geri() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  setSpeed(motorSpeed);
}

void sagaDon() {
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  setSpeed(motorSpeed);
}

void solaDon() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);

  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);

  setSpeed(motorSpeed);
}

void dur() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);

  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);

  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

//Mesafe Ölçümü
long mesafeOlc() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);

  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long sure = pulseIn(ECHO_PIN, HIGH, 30000);

  if (sure == 0) {
    return 999;
  }

  long mesafe = sure * 0.034 / 2;
  return mesafe;
}

//Çevre Kontrolü
int onKontrol() {
  scanServo.write(90);
  delay(300);
  return mesafeOlc();
}

int sagKontrol() {
  scanServo.write(30);
  delay(400);
  return mesafeOlc();
}

int solKontrol() {
  scanServo.write(150);
  delay(400);
  return mesafeOlc();
}

void cevreTara() {
  dur();

  int onMesafe = onKontrol();
  int sagMesafe = sagKontrol();
  int solMesafe = solKontrol();

  scanServo.write(90);

  Serial.println("----- CEVRE TARAMA -----");

  Serial.print("On mesafe: ");
  Serial.print(onMesafe);
  Serial.println(" cm");

  Serial.print("Sag mesafe: ");
  Serial.print(sagMesafe);
  Serial.println(" cm");

  Serial.print("Sol mesafe: ");
  Serial.print(solMesafe);
  Serial.println(" cm");

  Serial.println("------------------------");
}

// Hız Ölçümü
void hizOlc() {
  unsigned long now = millis();

  if (now - lastSpeedTime >= 1000) {
    long leftSpeed = leftCount - lastLeftCount;
    long rightSpeed = rightCount - lastRightCount;

    lastLeftCount = leftCount;
    lastRightCount = rightCount;
    lastSpeedTime = now;

    Serial.print("Sol hiz: ");
    Serial.print(leftSpeed);
    Serial.print(" pulse/s");

    Serial.print(" | Sag hiz: ");
    Serial.print(rightSpeed);
    Serial.println(" pulse/s");
  }
}

// IR KUMANDA KONTROLÜ
void irKontrol() {
  if (IrReceiver.decode()) {
    unsigned long kod = IrReceiver.decodedIRData.command;

    Serial.print("Gelen IR kod: ");
    Serial.println(kod, HEX);

    if (kod == IR_FORWARD) {
      int onMesafe = onKontrol();

      if (onMesafe > 25) {
        ileri();
        Serial.println("Komut: ileri");
      } else {
        dur();
        Serial.println("Engel algilandi. Ileri gidilmedi.");
      }
    }

    else if (kod == IR_BACKWARD) {
      geri();
      Serial.println("Komut: geri");
    }

    else if (kod == IR_LEFT) {
      solaDon();
      Serial.println("Komut: sola don");
    }

    else if (kod == IR_RIGHT) {
      sagaDon();
      Serial.println("Komut: saga don");
    }

    else if (kod == IR_STOP) {
      dur();
      Serial.println("Komut: dur");
    }

    else if (kod == IR_SCAN) {
      Serial.println("Komut: cevre tara");
      cevreTara();
    }

    else if (kod == IR_SPEED_UP) {
      motorSpeed += 25;
      motorSpeed = constrain(motorSpeed, 0, 255);
      setSpeed(motorSpeed);

      Serial.print("Hiz artirildi: ");
      Serial.println(motorSpeed);
    }

    else if (kod == IR_SPEED_DOWN) {
      motorSpeed -= 25;
      motorSpeed = constrain(motorSpeed, 0, 255);
      setSpeed(motorSpeed);

      Serial.print("Hiz azaltildi: ");
      Serial.println(motorSpeed);
    }

    IrReceiver.resume();
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);

  pinMode(LEFT_ENCODER, INPUT_PULLUP);
  pinMode(RIGHT_ENCODER, INPUT_PULLUP);

  attachInterrupt(digitalPinToInterrupt(LEFT_ENCODER), leftEncoderISR, RISING);
  attachInterrupt(digitalPinToInterrupt(RIGHT_ENCODER), rightEncoderISR, RISING);

  scanServo.attach(SERVO_PIN);
  scanServo.write(90);

  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);

  dur();

  Serial.println("Manuel kontrollu robot baslatildi.");
}

//Loop
void loop() {
  irKontrol();
  hizOlc();
}
