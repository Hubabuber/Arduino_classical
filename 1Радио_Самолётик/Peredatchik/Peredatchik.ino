#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

// Пины джойстиков и кнопок
#define JOY1_X A0
#define JOY1_Y A1
#define JOY1_BTN 7

#define JOY2_X A5
#define JOY2_Y A6
#define JOY2_BTN 6

#define BTN1 5
#define BTN2 4
#define BTN3 3

// Настройка NRF24
RF24 radio(9, 10);  // CE=9, CSN=10
const byte address[6] = "00001";

// Структура для передачи данных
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

DataPacket data;

// Фильтр скользящего среднего
const int numReadings = 5;  // Количество усредняемых значений
int joy1XReadings[numReadings], joy1YReadings[numReadings];
int joy2XReadings[numReadings], joy2YReadings[numReadings];
int joy1XIndex = 0, joy1YIndex = 0;
int joy2XIndex = 0, joy2YIndex = 0;
int joy1XTotal = 0, joy1YTotal = 0;
int joy2XTotal = 0, joy2YTotal = 0;

// Калибровка (подставьте свои значения)
const int joy1CenterX = 512;
const int joy1CenterY = 512;
const int joy2CenterX = 512;
const int joy2CenterY = 512;

// Настройка мертвой зоны (чем больше, тем шире зона "покоя")
const int deadzoneSize = 50;

// Антидребезг для кнопок
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;

// Функция для калибровки и мертвой зоны
int calibrateAndDeadzone(int value, int center, int deadzone) {
  int calibrated = value - center;
  if (abs(calibrated) < deadzone) {
    return 0;  // В мертвой зоне - возвращаем 0
  }
  return calibrated;
}

// Функция для фильтрации (скользящее среднее)
int smoothReading(int* readings, int& total, int& index, int newValue) {
  total = total - readings[index] + newValue;
  readings[index] = newValue;
  index = (index + 1) % numReadings;
  return total / numReadings;
}

void setup() {
  Serial.begin(9600);
  
  // Настройка входов
  pinMode(JOY1_BTN, INPUT_PULLUP);
  pinMode(JOY2_BTN, INPUT_PULLUP);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);
  
  // Инициализация фильтра
  for (int i = 0; i < numReadings; i++) {
    joy1XReadings[i] = analogRead(JOY1_X);
    joy1YReadings[i] = analogRead(JOY1_Y);
    joy2XReadings[i] = analogRead(JOY2_X);
    joy2YReadings[i] = analogRead(JOY2_Y);
    joy1XTotal += joy1XReadings[i];
    joy1YTotal += joy1YReadings[i];
    joy2XTotal += joy2XReadings[i];
    joy2YTotal += joy2YReadings[i];
  }
  
  // Инициализация NRF24
  radio.begin();
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_LOW);
  radio.stopListening();
  
  Serial.println("Transmitter started!");
}

void loop() {
  // Чтение и фильтрация джойстиков
  int rawJoy1X = analogRead(JOY1_X);
  int rawJoy1Y = analogRead(JOY1_Y);
  int rawJoy2X = analogRead(JOY2_X);
  int rawJoy2Y = analogRead(JOY2_Y);
  
  data.joy1X = smoothReading(joy1XReadings, joy1XTotal, joy1XIndex, rawJoy1X);
  data.joy1Y = smoothReading(joy1YReadings, joy1YTotal, joy1YIndex, rawJoy1Y);
  data.joy2X = smoothReading(joy2XReadings, joy2XTotal, joy2XIndex, rawJoy2X);
  data.joy2Y = smoothReading(joy2YReadings, joy2YTotal, joy2YIndex, rawJoy2Y);
  
  // Применение калибровки и мертвой зоны
  data.joy1X = calibrateAndDeadzone(data.joy1X, joy1CenterX, deadzoneSize);
  data.joy1Y = calibrateAndDeadzone(data.joy1Y, joy1CenterY, deadzoneSize);
  data.joy2X = calibrateAndDeadzone(data.joy2X, joy2CenterX, deadzoneSize);
  data.joy2Y = calibrateAndDeadzone(data.joy2Y, joy2CenterY, deadzoneSize);
  
  // Чтение кнопок с антидребезгом
  if (millis() - lastDebounceTime > debounceDelay) {
    data.joy1Btn = !digitalRead(JOY1_BTN);
    data.joy2Btn = !digitalRead(JOY2_BTN);
    data.btn1 = !digitalRead(BTN1);
    data.btn2 = !digitalRead(BTN2);
    data.btn3 = !digitalRead(BTN3);
    lastDebounceTime = millis();
  }
  
  // Отправка данных
  radio.write(&data, sizeof(data));
  
  // Вывод в Serial (для отладки)
  Serial.print("J1: ");
  Serial.print(data.joy1X); Serial.print(",");
  Serial.print(data.joy1Y); Serial.print(",");
  Serial.print(data.joy1Btn);
  
  Serial.print(" | J2: ");
  Serial.print(data.joy2X); Serial.print(",");
  Serial.print(data.joy2Y); Serial.print(",");
  Serial.print(data.joy2Btn);
  
  Serial.print(" | BTNs: ");
  Serial.print(data.btn1); Serial.print(",");
  Serial.print(data.btn2); Serial.print(",");
  Serial.println(data.btn3);
  
  delay(20);  // Уменьшенная задержка для более плавного управления (50)
}