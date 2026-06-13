#include <DHT.h>
#include <DHT_U.h>
#include <LiquidCrystal_I2C.h>
#include <Wire.h>

//Переменная для задержки (оперируется в конце)
int delay1 = 100;
//Потенциометр
#define potent_pin 0
int val;

//Датчик влажности почвы
int soil_moisture_pin = A1;
int soil_moisture_value = 0;

//Датчик влажности воздуха и температуры DHT11 0-50*C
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
unsigned long debounce_delay = 50; // задержка антидребезга

int button_couth = 0; //счётчик нажатий

//Помпа
int rele_pomp = 7;

//LCD дисплей
unsigned long lcd_timeout = 0; // таймер для автоматического выключения дисплея
LiquidCrystal_I2C lcd(0x27, 16, 2); //экран 0x3F или 0x27

//=== СИСТЕМА ВРЕМЕНИ И ПОЛИВА ===
// Настройки полива
const unsigned long WATERING_INTERVAL = 12 * 60 * 60 * 1000UL; // 12 часов в миллисекундах
const unsigned long WATERING_DURATION = 15000; // 15 секунд полива
unsigned long previousWateringTime = 0;
unsigned long currentGlobalTime = 0;
bool wateringInProgress = false;
unsigned long wateringStartTime = 0;

// Структура для хранения времени
struct Time {
  int hours;
  int minutes;
  int seconds;
};

Time currentTimeStruct = {0, 0, 0};
bool autoWateringEnabled = true; // Флаг автоматического полива
//=== КОНЕЦ СИСТЕМЫ ВРЕМЕНИ ===

void setup() {
  //Настройка Пинов
  pinMode(green_diod, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP);
  pinMode(rele_pomp, OUTPUT);
  digitalWrite(rele_pomp, HIGH); // Помпа выключена

  //Инициализация DTH11
  dht.begin();

  //Инициализация LCD
  lcd.init();
  //Частота обновлений
  Serial.begin(9600);
  
  Serial.println("Система автополива запущена");
  Serial.println("Режим: полив каждые 12 часов + датчик влажности");
}

void loop() {
  currentGlobalTime = millis();
  updateTime();
  
  // Проверяем расписание полива
  if (autoWateringEnabled && !wateringInProgress) {
    checkWateringSchedule();
  }
  
  // Управление поливом
  if (wateringInProgress) {
    handleWatering();
  }

  //Читаем состояние датчика влажности почвы
  soil_moisture_value = analogRead(soil_moisture_pin);
  soil_moisture_value = map(soil_moisture_value, 0, 1023, 0, 10);
  Serial.print("Влажность почвы (0-10): ");
  Serial.println(soil_moisture_value);

  //Читаем датчик DTH11 - влажность и температура воздуха 0-50*С
  air_humidity = dht.readHumidity();
  Serial.print("Влажность воздуха: ");
  Serial.println(air_humidity);
  temperature = dht.readTemperature();
  Serial.print("Температура: ");
  Serial.println(temperature);

  // Управление помпой на основе датчика влажности (только если нет полива по расписанию)
  if (!wateringInProgress) {
    if (soil_moisture_value <= 5) {
      digitalWrite(rele_pomp, HIGH);  // Помпа выключена
      digitalWrite(green_diod, HIGH); // Индикатор "влажно"
    } else {
      digitalWrite(rele_pomp, HIGH);  // Помпа выключена (защита от перелива)
      digitalWrite(green_diod, LOW);  // Индикатор "сухо"
    }
  }

  //Обработка кнопки с антидребезгом
  int reading = digitalRead(buttonPin);
  if (reading != last_button_state) {
    last_debounce_time = millis(); // сброс времени
  }

  if ((millis() - last_debounce_time) > debounce_delay) {
    if (reading != button_state) {
      button_state = reading;
      if (button_state == LOW) {
        button_couth++;
        Serial.print("Кнопка нажата! счёт: ");
        Serial.println(button_couth);
        digitalWrite(green_diod, HIGH);
        delay(500); // задержка для индикации
        digitalWrite(green_diod, LOW);
      }
    }
  }
  
  last_button_state = reading;

  // Переход экрана по нажатию кнопки
  switch (button_couth) {
    case 1:
      Serial.println("Информационный экран - включен");
      lcd.display();
      lcd.backlight();
      lcd.setCursor(0, 0);
      lcd.print("                ");
      lcd.setCursor(0, 1);
      lcd.print("                ");

      lcd.setCursor(0, 0);
      lcd.print("H:");
      lcd.print(soil_moisture_value);
      lcd.print(" T:");
      lcd.print(temperature, 1);
      lcd.setCursor(0, 1);
      lcd.print("Time:");
      lcd.print(formatTime(currentTimeStruct.hours));
      lcd.print(":");
      lcd.print(formatTime(currentTimeStruct.minutes));

      lcd_timeout = millis() + 10000; // Дисплей выключится через 10 секунд
      break;
    case 2:
      Serial.println("Экран настроек - включен");
      lcd.display();
      lcd.backlight();
      lcd.setCursor(0, 0);
      lcd.print("                ");
      lcd.setCursor(0, 1);
      lcd.print("                ");

      val = analogRead(potent_pin);
      val = map(val, 0, 1023, 0, 10);

      lcd.setCursor(0, 0);
      lcd.print("AirH:");
      lcd.print(air_humidity, 1);
      lcd.print("%");
      lcd.setCursor(0, 1);
      if (wateringInProgress) {
        unsigned long remaining = (WATERING_DURATION - (currentGlobalTime - wateringStartTime)) / 1000;
        lcd.print("Watering:");
        lcd.print(remaining);
        lcd.print("s");
      } else {
        lcd.print("Next:");
        Time nextTime = calculateTimeFromMillis(previousWateringTime + WATERING_INTERVAL);
        lcd.print(formatTime(nextTime.hours));
        lcd.print(":");
        lcd.print(formatTime(nextTime.minutes));
      }
      lcd_timeout = millis() + 10000;
      break;
    case 3:
      Serial.println("Экран управления - включен");
      lcd.display();
      lcd.backlight();
      lcd.setCursor(0, 0);
      lcd.print("                ");
      lcd.setCursor(0, 1);
      lcd.print("                ");

      lcd.setCursor(0, 0);
      lcd.print("Auto Watering:");
      lcd.print(autoWateringEnabled ? "ON " : "OFF");
      lcd.setCursor(0, 1);
      lcd.print("By: HubaBub");
      
      lcd_timeout = millis() + 10000;
      break;
    case 4:
      // Переключение режима автополива
      autoWateringEnabled = !autoWateringEnabled;
      Serial.print("Автополив: ");
      Serial.println(autoWateringEnabled ? "ВКЛ" : "ВЫКЛ");
      button_couth = 2; // Возврат к предыдущему экрану
      break;
    case 5:
      Serial.println("Деактивирую экран");
      lcd.noDisplay();
      lcd.noBacklight();
      lcd.setCursor(0, 0);
      lcd.print("                ");
      lcd.setCursor(0, 1);
      lcd.print("                ");
      button_couth = 0;
      break;
    default:
      lcd.noDisplay();
      lcd.noBacklight();
      break;
  }
  
  delay(delay1);
}

