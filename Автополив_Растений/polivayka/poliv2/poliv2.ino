#include <DHT.h>
#include <DHT_U.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

// Переменные для миллис
unsigned long previousMillis = 0;
const long interval = 100;

// Переменные для экрана
unsigned long lcd_timeout = 0;
bool screen_active = false;

// Переменные для кнопки
bool button_led_active = false;
unsigned long button_led_start = 0;
const long BUTTON_LED_DURATION = 500;

// Переменные для полива
unsigned long last_watering_time = 0;
unsigned long WATERING_INTERVAL = 12 * 60 * 60 * 1000; // 12 часов в миллисекундах
bool watering_in_progress = false;
unsigned long watering_start_time = 0;
unsigned long watering_duration = 0;

//Потенциометр
#define potent_pin 0
int val;

//Датчик влажности почвы
int soil_moisture_pin = A1;
int soil_moisture_value = 0;

//Датчик влажности воздуха и температуры DHT11
#define DHT11_PIN 2
DHT dht(DHT11_PIN, DHT11);
float temperature = 0;
float air_humidity = 0;

//Диод
int green_diod = 8;

//Кнопка
int buttonPin = 11;
int button_state = 0;
bool last_button_state = HIGH;
unsigned long last_debounce_time = 0;
unsigned long debounce_delay = 50;

int button_couth = 0;

//Помпа
int rele_pomp = 7;

//LCD дисплей
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Объявления функций полива
void checkWatering();
void startWatering();
void stopWatering();

void setup() {
  pinMode(green_diod, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(rele_pomp, OUTPUT);

  dht.begin();
  lcd.init();
  lcd.backlight(); // Включаем подсветку при старте
  Serial.begin(9600);
}

void loop() {
  unsigned long currentMillis = millis();

  // ОБРАБОТКА КНОПКИ БЕЗ DELAY
  int reading = digitalRead(buttonPin);
  if (reading != last_button_state) {
    last_debounce_time = currentMillis;
  }

  //val = analogRead(potent_pin);
  //val = map(val, 0, 1023, 0, 24);


  if ((currentMillis - last_debounce_time) > debounce_delay) {
    if (reading != button_state) {
      button_state = reading;
      if (button_state == LOW) {
        button_couth++;
        Serial.print("Кнопка нажата! счёт: ");
        Serial.println(button_couth);
        
        // ВКЛЮЧАЕМ индикацию БЕЗ блокировки
        button_led_active = true;
        button_led_start = currentMillis;
        digitalWrite(green_diod, HIGH);
        
        // Сбрасываем таймаут экрана
        lcd_timeout = currentMillis + 10000;
        screen_active = true;
      }
    }
  }
  last_button_state = reading;

  // ВЫКЛЮЧАЕМ индикацию кнопки через 500мс БЕЗ DELAY
  if (button_led_active && (currentMillis - button_led_start >= BUTTON_LED_DURATION)) {
    button_led_active = false;
    digitalWrite(green_diod, LOW);
  }

  // ПРОВЕРКА ТАЙМАУТА ЭКРАНА
  if (screen_active && currentMillis > lcd_timeout) {
    lcd.noBacklight();
    lcd.noDisplay();
    screen_active = false;
    button_couth = 0;
    Serial.println("Экран выключен по таймауту");
  }

  // ОСНОВНОЙ КОД каждые 100ms
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    // Чтение датчиков
    soil_moisture_value = analogRead(soil_moisture_pin);
    soil_moisture_value = map(soil_moisture_value, 0, 1023, 0, 10);
    
    air_humidity = dht.readHumidity();
    temperature = dht.readTemperature();

    // ПРОВЕРКА И ВЫПОЛНЕНИЕ ПОЛИВА

    // Исправленная секция полива

    // Если полив не идет И прошло достаточно времени с последнего полива
    if (!watering_in_progress && (currentMillis - last_watering_time >= WATERING_INTERVAL)) {
    
    // Определяем время полива
    if (soil_moisture_value <= 3) {
        watering_duration = 5000;    // 5 секунд
    } else if (soil_moisture_value <= 7) {
        watering_duration = 10000;   // 10 секунд  
    } else {
        watering_duration = 15000;   // 15 секунд
    }
    
    // Начинаем полив
    watering_in_progress = true;
    watering_start_time = currentMillis;
    digitalWrite(rele_pomp, LOW); // Помпа ВКЛЮЧЕНА
    Serial.println("Полив начат!");
    }

    // Если полив идет, проверяем нужно ли закончить
    if (watering_in_progress && (currentMillis - watering_start_time >= watering_duration)) {
    // Заканчиваем полив
    watering_in_progress = false;
    last_watering_time = currentMillis; // Сбрасываем таймер
    digitalWrite(rele_pomp, HIGH); // Помпа ВЫКЛЮЧЕНА
    Serial.println("Полив завершен!");
    }

    // Добавляем отладочную информацию
    Serial.print("Влажность почвы: ");
    Serial.print(soil_moisture_value);
    Serial.print(" | Длительность полива: ");
    Serial.print(watering_duration);
    Serial.println(" мс");


    // Индикация статуса влажности (не конфликтует с индикацией кнопки и полива)
    if (!button_led_active && !watering_in_progress) {
      digitalWrite(green_diod, soil_moisture_value <= 5 ? HIGH : LOW);
    }

    // ОБНОВЛЕНИЕ ЭКРАНА
    if (screen_active) {
      switch (button_couth) {
        case 1:
          lcd.backlight();
          lcd.display();
          lcd.setCursor(0, 0);
          lcd.print("Hum:");
          lcd.print(soil_moisture_value);
          lcd.print("       ");
          
          lcd.setCursor(0, 1);
          lcd.print("Temp:");
          lcd.print(temperature);
          lcd.print("    ");
          break;

        case 2:
          lcd.backlight();
          lcd.display();
          val = analogRead(potent_pin);
          val = map(val, 0, 1023, 0, 24);

          lcd.setCursor(0, 0);
          lcd.print("AirH:");
          lcd.print(air_humidity);
          lcd.print("    ");
          
          lcd.setCursor(0, 1);
          lcd.print("Pot:");
          lcd.print(val);
          lcd.print("    ");
          break;

        case 3:
          lcd.noBacklight();
          lcd.noDisplay();
          screen_active = false;
          button_couth = 0;
          break;
      }
    }
  }
}