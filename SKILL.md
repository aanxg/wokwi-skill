---
name: wokwi
metadata:
  author: 全栈开发
  version: "1.1"
description: >
  Wokwi 在线仿真项目（Arduino / ESP32 / STM32 / Pi Pico）的读取、设计、生成与编译验证。
  适用：用户给出 wokwi.com 项目链接要分析/优化；要为 Wokwi 设计新项目或考题
  （电路 diagram.json + 代码 sketch.ino + libraries.txt 三件套）；排查 Wokwi 里的
  编译错误、闪烁、引脚冲突、摇杆方向反等问题。
  能力：
  - 一条命令抓取任意公开 Wokwi 项目的全部源码/电路/库文件并校验完整性
  - 按 Wokwi 原生格式生成可直接粘贴的三件套（无需安装任何东西）
  - 用 arduino-cli 真实编译（Uno/ESP32 等）验证后再交付，不靠肉眼
  - 无头浏览器在 Wokwi 网页版真跑一遍、截图、保存成公开链接
  - 内置考试设计清单：引脚分配、去抖、非阻塞、显示刷新、RAM、串口
---

# Wokwi 技能包

Wokwi 项目 = 纯文本三件套，不需要任何插件或安装：
`sketch.ino`（代码） + `diagram.json`（电路） + `libraries.txt`（第三方库）。
所有工作围绕这三件套进行，交付时用户在 Wokwi 对应标签页全选粘贴即可。

下文 `SKILL_DIR` 指本 SKILL.md 所在目录（含 `scripts/` 与 `references/`）。
`examples/` 里有一个完整跑通的示例（超声波智能避障小车）可直接照抄结构。

## 工作流

### A. 读取 / 分析现有项目（用户给了链接）

```bash
python3 $SKILL_DIR/scripts/fetch_project.py <URL或ID> [输出目录]
```
- 自动输出三个文件并校验：diagram.json 能否解析、sketch 括号是否平衡、结尾是否完整
- 校验失败说明页面结构变了 → 退回 `web_reader` 按行读取代码，并说明电路文件拿不到
- 私有项目抓不到，让用户在 Wokwi 里 Share → 复制链接，或直接把三个标签页内容贴过来

分析顺序：引脚分配（#define ↔ diagram.json 连线是否一致）→ 库列表 ↔ #include →
主循环结构（delay 阻塞？）→ 显示刷新策略 → 内存估算。

### B. 设计新项目 / 考题

1. **先定引脚表再写代码**：按 `references/parts-catalog.md` 的板子引脚图分配，
   遵守 `references/exam-checklist.md` 的引脚规则（串口 0/1 别占、SPI 10-13 别抢、
   按钮用 INPUT_PULLUP 不接电阻）。
2. **写 diagram.json**：格式见 `references/diagram-schema.md`。元件 id 短且有语义，
   连线颜色按用途（红=5V/信号、黑=GND），按钮加 `label` 属性方便演示。
3. **写 sketch.ino**：结构固定为 头注释(功能/接线/操作) → 引脚宏 → 全局状态 →
   工具函数 → setup → loop → 功能函数。必须先定义 struct/class 再定义任何函数。
4. **写 libraries.txt**：只写代码实际 #include 的第三方库，名字必须是 Wokwi 库管理器里的全名。
5. **真实编译验证**（见下），通过后再交付。交付物放工作区的 `<项目名>/` 目录，
   三个文件 + 一份简短说明，用 send_file 发目录；用户要链接就按 E 发布。

### C. 编译验证（必做，不要肉眼断言"能编译"）

```bash
bash $SKILL_DIR/scripts/compile_check.sh <含 sketch.ino 的目录> [FQBN] [库名...]
# 例：bash compile_check.sh ./my-proj                                # Uno，默认
#     bash compile_check.sh ./my-proj arduino:avr:uno "Servo" "LiquidCrystal I2C"
#     bash compile_check.sh ./my-proj esp32:esp32:dev "Adafruit NeoPixel"
```
- 脚本首次运行会自动下载 arduino-cli（56MB，源 downloads.arduino.cc / GitHub release 可直连）并装对应 core，
  工具链缓存在 `/tmp/arduino-*`；Wokwi 目录名和 .ino 不同名没关系，脚本会复制到临时目录。
- 有 `#if DEBUG` 分支的，两种取值各编译一遍。
- 关注 `Global variables use N bytes (M%) of dynamic memory`：Uno 2KB，>80% 要警告。
- `--warnings default` 会把 uint8_t 截断之类的潜伏 bug 暴露出来，**警告也要清零**。
- 没有 Wokwi 专用的编译器；Wokwi 云端编译和 arduino-cli 偶有版本差异，但绝大多数错误一致。
- 新版 arduino:avr 核心不再自带 Servo，用到就把它当库名传进去。

### D. 真机跑一遍看效果（无头浏览器，不需要登录）

`wokwi-cli` 跑仿真需要 `WOKWI_CLI_TOKEN`（用户登录 wokwi.com/dashboard/ci 才有）。没有令牌时用 agent-browser：

