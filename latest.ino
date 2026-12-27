// Setup with 10 keys as defined in the root folder and used with BitBlue on iOS
//
// Matrix for control - mode1
//
// key index text     M1[] M2[] SPD    matrix unusual because of color led direction:
//  F    0   forward  HIGH LOW  255    green  green
//  B    1   backward LOW  HIGH 255    orange orange
//  L    2   left     HIGH HIGH 255
//  R    3   right    LOW  LOW  255
//  T    4   triangle
//  C    5   circle
//  X    6   stop
//  Q    7   square
//  M    8   menu
//  S    9   start

#include <avr/pgmspace.h>
#include <avr/wdt.h>  // for reset / reboot
#include <NewPing.h>
#include <Servo.h>
#include <Wire.h>
#include <hd44780.h>
#include <hd44780ioClass/hd44780_I2Cexp.h> // include i/o class header

#define PIN_BUZZER     4
#define PIN_TRIGGER    7
#define PIN_ECHO       8
#define PIN_SERVO      9
#define PIN_E1        10 // enable - with PWM
#define PIN_M1        12
#define PIN_E2        11 // PWM
#define PIN_M2        13
#define MAX_DISTANCE  50 // cm for the ultrasonic sensor
#define RELAX_SONAR  200 // ms to check for obstacles
#define MIN_SONAR_MS  50 // fastest ping interval when close to an obstacle
#define MIN1           5 // left and right
#define MAX1         175
#define MIN2          45 // up and down
#define MAX2         120
#define MIN3          65 // forward and back
#define MAX3         140
#define MIN4          90 // open and close
#define MAX4         125

const char keyindex[] = "FBLRTCXQMS_";
const uint8_t motor1[] = {1, 0, 1, 0};
const uint8_t motor2[] = {0, 1, 1, 0};

// Store labels in flash (PROGMEM) to save SRAM on Arduino Leonardo (2.5 KB RAM)
const char lbl_fwd[]    PROGMEM = "forward";
const char lbl_bwd[]    PROGMEM = "backward";
const char lbl_left[]   PROGMEM = "left";
const char lbl_right[]  PROGMEM = "right";
const char lbl_tri[]    PROGMEM = "triangle";
const char lbl_cir[]    PROGMEM = "circle";
const char lbl_stop[]   PROGMEM = "stop";
const char lbl_sq[]     PROGMEM = "square";
const char lbl_start[]  PROGMEM = "start";
const char lbl_inv[]    PROGMEM = "invalid";
const char lbl_turbo[]  PROGMEM = "Turbo";
const char lbl_fast[]   PROGMEM = "Faster ";
const char lbl_slow[]   PROGMEM = "Slower ";
const char lbl_up[]     PROGMEM = "up";
const char lbl_open[]   PROGMEM = "open";
const char lbl_down[]   PROGMEM = "down";
const char lbl_close[]  PROGMEM = "close";
const char lbl_mode1[]  PROGMEM = "Drive Mode";
const char lbl_mode2[]  PROGMEM = "Robot arm";
const char lbl_mode3[]  PROGMEM = "Ultrasonic";
const char lbl_mode4[]  PROGMEM = "Autonomous";

const char* const text1[] PROGMEM = {
  lbl_fwd, lbl_bwd, lbl_left, lbl_right, lbl_turbo,
  lbl_fast, lbl_stop, lbl_slow, lbl_mode1, lbl_start, lbl_inv
};
const char* const text2[] PROGMEM = {
  lbl_fwd, lbl_bwd, lbl_left, lbl_right, lbl_up,
  lbl_open, lbl_down, lbl_close, lbl_mode2, lbl_start, lbl_inv
};
const char* const text3[] PROGMEM = {
  lbl_fwd, lbl_bwd, lbl_left, lbl_right, lbl_tri,
  lbl_cir, lbl_stop, lbl_sq, lbl_mode3, lbl_start, lbl_inv
};
const char* const text4[] PROGMEM = {
  lbl_fwd, lbl_bwd, lbl_left, lbl_right, lbl_tri,
  lbl_cir, lbl_stop, lbl_sq, lbl_mode4, lbl_start, lbl_inv
};
const char* const mode_names[] PROGMEM = {
  lbl_mode1, lbl_mode2, lbl_mode3, lbl_mode4
};

