# 考试 / 评分视角的 Wokwi 设计清单

## 一、交卷前逐项核对

| 项 | 要求 | 为什么扣分 |
|---|---|---|
| 代码头注释 | 功能、接线表（引脚↔元件）、操作说明 | 老师 30 秒内看不懂怎么玩 |
| 引脚宏 | 所有引脚用 `#define`/`const`，不写魔法数字 | 可读性、改线方便 |
| 接线一致 | `#define` 的引脚 ↔ diagram.json 连线逐一对应 | 接错了仿真没反应 |
| 库列表 | libraries.txt 与 `#include` 一致，用 Wokwi 库管理器里的全名 | "Library not found" 编不过 |
| 无长阻塞 | `loop()` 里不出现 `delay(>50)`；闪烁/计时用 `millis()` | 按键失灵、画面卡 |
| 按键 | `INPUT_PULLUP` + 按下 LOW；关键操作做去抖（20~50ms） | 抖动导致连触发 |
| 串口 | 保留 0/1，用 `#if DEBUG` + `Serial.begin(115200)` 可开关 | 占 D1 后无法调试 |
| 内存 | Uno 全局 < 1.5KB；字符串用 `F()`；大数组别放全局 | 重启、乱码 |
| 显示刷新 | 局部/脏矩形更新；不要每帧 `fillScreen` | 闪屏 |
| 状态机 | 用 `enum State` + `switch`，别用一堆 bool | 逻辑难维护 |
| 可运行 | 用 arduino-cli 编译 0 错误，`DEBUG` 两种取值都编一次 | "编译失败" = 0 分 |

## 二、diagram.json 评分点

1. 元件 id 有语义（`btnStart` 不是 `btn1`），按钮 `label` 写明用途。
2. 线色统一：红 5V、黑 GND、其它信号色；别全是默认色。
3. 排列整齐：板子居中、输入在下、显示在上，元件间距 ≥80px。
4. GND 分散到 `GND.1/2/3`，不要十根线挤一个孔（看不清）。
5. 必须有的：主板、所有用到的元件、每根连线；不要放没接线的多余元件。

## 三、标准代码骨架（Uno，直接套用）

```cpp
/*
 * 项目名：______
 * 功能：______
 * 接线：
 *   按钮 START → D2 (INPUT_PULLUP, 按下=LOW)
 *   LED       → D8 (经 220Ω)
 *   蜂鸣器     → D9
 * 操作：按 START 开始，______
 * 调试：把 DEBUG 改成 1 打开串口输出 115200
 */
#include <Arduino.h>

#define DEBUG 0
#if DEBUG
  #define LOG(x) Serial.print(x)
#else
  #define LOG(x)
#endif

#define PIN_START 2
#define PIN_LED   8
#define PIN_BUZZ  9

// ---- 类型定义必须在第一个函数之前（Arduino 自动原型的位置规则）----
enum State : uint8_t { ST_IDLE, ST_RUN, ST_OVER };
struct Session { State st; unsigned long t0; int score; } s;

// ---- 常量 / 全局 ----
const unsigned long STEP_MS = 1000;

// ---- 工具函数 ----
bool pressed(uint8_t pin) { return digitalRead(pin) == LOW; }

void beep(uint16_t hz, uint16_t ms) { tone(PIN_BUZZ, hz, ms); }

void setup() {
  pinMode(PIN_START, INPUT_PULLUP);
  pinMode(PIN_LED, OUTPUT);
  pinMode(PIN_BUZZ, OUTPUT);
#if DEBUG
  Serial.begin(115200);
  LOG(F("boot\n"));
#endif
  s = {ST_IDLE, 0, 0};
}

void loop() {
  switch (s.st) {
    case ST_IDLE:
      if (pressed(PIN_START)) { s.st = ST_RUN; s.t0 = millis(); s.score = 0; beep(880, 80); }
      break;
    case ST_RUN: {
      // 非阻塞计时
      if (millis() - s.t0 >= STEP_MS) { s.t0 += STEP_MS; s.score++; }
      digitalWrite(PIN_LED, (s.score & 1) ? HIGH : LOW);
      if (s.score >= 10) { s.st = ST_OVER; beep(1200, 200); }
      break;
    }
    case ST_OVER:
      digitalWrite(PIN_LED, LOW);
      break;
  }
  delay(10);  // 小延时稳定按键读数，不要超过 20
}
```

## 四、常用模板片段

**按键去抖（非阻塞）**
```cpp
bool tapped(uint8_t pin, unsigned long &lastMs) {
  static bool last = false;
  bool now = pressed(pin);
  if (now && !last && millis() - lastMs > 40) { lastMs = millis(); last = now; return true; }
  last = now;
  return false;
}
```

**非阻塞多任务调度（代替 delay）**
```cpp
unsigned long tA = 0, tB = 0;
void loop() {
  if (millis() - tA >= 100)  { tA += 100;  taskEvery100ms(); }
  if (millis() - tB >= 1000) { tB += 1000; taskEvery1s(); }
  readButtons();
}
```

**摇杆归一化（Wokwi 极性）**
```cpp
int8_t readAxis(int pin, bool invert) {          // +1 = 物理推右 / 推上
  int v = analogRead(pin);
  int8_t r = (v < 280) ? -1 : (v > 744) ? 1 : 0;
  return invert ? -r : r;
}
const bool JOY_X_INVERT = true;   // HORZ 推左读数高 → 翻转
const bool JOY_Y_INVERT = false;  // VERT 推上读数高 → 不翻转
```

**TFT 脏矩形擦除**
```cpp
// 擦除 = 用背景函数的同一段逻辑重画，顺序一致
void fillWorldRect(int x, int y, int w, int h) {  /* 与 drawBackground 逐段一致 */ }
```

## 五、答辩常被问的问题（提前准备一句话答案）

- 为什么不用 `delay(1000)` 做计时？→ 阻塞，按键失灵；用 `millis()` 差值。
- 为什么用 `INPUT_PULLUP`？→ 省电阻，按下为 LOW，不易受干扰。
- 全局变量占多少 RAM？→ 编译输出 `Global variables use N bytes`，N < 1.5KB。
- 摇杆方向反了怎么办？→ Wokwi 仿真极性相反，留 `INVERT` 开关。
- 怎么验证程序正确？→ arduino-cli 编译 + Wokwi 仿真演示 + 串口日志（`DEBUG=1`）。
