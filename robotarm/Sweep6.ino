#include <Servo.h>

#define PIN_BUZZER 4
#define MIN1 5   // left and right
#define MAX1 175
#define MIN2 45  // up and down
#define MAX2 120
#define MIN3 65  // forward and back
#define MAX3 140
#define MIN4 90  // open and close
#define MAX4 125

Servo serv1;  // left and right   5 to 175
Servo serv2;  // up and down     45 to 120
Servo serv3;  // forward and back 65 to 140
Servo serv4;  // open and close  90 to 125
Servo serv5;  // ultrasonic sensor

int pos1 = 90;
int pos2 = MIN2;
int pos3 = MIN3;
int pos4 = MIN4;

void moveServo(Servo& s, int& current, int target) {
  int step = (target >= current) ? 1 : -1;
  for (; current != target; current += step) {
    s.write(current);
    delay(15);
  }
  s.write(target);
}

void setup() {
  pinMode(PIN_BUZZER, OUTPUT);
  serv1.attach(A0);  // attaches servo 1 on pin A0
  serv2.attach(A1);
  serv3.attach(A2);
  serv4.attach(A3);
  serv5.attach(9);
  serv1.write(pos1);
  serv2.write(pos2);
  serv3.write(pos3);
  serv4.write(pos4);
  serv5.write(90);
  digitalWrite(PIN_BUZZER, HIGH);
  delay(100);
  digitalWrite(PIN_BUZZER, LOW);
  delay(100);
  digitalWrite(PIN_BUZZER, HIGH);
  delay(100);
  digitalWrite(PIN_BUZZER, LOW);
}

void loop() {
  moveServo(serv1, pos1, MAX1); // turn left
  moveServo(serv1, pos1, MIN1); // all the way back to right
  moveServo(serv1, pos1, 90);   // back to center

  moveServo(serv2, pos2, MAX2); // up
  moveServo(serv2, pos2, MIN2); // down
  moveServo(serv3, pos3, MAX3); // forward
  moveServo(serv3, pos3, MIN3); // back
  moveServo(serv4, pos4, MAX4); // close
  moveServo(serv4, pos4, MIN4); // open

  // center sequence
  moveServo(serv2, pos2, MAX2);
  moveServo(serv3, pos3, MAX3);
  moveServo(serv4, pos4, MAX4);
  moveServo(serv2, pos2, MIN2);
  moveServo(serv3, pos3, MIN3);
  moveServo(serv4, pos4, MIN4);

  // left sequence
  moveServo(serv1, pos1, MAX1);
  moveServo(serv2, pos2, MAX2);
  moveServo(serv3, pos3, MAX3);
  moveServo(serv4, pos4, MAX4);
  moveServo(serv3, pos3, MIN3);
  moveServo(serv2, pos2, MIN2);
  moveServo(serv4, pos4, MIN4);

  // right sequence
  moveServo(serv1, pos1, MIN1);
  moveServo(serv2, pos2, MAX2);
  moveServo(serv3, pos3, MAX3);
  moveServo(serv4, pos4, MAX4);
  moveServo(serv3, pos3, MIN3);
  moveServo(serv2, pos2, MIN2);
  moveServo(serv4, pos4, MIN4);

  moveServo(serv1, pos1, 90);
  delay(1000);
  digitalWrite(PIN_BUZZER, HIGH);
  delay(100);
  digitalWrite(PIN_BUZZER, LOW);
}
