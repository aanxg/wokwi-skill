# 零件目录（Wokwi parts）

> 标记含义：✅ = 在真实项目数据 / 官方文档中核对过；⚠ = 凭经验整理，连线前请到 https://docs.wokwi.com/parts/<零件名> 核对一次。
> 连线报错 `Could not find pin` = 引脚名写错。

## 先记住三条边界（避免白忙）

1. **没有直流电机、没有 L298N、没有小车底盘。** 电机类官方零件只有 `wokwi-servo`（舵机）、`wokwi-stepper-motor` / `wokwi-biaxial-stepper`（步进电机）、`wokwi-a4988`（步进驱动）。
   小车项目用社区芯片：`"dependencies": {"chip-l298n": "github:drf5n/Wokwi-Chip-L298N@1.0.5"}`，
   零件写 `{"type": "chip-l298n", "id": "driver1"}`，引脚 `EN A` `IN1` `IN2` `IN3` `IN4` `EN B` `OUT1` `OUT2` `OUT3` `OUT4` `5V` `GND`。
   注意 `EN A` 中间有空格；`12V` 引脚在芯片代码里没实现，**不要接**。OUT1~4 跟随 IN1~4 输出，接 LED 当车轮指示灯。
   网页版和 CLI 都能直接加载这个 GitHub 依赖。
2. **LCD1602 用 `wokwi-lcd1602` 加 `"attrs": {"pins": "i2c"}`** 就是 I2C 模式（引脚 `VCC` `GND` `SDA` `SCL`，地址 0x27），库 `LiquidCrystal I2C`。不要去找 `wokwi-i2c-lcd1602`。
3. **舵机引脚是 `GND` `V+` `PWM`**（不是 VCC），attrs `horn`: single/double/cross。

## 主控板

### ✅ wokwi-arduino-uno（Uno R3）
引脚名：`0`~`13`，`A0`~`A5`，`GND.1` `GND.2` `GND.3`，`5V`，`3.3V`，`VIN`，`IOREF`，`AREF`，`RESET`。
- 0/1 = RX/TX（Serial 占用）；2/3 可外部中断；3,5,6,9,10,11 为 PWM。
- 10/11/12/13 是硬件 SPI；A4/A5 是 I2C。A0~A5 可当数字口用（`pinMode(A4, INPUT_PULLUP)` 合法）。
- 用 Servo 库会占用 Timer1 → 9/10 脚的 `analogWrite` 失效，但 `digitalWrite/tone` 照常。

### ⚠ wokwi-esp32-devkit-v1（ESP32 DevKit v1）
引脚名（部分）：`TX0` `RX0` `2` `4` `5` `12` `13` `14` `15` `16` `17` `18` `19` `21` `22` `23` `25` `26` `27` `32` `33` `34` `35` `36` `39` `3V3` `VIN` `GND.1` `GND.2` `EN`。
- 3.3V 电平；34/35/36/39 只能输入；2 号脚接板载 LED；12 号脚上电时别拉高。
- 编译：`arduino-cli core install esp32:esp32`，板子 `esp32:esp32:dev`。

### ⚠ wokwi-pi-pico（Raspberry Pi Pico）
引脚名 `GP0`~`GP28`，`3V3(OUT)` `VBUS` `GND.1`~`GND.8`。需要 arduino-pico core。

## 显示

| 零件 | 引脚 | 库（Wokwi 库管理器里的名字） | 备注 |
|---|---|---|---|
| ✅ wokwi-ili9341 240x320 TFT | `VCC` `GND` `CS` `RESET` `D/C` `MOSI` `SCK` `LED` `MISO` | Adafruit GFX Library + Adafruit ILI9341 | Uno 接 CS=10 D/C=9 MOSI=11 SCK=13；`Adafruit_ILI9341 tft(10, 9)` |
| ✅ wokwi-lcd1602 16x2 | attrs `pins:"i2c"` → `VCC` `GND` `SDA` `SCL`；默认 `pins:"full"` → `VSS` `VDD` `V0` `RS` `RW` `E` `D0`~`D7` `A` `K` | i2c 用 LiquidCrystal I2C；full 用 LiquidCrystal | i2c 地址 0x27，attrs `background` `color` `variant` |
| ⚠ wokwi-lcd2004 20x4 | 同 lcd1602 | 同上 | |
| ⚠ wokwi-ssd1306 128x64 OLED | `GND` `VCC` `SCL` `SDA` | Adafruit SSD1306 + GFX | 地址 0x3C |
| ⚠ wokwi-max7219-matrix 8x8 点阵 | `VCC` `GND` `DIN` `CS` `CLK` | MD_Parola / LedControl | |
| ⚠ wokwi-nokia-5110-screen 84x48 | `VCC` `GND` `SCE` `RST` `D/C` `DN` `SCLK` `LED` | Adafruit PCD8544 | |
| ✅ wokwi-buzzer | `1`（GND） `2`（信号） | — | `tone(pin, hz, ms)` 任意引脚；**别接 D1**（串口 TX）；attrs `volume` 0~1 |

## 基础元件

