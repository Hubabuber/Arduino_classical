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

// Функция для применения мёртвой зоны
int applyDeadzone(int value, int deadzoneLow = 412, int deadzoneHigh = 612, int center = 512) {
  if (value >= deadzoneLow && value <= deadzoneHigh) {
    return center;  // Возвращаем центр, если значение в мёртвой зоне
  }
  return value;  // Иначе возвращаем исходное значение
}

void setup() {
  Serial.begin(9600);
  
  // Настройка входов
  pinMode(JOY1_BTN, INPUT_PULLUP);
  pinMode(JOY2_BTN, INPUT_PULLUP);
  pinMode(BTN1, INPUT_PULLUP);
  pinMode(BTN2, INPUT_PULLUP);
  pinMode(BTN3, INPUT_PULLUP);
  
  // Инициализация NRF24
  radio.begin();
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_LOW);
  radio.stopListening();
  
  Serial.println("Transmitter started!");
}

void loop() {
  // Чтение данных с применением мёртвой зоны
  data.joy1X = applyDeadzone(analogRead(JOY1_X));
  data.joy1Y = applyDeadzone(analogRead(JOY1_Y));
  data.joy1Btn = !digitalRead(JOY1_BTN);
  
  data.joy2X = applyDeadzone(analogRead(JOY2_X));
  data.joy2Y = applyDeadzone(analogRead(JOY2_Y));
  data.joy2Btn = !digitalRead(JOY2_BTN);
  
  data.btn1 = !digitalRead(BTN1);
  data.btn2 = !digitalRead(BTN2);
  data.btn3 = !digitalRead(BTN3);
  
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
  
  delay(50);
}