char BTinput = '0';  // char input via bluetooth
int  BTkey   =  0;   // converted to numerical value
int  spd = 0;        // speed of the robot
int  mode = 1;
char message[13] = "stop";
int pos1 = 90;       // variable to store the servo position
int pos2 = MIN2;
int pos3 = MIN3;
int pos4 = MIN4;
int pos5 = 90;
bool enable_ultrasonic = false;
bool servos_attached = false;

unsigned long timer_sonar = 0;
unsigned long sonar_interval = RELAX_SONAR;
int DistanceCm = MAX_DISTANCE;

hd44780_I2Cexp lcd;
Servo serv1;    // left and right    5 to 175
Servo serv2;    // up and down       45 to 120
Servo serv3;    // forward and back  65 to 140
Servo serv4;    // open and close    90 to 125
Servo serv5;    // ultrasonic sensor 10 to 170
NewPing sonar(PIN_TRIGGER, PIN_ECHO, MAX_DISTANCE);

void loadModeLabel(int m, int key, char* buf, size_t len) {
  const char* const* table = text1;
  if (m == 2) table = text2;
  else if (m == 3) table = text3;
  else if (m == 4) table = text4;

  const char* ptr = (const char*)pgm_read_ptr(&table[key]);
  strncpy_P(buf, ptr, len - 1);
  buf[len - 1] = '\0';
}

void beep(int beeps) {
  for (int i = 0; i < beeps; i++) {
    digitalWrite(PIN_BUZZER, HIGH);
    lcd.noBacklight();
    delay(20);
    digitalWrite(PIN_BUZZER, LOW);
    lcd.backlight();
    delay(80);
  }
}

void distance() {
  DistanceCm = sonar.ping_cm(); // 10 pings per second
  if (DistanceCm == 0) DistanceCm = MAX_DISTANCE;

  bool sonarActive = enable_ultrasonic || (mode == 3);
  if (DistanceCm < 20) {
    if (sonarActive) beep(1);
    unsigned long scaled = (unsigned long)DistanceCm * 10UL;
    sonar_interval = (scaled > MIN_SONAR_MS) ? scaled : MIN_SONAR_MS;
    if (sonarActive && DistanceCm < 10) { // emergency stop
      spd = 0;
      analogWrite(PIN_E1, spd);
      analogWrite(PIN_E2, spd);
    }
  } else {
    sonar_interval = RELAX_SONAR;
  }
}

void reboot() {  // reset Arduino to make Timer1 PWM on pin 10 available again
  wdt_disable();
  wdt_enable(WDTO_15MS);
  while (1) {;}
}

void disp(int lcd_x, int lcd_y, const char* text) {
  Serial1.print(text);        // return via bluetooth
  lcd.setCursor(lcd_x, lcd_y);
  int printed = lcd.print(text);
  // Pad row 1 text up to column 12 without overwriting uptime at col 12..15
  int maxCols = 12 - lcd_x;
  for (int i = printed; i < maxCols; i++) {
    lcd.print(' ');
  }
}

// Row 0 layout (16 chars, no overlap):
//   0..3: "T300"  5: mode  7..8: distance  10..12: speed  14..15: M1M2
void statuslcd() {
  lcd.setCursor(5, 0);
  lcd.print(mode);

  lcd.setCursor(7, 0);
  int d = (DistanceCm > 99) ? 99 : DistanceCm;
  if (d < 10) lcd.print(' ');
  lcd.print(d);

  lcd.setCursor(10, 0);
  if (spd < 100) lcd.print(' ');
  if (spd < 10)  lcd.print(' ');
  lcd.print(spd);

  lcd.setCursor(14, 0);
  lcd.print(digitalRead(PIN_M1));
  lcd.print(digitalRead(PIN_M2));

  lcd.setCursor(12, 1);
  lcd.print(millis() / 1000);
}

void applyDriveKey(int key) {
  if (key >= 0 && key < 4) {
    digitalWrite(PIN_M1, motor1[key]);
    digitalWrite(PIN_M2, motor2[key]);
  }
  if (key == 4) {
    spd = 255;
  } else if (key == 5) {
    spd += 15;
  } else if (key == 6) {
    spd = 0;
  } else if (key == 7) {
    spd -= 15;
  }
  spd = constrain(spd, 0, 255);
}