//=== ФУНКЦИИ СИСТЕМЫ ВРЕМЕНИ ===

void updateTime() {
  // Обновляем время на основе millis()
  unsigned long totalSeconds = currentGlobalTime / 1000;
  currentTimeStruct.hours = (totalSeconds / 3600) % 24;
  currentTimeStruct.minutes = (totalSeconds / 60) % 60;
  currentTimeStruct.seconds = totalSeconds % 60;
}

void checkWateringSchedule() {
  // Проверяем, прошло ли 12 часов с последнего полива
  if (currentGlobalTime - previousWateringTime >= WATERING_INTERVAL) {
    // Дополнительная проверка по датчику влажности
    if (soil_moisture_value <= 7) { // Если почва не слишком влажная
      startWatering();
    } else {
      Serial.println("Пропуск полива: почва достаточно влажная");
      previousWateringTime = currentGlobalTime; // Сброс таймера
    }
  }
}

void startWatering() {
  wateringInProgress = true;
  wateringStartTime = currentGlobalTime;
  previousWateringTime = currentGlobalTime;
  
  Serial.println("🚰 Начало полива по расписанию!");
  digitalWrite(rele_pomp, LOW); // Включить помпу
  digitalWrite(green_diod, HIGH); // Индикатор полива
}

void handleWatering() {
  if (currentGlobalTime - wateringStartTime >= WATERING_DURATION) {
    // Завершаем полив
    digitalWrite(rele_pomp, HIGH); // Выключить помпу
    digitalWrite(green_diod, LOW); // Выключить индикатор
    wateringInProgress = false;
    
    Serial.println("✅ Полив завершен");
    
    // Рассчитываем время следующего полива
    unsigned long nextWatering = previousWateringTime + WATERING_INTERVAL;
    Time nextTime = calculateTimeFromMillis(nextWatering);
    
    Serial.print("⏰ Следующий полив в: ");
    Serial.print(formatTime(nextTime.hours));
    Serial.print(":");
    Serial.println(formatTime(nextTime.minutes));
  }
}

Time calculateTimeFromMillis(unsigned long millisTime) {
  Time t;
  unsigned long totalSeconds = millisTime / 1000;
  t.hours = (totalSeconds / 3600) % 24;
  t.minutes = (totalSeconds / 60) % 60;
  t.seconds = totalSeconds % 60;
  return t;
}

String formatTime(int value) {
  if (value < 10) {
    return "0" + String(value);
  }
  return String(value);
}