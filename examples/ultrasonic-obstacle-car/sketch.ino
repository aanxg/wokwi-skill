/*
 * 超声波智能避障小车（Wokwi 虚拟仿真）
 * 对应教材：《Arduino程序设计与应用——基于Wokwi的虚拟仿真》6.7 节
 *
 * 功能：
 *   舵机带着超声波探头朝前，小车直行；前方 20cm 内有障碍 → 蜂鸣、后退、
 *   左右各看一眼，哪边空就往哪边转，然后继续直行。LCD 实时显示距离和状态。
 *
 * 接线：
 *   HC-SR04  TRIG→D2   ECHO→D3   VCC→5V  GND→GND
 *   舵机     PWM→D10   V+→5V    GND→GND
 *   L298N    EN A→D5(PWM)  IN1→D4  IN2→D7   (左电机)
 *            EN B→D6(PWM)  IN3→D8  IN4→A0   (右电机)
 *            OUT1/OUT2 经 220Ω 接左电机指示灯，OUT3/OUT4 经 220Ω 接右电机指示灯
 *   LCD1602  I2C：SDA→A4  SCL→A5  VCC→5V  GND→GND  (地址 0x27)
 *   蜂鸣器   信号→D9   GND→GND
 *
 * 操作：点击仿真里的 HC-SR04，拖动距离滑块（2~400cm），小于 20cm 就能看到避障。
 *       串口 115200 输出状态变化，便于答辩演示。
 *
 * 设计要点（答辩可讲）：
 *   - 全程无 delay()：状态机 + millis() 计时，测距不卡电机
 *   - 舵机转向后留 250ms 稳定时间再测距，避免读到转向途中的值
 *   - ENA/ENB 用 PWM 调速，IN1~IN4 控制方向
 */
#include <Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ---------------- 引脚表 ----------------
#define PIN_TRIG   2
#define PIN_ECHO   3
#define PIN_IN1    4   // 左电机
#define PIN_ENA    5   // 左电机 PWM
#define PIN_ENB    6   // 右电机 PWM
#define PIN_IN2    7   // 左电机
#define PIN_IN3    8   // 右电机
#define PIN_BUZZER 9
#define PIN_SERVO  10
#define PIN_IN4    A0  // 右电机（模拟口当数字口用）

// ---------------- 参数 ----------------
const int  OBSTACLE_CM  = 20;    // 小于这个距离算障碍
const int  SLOW_ZONE_CM = 60;    // 进入这个范围开始减速
const int  SPEED_FWD    = 170;   // 直行速度 0~255
const int  SPEED_SLOW   = 110;   // 接近障碍时的速度
const int  SPEED_BACK   = 140;   // 后退速度
const int  SPEED_TURN   = 160;   // 转向速度
const unsigned long MEASURE_MS   = 60;    // 直行时测距间隔
const unsigned long BACK_MS      = 600;   // 后退时长
const unsigned long LOOK_SETTLE  = 250;   // 舵机到位稳定时间
const unsigned long TURN_MS      = 450;   // 原地转向时长（两侧都堵时 ×2 = 掉头）
const int  ANGLE_CENTER = 90, ANGLE_LEFT = 150, ANGLE_RIGHT = 30;

// ---------------- 类型定义（必须在第一个函数之前！）----------------
enum State : uint8_t { ST_FORWARD, ST_BACK, ST_LOOK_LEFT, ST_LOOK_RIGHT,
                       ST_TURN_LEFT, ST_TURN_RIGHT };

// ---------------- 全局对象 / 状态 ----------------
Servo neck;
LiquidCrystal_I2C lcd(0x27, 16, 2);

State state = ST_FORWARD;
unsigned long stateSince = 0;    // 进入当前状态的时间
unsigned long lastMeasure  = 0;  // 上次测距时间
unsigned long turnMs = TURN_MS;  // 本次转向时长（死路时翻倍）
int distCm = 0, distLeft = 0, distRight = 0;
int loggedDist = -100;          // 上次写串口的距离（减少刷屏）
bool uTurn = false;             // 两侧都堵 → 掉头

// ---------------- 工具函数 ----------------
long measureCm() {
  digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(4);
  digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_TRIG, LOW);
  long us = pulseIn(PIN_ECHO, HIGH, 20000UL);   // 20ms 超时 ≈ 3.4m
  return us == 0 ? 400 : us / 58;              // 无回波按 400cm 处理
}

// 左/右电机：speed 为正前进、为负后退、0 停
void motorLR(int left, int right) {
  digitalWrite(PIN_IN1, left  > 0); digitalWrite(PIN_IN2, left  < 0);
  digitalWrite(PIN_IN3, right > 0); digitalWrite(PIN_IN4, right < 0);
  analogWrite(PIN_ENA, abs(left));
  analogWrite(PIN_ENB, abs(right));
}

void beep(uint16_t hz, uint16_t ms) { tone(PIN_BUZZER, hz, ms); }

void lcdShow(const char *line1, const char *line2) {
  lcd.setCursor(0, 0); lcd.print(line1);
  for (uint8_t i = strlen(line1); i < 16; i++) lcd.print(' ');
  lcd.setCursor(0, 1); lcd.print(line2);
  for (uint8_t i = strlen(line2); i < 16; i++) lcd.print(' ');
}

const char *stateName(State s) {
  switch (s) {
    case ST_FORWARD:    return "FORWARD";
    case ST_BACK:       return "BACK UP";
    case ST_LOOK_LEFT:  return "LOOK LEFT";
    case ST_LOOK_RIGHT: return "LOOK RIGHT";
    case ST_TURN_LEFT:  return "TURN LEFT";
    default:            return "TURN RIGHT";
  }
}