void setup() {
  pinMode(PIN_TRIGGER, OUTPUT);
  pinMode(PIN_ECHO,    INPUT);
  pinMode(PIN_SERVO,   OUTPUT);
  pinMode(PIN_BUZZER,  OUTPUT);
  pinMode(PIN_M1, OUTPUT);
  pinMode(PIN_M2, OUTPUT);
  pinMode(PIN_E1, OUTPUT);
  pinMode(PIN_E2, OUTPUT);
  digitalWrite(PIN_M1, HIGH);        // forward (green)
  digitalWrite(PIN_M2, LOW);         // forward (green)
  analogWrite(PIN_E1, spd);
  analogWrite(PIN_E2, spd);
  Serial1.begin(9600);               // HM-10 / AT-09 BLE on pin 0 and 1
  timer_sonar = millis();
  //  serv1.attach(A0);   no servo attached here - PWM on pin 10 immediately lost!
  //  serv1.write(pos1);  let's write this later
  //  serv1.detach();     does not work, PWM is lost (issue since 2016) - reset in mode 3
  beep(2);              // https://github.com/arduino-libraries/Servo/issues/1
  lcd.begin(16, 2);
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(F("T300"));
  disp(0, 1, "Drive Mode");
}

void loop() {
  if (Serial1.available()) {
    BTinput = Serial1.read();
    for (BTkey = 0; BTkey < 10; BTkey++) {
      if (BTinput == keyindex[BTkey]) {
        break;
      }
    }

    if (BTkey == 8) {
      mode++;
      if (mode > 4) mode = 1;
      beep(mode);
      const char* ptr = (const char*)pgm_read_ptr(&mode_names[mode - 1]);
      strncpy_P(message, ptr, sizeof(message) - 1);
      message[sizeof(message) - 1] = '\0';
      disp(0, 1, message);
      statuslcd();
      return;
    }

    loadModeLabel(mode, BTkey, message, sizeof(message));

    if (mode == 1) { // Mode 1: Drive
      applyDriveKey(BTkey);
      if (BTkey == 5 || BTkey == 7) {
        size_t len = strlen(message);
        snprintf(message + len, sizeof(message) - len, "%d", spd);
      }
      if (BTkey == 9) { // toggle ultrasonic alert & emergency stop
        enable_ultrasonic = !enable_ultrasonic;
        strncpy_P(message,
                  enable_ultrasonic ? PSTR("Sonar on") : PSTR("Sonar OFF"),
                  sizeof(message) - 1);
        message[sizeof(message) - 1] = '\0';
      }
    } else if (mode == 2) { // Mode 2: Robot arm control
      if (BTkey == 0) pos3 += 5;
      if (BTkey == 1) pos3 -= 5;
      if (BTkey == 2) pos1 += 5;
      if (BTkey == 3) pos1 -= 5;
      if (BTkey == 4) pos2 += 5;
      if (BTkey == 5) pos4 += 5;
      if (BTkey == 6) pos2 -= 5;
      if (BTkey == 7) pos4 -= 5;
      if (BTkey == 9) { // start and attach the servos!
        pos1 = 90;
        pos2 = MIN2;
        pos3 = MIN3;
        pos4 = MIN4;
        if (!servos_attached) {
          serv1.attach(A0);    // attach the servos, PWM on pin 10 is lost
          serv2.attach(A1);
          serv3.attach(A2);
          serv4.attach(A3);
          serv5.attach(PIN_SERVO);
          servos_attached = true;
        }
      }
      pos1 = constrain(pos1, MIN1, MAX1);
      pos2 = constrain(pos2, MIN2, MAX2);
      pos3 = constrain(pos3, MIN3, MAX3);
      pos4 = constrain(pos4, MIN4, MAX4);
      if (servos_attached) {
        serv1.write(pos1);
        serv2.write(pos2);
        serv3.write(pos3);
        serv4.write(pos4);
        serv5.write(pos5);
      }
    } else if (mode == 3) { // Mode 3: Drive with ultrasonic distance - no servo
      applyDriveKey(BTkey);
      if (BTkey == 9) {
        reboot();         // resets the Arduino - PWM is available again!
      }
    } else if (mode == 4) { // Mode 4: Autonomous Drive - no servo
      if (BTkey == 6) spd = 0; // allow stop
    }

    disp(0, 1, message);
    analogWrite(PIN_E1, spd);
    analogWrite(PIN_E2, spd);
  }

  if (millis() - timer_sonar >= sonar_interval) {
    timer_sonar = millis();
    distance();
    statuslcd();
  }
}
