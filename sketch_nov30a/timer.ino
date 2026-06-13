const int buttonPin = 4;
const int fanPin = 7;

bool fanState = false;
bool lastState = LOW;
unsigned long lastTime = 0;

void setup() {
  pinMode(buttonPin, INPUT);
  pinMode(fanPin, OUTPUT);
  digitalWrite(fanPin, LOW);
}

void loop() {
  int reading = digitalRead(buttonPin);
  
  if (reading != lastState) {
    lastTime = millis();
  }
  
  if ((millis() - lastTime) > 50 && reading == HIGH) {
    fanState = !fanState;
    digitalWrite(fanPin, fanState);
  }
  
  lastState = reading;
}