// 进入状态时一次性完成：电机 + 舵机 + 日志
void enterState(State s) {
  state = s;
  stateSince = millis();
  char buf[17];
  switch (s) {
    case ST_FORWARD:
      neck.write(ANGLE_CENTER);
      motorLR(SPEED_FWD, SPEED_FWD);
      break;
    case ST_BACK:
      motorLR(-SPEED_BACK, -SPEED_BACK);
      beep(880, 150);
      break;
    case ST_LOOK_LEFT:
      motorLR(0, 0);
      neck.write(ANGLE_LEFT);
      break;
    case ST_LOOK_RIGHT:
      neck.write(ANGLE_RIGHT);
      break;
    case ST_TURN_LEFT:   // 原地向左转：左轮后退、右轮前进
      neck.write(ANGLE_CENTER);
      motorLR(-SPEED_TURN, SPEED_TURN);
      break;
    case ST_TURN_RIGHT:
      neck.write(ANGLE_CENTER);
      motorLR(SPEED_TURN, -SPEED_TURN);
      break;
  }
  if (s == ST_LOOK_LEFT)
    snprintf(buf, sizeof buf, "F:%3dcm  scan L", distCm);
  else if (s == ST_LOOK_RIGHT)
    snprintf(buf, sizeof buf, "L:%3dcm  scan R", distLeft);
  else if (s == ST_TURN_LEFT || s == ST_TURN_RIGHT)
    snprintf(buf, sizeof buf, uTurn ? "Dead end! U-TURN" : "L:%3d R:%3dcm", distLeft, distRight);
  else
    snprintf(buf, sizeof buf, "Dist: %3d cm", distCm);
  lcdShow(buf, stateName(s));
  Serial.print(F("state="));   Serial.print(stateName(s));
  Serial.print(F(" front="));  Serial.print(distCm);
  Serial.print(F(" L="));      Serial.print(distLeft);
  Serial.print(F(" R="));      Serial.print(distRight);
  if (s == ST_TURN_LEFT || s == ST_TURN_RIGHT) {
    Serial.print(F(" turn=")); Serial.print(turnMs); Serial.print(F("ms"));
    if (uTurn) Serial.print(F(" (U-TURN)"));
  }
  Serial.println();
}

// ---------------- setup / loop ----------------
void setup() {
  pinMode(PIN_TRIG, OUTPUT);
  pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_IN1, OUTPUT); pinMode(PIN_IN2, OUTPUT);
  pinMode(PIN_IN3, OUTPUT); pinMode(PIN_IN4, OUTPUT);
  pinMode(PIN_ENA, OUTPUT); pinMode(PIN_ENB, OUTPUT);
  pinMode(PIN_BUZZER, OUTPUT);
  Serial.begin(115200);
  Serial.println(F("Obstacle-avoidance car boot"));

  neck.attach(PIN_SERVO);
  neck.write(ANGLE_CENTER);
  lcd.init();
  lcd.backlight();
  delay(300);                         // 等舵机到位（仅开机这一次）
  distCm = measureCm();               // 开机先测一次，LCD 不闪 0

  enterState(ST_FORWARD);
  Serial.println(F("ready"));
}

void loop() {
  unsigned long now = millis();
  switch (state) {
    case ST_FORWARD:
      if (now - lastMeasure >= MEASURE_MS) {
        lastMeasure = now;
        distCm = measureCm();
        if (distCm < OBSTACLE_CM) { enterState(ST_BACK); break; }
        // 接近障碍自动减速：60cm 外全速，20cm 处降到 SPEED_SLOW
        int speed = map(constrain(distCm, OBSTACLE_CM, SLOW_ZONE_CM),
                        OBSTACLE_CM, SLOW_ZONE_CM, SPEED_SLOW, SPEED_FWD);
        analogWrite(PIN_ENA, speed);
        analogWrite(PIN_ENB, speed);
        // 只刷变化的部分，不重刷整屏
        lcd.setCursor(6, 0); lcd.print(distCm); lcd.print(F("cm "));
        lcd.setCursor(0, 1); lcd.print(speed < SPEED_FWD ? F("SLOW      ") : F("FORWARD   "));
        // 串口只在距离变化 ≥5cm 时打一行，避免每 60ms 刷屏
        if (abs(distCm - loggedDist) >= 5) {
          loggedDist = distCm;
          Serial.print(F("forward dist=")); Serial.print(distCm);
          Serial.print(F(" speed="));     Serial.println(speed);
        }
      }
      break;
    case ST_BACK:
      if (now - stateSince >= BACK_MS) enterState(ST_LOOK_LEFT);
      break;
    case ST_LOOK_LEFT:                // 舵机稳定后再测
      if (now - stateSince >= LOOK_SETTLE) {
        distLeft = measureCm();
        enterState(ST_LOOK_RIGHT);
      }
      break;
    case ST_LOOK_RIGHT:
      if (now - stateSince >= LOOK_SETTLE) {
        distRight = measureCm();
        uTurn = (distLeft < OBSTACLE_CM && distRight < OBSTACLE_CM);
        turnMs = uTurn ? TURN_MS * 2 : TURN_MS;   // 死路：转久一点 = 掉头
        enterState(distLeft >= distRight ? ST_TURN_LEFT : ST_TURN_RIGHT);
      }
      break;
    case ST_TURN_LEFT:
    case ST_TURN_RIGHT:
      if (now - stateSince >= turnMs) enterState(ST_FORWARD);
      break;
  }
}
