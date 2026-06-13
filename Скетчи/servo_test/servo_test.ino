#include <Servo.h>

// Настройки сервопривода
const int SERVO_PIN = 6;  // Пин подключения сервопривода
const int MIN_ANGLE = 0;   // Минимальный угол
const int MAX_ANGLE = 180; // Максимальный угол
const int NEUTRAL = 90;    // Нейтральное положение
const int TEST_DELAY = 1500; // Задержка между движениями (мс)

Servo myServo;

void setup() {
  Serial.begin(9600);
  Serial.println("=== ТЕСТ СЕРВОПРИВОДА ===");
  
  myServo.attach(SERVO_PIN);
  delay(1000); // Даем время на инициализацию
  
  Serial.println("1. Переход в минимальный угол (" + String(MIN_ANGLE) + "°)");
  myServo.write(MIN_ANGLE);
  delay(TEST_DELAY);
  
  Serial.println("2. Переход в нейтральное положение (" + String(NEUTRAL) + "°)");
  myServo.write(NEUTRAL);
  delay(TEST_DELAY);
  
  Serial.println("3. Переход в максимальный угол (" + String(MAX_ANGLE) + "°)");
  myServo.write(MAX_ANGLE);
  delay(TEST_DELAY);
  
  Serial.println("4. Возврат в нейтральное положение");
  myServo.write(NEUTRAL);
  delay(TEST_DELAY);
  
  Serial.println("5. Плавное движение от минимума к максимуму");
  for(int angle = MIN_ANGLE; angle <= MAX_ANGLE; angle++) {
    myServo.write(angle);
    delay(15);
  }
  
  Serial.println("6. Плавное движение обратно");
  for(int angle = MAX_ANGLE; angle >= MIN_ANGLE; angle--) {
    myServo.write(angle);
    delay(15);
  }
  
  Serial.println("7. Тест завершен. Сервопривод в нейтральном положении.");
  myServo.write(NEUTRAL);
}

void loop() {
  // Пустой цикл, так как тест выполняется один раз при старте
}