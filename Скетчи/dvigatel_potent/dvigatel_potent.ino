#include <Servo.h>

Servo motor;

void setup() {
 pinMode(3, OUTPUT);
 digitalWrite(3, HIGH);
 motor.attach(2);

 Serial.begin(9600);
}

void loop() {
  int val = map(analogRead(0), 0, 1023, 800, 2300);
  Serial.println(val);

  motor.writeMicroseconds(val);
}
