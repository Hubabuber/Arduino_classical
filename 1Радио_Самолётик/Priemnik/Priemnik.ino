#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Servo.h>

// Настройка NRF24
RF24 radio(9, 10); // CE, CSN
const byte address[6] = "00001";

// Пины подключения компонентов
const int MOTOR_PIN = 7;     // Двигатель (ESC)
const int SERVO1_PIN = 6;    // Сервопривод 1
const int SERVO2_PIN = 5;    // Сервопривод 2
const int SERVO3_PIN = 4;    // Сервопривод 3
const int SERVO4_PIN = 3;    // Сервопривод 4
const int LED_PIN = 8;       // Подсветка

// Создание объектов
Servo motor;
Servo servo1;
Servo servo2;
Servo servo3;
Servo servo4;

// Параметры плавности
const float SMOOTHING_FACTOR = 0.1; // Коэффициент плавности (0.01-0.3)
const int SERVO_UPDATE_DELAY = 20;   // Задержка между обновлениями (мс)
const float MOTOR_SMOOTHING = 0.05;  // Коэффициент плавности для двигателя

// Текущие и целевые положения
float currentServo1Pos = 90;
float currentServo2Pos = 90;
float currentServo3Pos = 90;
float currentServo4Pos = 90;
int targetServo1Pos = 90;
int targetServo2Pos = 90;
int targetServo3Pos = 90;
int targetServo4Pos = 90;

// Состояния системы
bool engineEnabled = false;
bool lightState = false;
bool lastJoy1BtnState = false;
bool lastJoy2BtnState = false;
const int BASE_ANGLE = 90;   // Центральное положение
const int MAX_ANGLE = 45;    // Максимальное отклонение

// Управление двигателем
float currentMotorSpeed = 800;    // Текущая скорость
float targetMotorSpeed = 800;     // Целевая скорость
const int MOTOR_MIN = 800;        // Минимальный сигнал (выключен)
const int MOTOR_MAX = 2300;       // Максимальный сигнал
const int MOTOR_IDLE = 800;       // Холостой ход

// Структура данных
struct DataPacket {
  int joy1X;
  int joy1Y;
  bool joy1Btn;
  int joy2X;
  int joy2Y;
  bool joy2Btn;
  bool btn1;
  bool btn2;
  bool btn3;
};

DataPacket receivedData;

void setup() {
  Serial.begin(9600);
  
  // Инициализация сервоприводов
  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);
  servo3.attach(SERVO3_PIN);
  servo4.attach(SERVO4_PIN);
  
  // Установка в начальное положение
  servo1.write(BASE_ANGLE);
  servo2.write(BASE_ANGLE);
  servo3.write(BASE_ANGLE);
  servo4.write(BASE_ANGLE);
  
  // Инициализация двигателя
  motor.attach(MOTOR_PIN);
  motor.writeMicroseconds(MOTOR_IDLE);
  delay(2000); // Ожидание инициализации ESC
  
  // Настройка подсветки
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
  
  // Настройка радиомодуля
  radio.begin();
  radio.openReadingPipe(0, address);
  radio.setPALevel(RF24_PA_LOW);
  radio.startListening();
  
  Serial.println("Система готова к работе!");
}

void loop() {
  static unsigned long lastServoUpdate = 0;
  static unsigned long lastPrintTime = 0;
  
  if (radio.available()) {
    radio.read(&receivedData, sizeof(receivedData));
    
    // Активация/деактивация двигателя кнопкой joy1Btn
    if (receivedData.joy1Btn && !lastJoy1BtnState) {
      engineEnabled = !engineEnabled;
      Serial.print("Двигатель: ");
      Serial.println(engineEnabled ? "АКТИВИРОВАН" : "ОСТАНОВКА...");
    }
    lastJoy1BtnState = receivedData.joy1Btn;
    
    // Установка целевой скорости двигателя
    if (engineEnabled) {
      targetMotorSpeed = map(receivedData.joy1Y, 0, 1023, MOTOR_MIN, MOTOR_MAX);
    } else {
      // Плавное снижение скорости при выключении
      targetMotorSpeed = MOTOR_IDLE;
    }
    
    // Расчет целевых положений сервоприводов
    targetServo1Pos = constrain(
      map(receivedData.joy1X, 0, 1023, BASE_ANGLE - MAX_ANGLE, BASE_ANGLE + MAX_ANGLE),
      BASE_ANGLE - MAX_ANGLE,
      BASE_ANGLE + MAX_ANGLE
    );
    targetServo2Pos = 180 - targetServo1Pos;
    
    targetServo3Pos = constrain(
      map(receivedData.joy2X, 0, 1023, BASE_ANGLE - MAX_ANGLE, BASE_ANGLE + MAX_ANGLE),
      BASE_ANGLE - MAX_ANGLE,
      BASE_ANGLE + MAX_ANGLE
    );
    targetServo4Pos = constrain(
      map(receivedData.joy2Y, 0, 1023, BASE_ANGLE - MAX_ANGLE, BASE_ANGLE + MAX_ANGLE),
      BASE_ANGLE - MAX_ANGLE,
      BASE_ANGLE + MAX_ANGLE
    );
    
    // Управление подсветкой
    if (receivedData.joy2Btn && !lastJoy2BtnState) {
      lightState = !lightState;
      digitalWrite(LED_PIN, lightState ? HIGH : LOW);
      Serial.print("Подсветка: ");
      Serial.println(lightState ? "ВКЛ" : "ВЫКЛ");
    }
    lastJoy2BtnState = receivedData.joy2Btn;
  }
  
  // Плавное изменение скорости двигателя
  currentMotorSpeed += (targetMotorSpeed - currentMotorSpeed) * MOTOR_SMOOTHING;
  motor.writeMicroseconds(round(currentMotorSpeed));
  
  // Плавное обновление сервоприводов
  if (millis() - lastServoUpdate >= SERVO_UPDATE_DELAY) {
    currentServo1Pos += (targetServo1Pos - currentServo1Pos) * SMOOTHING_FACTOR;
    currentServo2Pos += (targetServo2Pos - currentServo2Pos) * SMOOTHING_FACTOR;
    currentServo3Pos += (targetServo3Pos - currentServo3Pos) * SMOOTHING_FACTOR;
    currentServo4Pos += (targetServo4Pos - currentServo4Pos) * SMOOTHING_FACTOR;
    
    servo1.write(round(currentServo1Pos));
    servo2.write(round(currentServo2Pos));
    servo3.write(round(currentServo3Pos));
    servo4.write(round(currentServo4Pos));
    
    lastServoUpdate = millis();
  }
  
  // Отладочный вывод
  if (millis() - lastPrintTime >= 200) {
    Serial.print("Двигатель: ");
    Serial.print(round(currentMotorSpeed));
    Serial.print(" | Сервоприводы: ");
    Serial.print(round(currentServo1Pos));
    Serial.print("/");
    Serial.print(round(currentServo2Pos));
    Serial.print(" | ");
    Serial.print(round(currentServo3Pos));
    Serial.print("/");
    Serial.println(round(currentServo4Pos));
    
    lastPrintTime = millis();
  }
}