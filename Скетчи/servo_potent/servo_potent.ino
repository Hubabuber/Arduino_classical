#include <Servo.h>

Servo myservo;  // Создаем объект сервопривода
int potPin = A0; // Пин потенциометра
int servoPin = 9; // Пин сервопривода

void setup() {
  myservo.attach(servoPin); // Подключаем сервопривод
  Serial.begin(9600);       // Инициализируем Serial Monitor
  Serial.println("Potentiometer Value (0-1023) | Servo Angle (0-180°)");
}

void loop() {
  int potValue = analogRead(potPin);        // Чтение потенциометра (0-1023)
  int angle = map(potValue, 0, 1023, 0, 180); // Преобразование в угол
  
  myservo.write(angle); // Управление сервоприводом
  
  // Вывод данных в Serial Monitor
  Serial.print("Pot: ");
  Serial.print(potValue);
  Serial.print(" | Angle: ");
  Serial.println(angle);
  
  delay(100); // Задержка для стабильности (можно уменьшить)
}