```bash
agent-browser set viewport 1600 1000
agent-browser open "https://wokwi.com/projects/new/arduino-uno"
# 页面暴露了全局 monaco，直接给编辑器模型赋值（sketch.ino 一样）：
agent-browser eval "(function(){monaco.editor.getModels().find(m=>m.uri.toString()==='vfs:sketch.ino').setValue(<JSON字符串>);return 'ok'})()"
agent-browser find text "diagram.json" click      # 切标签后才会出现 vfs:diagram.json 模型，再 setValue
# libraries.txt 不存在时：点标签栏右侧 ▼ → New file... → 填 libraries.txt → CREATE，再 setValue
agent-browser find role button click --name "Start the simulation"
agent-browser wait 12000 && agent-browser screenshot out.png
```
- 画布操作：滚轮 正值=缩小、负值=放大；在空白处按住左键拖动 = 平移；底部右侧 ⌃ 收起串口面板。
- 运行中改传感器：点零件本体 → 出现 `role=slider`（如 HC-SR04 距离 2~400cm），用 `fill @ref 10` 改值。
- 串口输出在 `agent-browser console` 里以 `[Serial]` 开头。
- 改 diagram.json 会自动重载电路，**仿真会停掉**，要再点一次运行。
- 电路面板右上角有 "Zoom, grid, and more" 按钮，可重置视图。
- 滚轮一步缩放幅度很大：先试 5 步看效果再决定，别一口气滚 30 步。

### E. 发布成网页链接（用户要"直接给链接"时）

在网页版跑通后：点顶部 `SHARE` → `SAVE PROJECT` → 填 Project Name → 选 **Public** → `SAVE`，
URL 会变成 `https://wokwi.com/projects/<id>`，**不需要登录**。
- 匿名保存只能选 Public（Unlisted 要付费账号）；保存后用 `fetch_project.py` 回抓一遍校验文件一致。
- 改过 diagram.json 后仿真会停，重新点运行再截图；截图里把串口面板收起、缩放到全电路。
- 交付格式：先给链接，再给 1~3 张截图说明效果，最后一句"想改就点 Save 复制一份"。

### Wokwi 零件库的现实边界（别凭印象写）

- **没有** 直流电机、L298N、小车底盘。电机类只有 `wokwi-stepper-motor`、`wokwi-biaxial-stepper`、`wokwi-servo`、驱动 `wokwi-a4988`。
- 小车/电机项目用社区芯片：`"dependencies": {"chip-l298n": "github:drf5n/Wokwi-Chip-L298N@1.0.5"}`，
  零件 `{"type":"chip-l298n"}`，引脚 `EN A` `IN1`~`IN4` `EN B` `OUT1`~`OUT4` `5V` `GND`（注意 EN A 有空格，12V 引脚未实现不能接）。
  OUT 跟随 IN 输出，接 LED 当车轮指示灯。网页版能直接加载该 GitHub 依赖。
- LCD1602 用 `"attrs":{"pins":"i2c"}` + `LiquidCrystal I2C`（Wokwi 库管理器名）最省线；引脚 `VCC GND SDA SCL`。
- 舵机引脚是 `GND` `V+` `PWM`（不是 VCC）。
- 新版 arduino-cli 的 arduino:avr 核心不自带 Servo，`compile_check.sh` 要传 `"Servo"`。

## 常见坑（真实踩过）

- **Arduino 自动原型位置**：arduino 自动生成的函数原型插在"第一个函数定义"之前。
  在 `struct` 之前定义任何函数（哪怕在 `#if DEBUG` 里），原型会跑到结构体前面 →
  `'Fighter' does not name a type`。规则：**struct/class 必须在第一个函数之前**。
- **Wokwi 摇杆极性**：HORZ 推左读数变高（与真实模块相反），VERT 推上变高。
  代码里留极性开关 `JOY_X_INVERT/JOY_Y_INVERT`，别写死。
- **蜂鸣器别接 D1**：D1 是硬件 TX，接了就不能开 Serial。用空闲的 D8 等。
- **TFT 脏矩形擦除**：擦除函数必须和背景绘制函数逐段一致（渐变、剪影、立柱的顺序），
  否则闪屏留脏斑；火花等一次性特效"画一次、等角色下次重绘自然擦掉"，不要每帧擦。
- **坐标数组别用 uint8_t**：屏幕 320 宽，`uint8_t` 最大 255，坐标 272/300 会被悄悄截断成 16/44
  （画面看起来"还行"，其实是错的）。坐标表用 `int16_t/uint16_t`。编译加 `--warnings default` 能查出来。
- **F() 宏**：Uno 只有 2KB RAM，字符串字面量用 `F("...")` 放 Flash。
- **Analog 引脚当数字用**：`pinMode(A4, INPUT_PULLUP)` 合法，但 A4/A5 在 Uno 上也是 I2C，用了就别再挂 I2C 设备。

## 文件清单

```
SKILL.md                         ← 本文件：工作流 A~E + 踩坑记录
README.md                        ← 仓库首页（给人看的介绍与安装）
references/
  diagram-schema.md              ← diagram.json 结构、attrs、连线写法、实测完整样例
  parts-catalog.md               ← 常用元件类型名、引脚名、板子引脚分布、零件库边界
  exam-checklist.md               ← 考试/评分视角的设计清单与标准代码骨架
scripts/
  fetch_project.py               ← 抓取公开项目三件套（含自定义 chip 文件）
  compile_check.sh               ← 一键编译检查（自动下载 arduino-cli + core + 库）
examples/
  ultrasonic-obstacle-car/       ← 超声波智能避障小车（已跑通，Wokwi 在线链接见其 README）
```
