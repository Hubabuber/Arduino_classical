// Пин для кнопки джойстика
const int SW_PIN = 2;  

// Пины для осей X и Y
const int X_PIN = A0;  
const int Y_PIN = A1;  

void setup() {
  Serial.begin(9600);  
  pinMode(SW_PIN, INPUT_PULLUP);  // Включение встроенного подтягивающего резистора
}

void loop() {
  // Чтение аналоговых значений осей X и Y (0-1023)
  int xValue = analogRead(X_PIN);  
  int yValue = analogRead(Y_PIN);  

  // Чтение состояния кнопки (0 - нажата, 1 - не нажата)
  int swState = digitalRead(SW_PIN);  

  // Вывод значений в Serial Monitor
  Serial.print("X: ");
  Serial.print(xValue);
  Serial.print(" | Y: ");
  Serial.print(yValue);
  Serial.print(" | Button: ");
  Serial.println(swState == HIGH ? "Not Pressed" : "Pressed");

  delay(200);  // Небольшая задержка для удобства чтения
}