| 零件 | 引脚 | attrs | 备注 |
|---|---|---|---|
| ⚠ wokwi-led | `A`（阳极→电阻/信号） `C`（阴极→GND） | `color` `label` | 教材级接法串一个 220Ω |
| ⚠ wokwi-resistor | `1` `2` | `value`（"220" / "10k"） | |
| ⚠ wokwi-rgb-led | `1`~`4`（公共端 + RGB） | — | 公共阴极/阳极看零件图 |
| ⚠ wokwi-neopixel / wokwi-led-strip | `VCC` `GND` `DIN` | — | Adafruit NeoPixel / FastLED |
| ⚠ wokwi-7segment | `A`~`G` `DP` `COM` | — | 共阴/共阳看零件图 |
| ✅ wokwi-pushbutton | `1.l` `1.r` `2.l` `2.r`（对角导通） | `color` `label` | 接 `2.l→D引脚`、`1.l→GND`，`INPUT_PULLUP`，按下=LOW |
| ✅ wokwi-analog-joystick | `VCC` `GND` `HORZ` `VERT` `SEL` | `color` | **极性**：HORZ 推左读数变高、推右变低；VERT 推上变高。与真实模块相反，代码留 `INVERT` 开关。中心≈512，阈值 <280 / >744 |
| ⚠ wokwi-potentiometer / wokwi-slide-potentiometer | `GND` `SIG` `VCC` | — | 运行时在面板拖动 |
| ⚠ wokwi-slide-switch | `1` `2` `3` | — | |
| ⚠ wokwi-membrane-keypad 4x4 | `1`~`8`（4 行 + 4 列） | — | 库 Keypad |
| ⚠ wokwi-dip-switch-8 | `1`~`8` + `COM` | — | |
| ⚠ wokwi-ky-040 旋转编码器 | `VCC` `GND` `SW` `DT` `CLK` | — | 中断读相 |

## 传感器

| 零件 | 引脚 | 库 | 备注 |
|---|---|---|---|
| ✅ wokwi-hc-sr04 超声波 | `VCC` `TRIG` `ECHO` `GND` | 无（pulseIn） | attrs `distance` 初始 cm；运行时点零件出滑块 2~400cm；µs/58 = cm |
| ⚠ wokwi-dht22 | `VCC` `SDA` `NC` `GND` | DHT sensor library | 两次读取间隔 ≥1s；attrs `temp` `hum` |
| ⚠ wokwi-ds18b20 | `VCC` `DQ` `GND` | OneWire + DallasTemperature | DQ 需 4.7k 上拉 |
| ⚠ wokwi-mpu6050 | `VCC` `GND` `SDA` `SCL` `INT` | Adafruit MPU6050 | I2C 0x68 |
| ⚠ wokwi-pir-motion-sensor | `VCC` `OUT` `GND` | 无 | 数字输出 |
| ⚠ wokwi-photoresistor-sensor（光敏模块） | `VCC` `GND` `DO` `AO` | 无 | 模块自带分压，直接读 AO |
| ⚠ wokwi-ntc-temperature-sensor | `1` `2` `3`（需分压） | 无 | 模拟读、查表 |
| ⚠ wokwi-gas-sensor | `VCC` `GND` `AO` `DO` | — | |
| ⚠ wokwi-hx711（电子秤） | `VCC` `GND` `DT` `SCK` + `E+` `E-` `A+` `A-` | HX711 | |
| ⚠ wokwi-ds1307（时钟） | `VCC` `GND` `SDA` `SCL` `SQW` `BST` | RTClib | |

## 执行器

| 零件 | 引脚 | 库 | 备注 |
|---|---|---|---|
| ✅ wokwi-servo 舵机 | `GND` `V+` `PWM` | Servo（新版 arduino-cli 需单独 `lib install Servo`） | 0~180°；attrs `horn` `hornColor` |
| ✅ chip-l298n（社区芯片，见顶部） | `EN A` `IN1`~`IN4` `EN B` `OUT1`~`OUT4` `5V` `GND` | — | attrs/控制项 `Vs` |
| ⚠ wokwi-stepper-motor 28BYJ-48 | 见零件图（4 相 + 公共） | Stepper / AccelStepper | |
| ⚠ wokwi-a4988 步进驱动 | `VDD` `GND` `VMOT` `EN` `MS1`~`MS3` `STEP` `DIR` `1A`~`2B` | — | |
| ⚠ wokwi-relay-module 继电器 | `VCC` `GND` `IN` / `COM` `NO` `NC` | — | 低电平触发常见 |
| ⚠ wokwi-ks2e-m-dc5（继电器） | 见零件图 | — | |

## 通信 / 调试 / 杂项

- ⚠ wokwi-ir-receiver（`VCC` `GND` `OUT`）+ wokwi-ir-remote（遥控器，按键可在面板点）；库 IRremote
- ⚠ wokwi-microsd-card（`VCC` `GND` `CS` `MOSI` `MISO` `SCK`）；wokwi-mqtt-broker（WiFi 项目配套）；wokwi-wifi-ap
- ⚠ wokwi-logic-analyzer（`1`~`8`，面板看波形，答辩演示好用）；wokwi-oscilloscope（`1`~`N`）
- ⚠ wokwi-text（纯标注，无引脚；attrs `text` `color` `size`）
