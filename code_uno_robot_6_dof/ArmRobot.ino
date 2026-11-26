#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm(0x40);

#define SERVO_FREQ 50
#define SERVOMIN 150
#define SERVOMAX 460
#define JOINTS 8

struct ServoConfig {
  uint8_t ch;
  int minSafe;
  int maxSafe;
  int zero;
  int dir;
  int current;
};

// ================= SERVO CONFIG =================
ServoConfig servos[JOINTS] = {
  {0,  3, 200, 83,  1, 0},   // Base
  {1, 60, 130, 100, -1, 0},   // Shoulder 1
  {2, 40, 130, 100,  1, 0},   // Shoulder 2
  {3,  40, 150, 83,  1, 0},   // Elbow
  {4,  9, 173, 82,  1, 0},   // Wrist 1
  {5,  5, 160, 82,  1, 0},   // Wrist 2
  {6,  8, 171, 82,  1, 0},   // Rotate
  {7,  8, 171, 84,  1, 0}    // Gripper (HOME = 0)
};

int target[JOINTS];
int stepDelay = 20;   // GUI sẽ ghi đè

// ================= ANGLE TO PWM =================
int angleToPulse(int angle) {
  angle = constrain(angle, 0, 180);
  return map(angle, 0, 180, SERVOMIN, SERVOMAX);
}

// ================= WRITE SERVO =================
void writeServo(uint8_t id, int robotAngle) {
  ServoConfig &s = servos[id];

  int servoAngle = s.zero + s.dir * robotAngle;
  servoAngle = constrain(servoAngle, s.minSafe, s.maxSafe);

  pwm.setPWM(s.ch, 0, angleToPulse(servoAngle));
}

// ================= MOVE SMOOTH =================
void moveAllSmooth() {

  bool moving = true;

  // ===== DI CHUYỂN 7 KHỚP CHÍNH TRƯỚC =====
  while (moving) {

    moving = false;

    for (int i = 0; i < 7; i++) {

      if (servos[i].current < target[i]) {
        servos[i].current++;
        writeServo(i, servos[i].current);
        moving = true;
      }
      else if (servos[i].current > target[i]) {
        servos[i].current--;
        writeServo(i, servos[i].current);
        moving = true;
      }
    }

    delay(stepDelay);
  }

  // ===== SAU KHI TAY MÁY ỔN ĐỊNH → MỚI CHẠY GRIPPER =====
  if (servos[7].current != target[7]) {
    servos[7].current = target[7];
    writeServo(7, servos[7].current);
  }
}

// ================= SETUP =================
void setup() {

  Serial.begin(115200);

  pwm.begin();
  pwm.setOscillatorFrequency(27000000);
  pwm.setPWMFreq(SERVO_FREQ);
  delay(10);

  // HOME tất cả
  for (int i = 0; i < JOINTS; i++) {
    servos[i].current = 0;
    target[i] = 0;
    writeServo(i, 0);
  }
}

// ================= LOOP =================
void loop() {

  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();

  if (!cmd.startsWith("MOVE")) return;

  sscanf(cmd.c_str(),
    "MOVE %d %d %d %d %d %d %d %d %d",
    &target[0], &target[1], &target[2],
    &target[3], &target[4], &target[5],
    &target[6], &target[7], &stepDelay
  );

  // Shoulder sync
  target[2] = target[1];

  // Giới hạn tốc độ an toàn
  stepDelay = constrain(stepDelay, 5, 40);

  moveAllSmooth();
}