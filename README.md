# Wokwi Skill —— 给 AI 助手用的 Wokwi 仿真技能包

让 Claude Code / 清言 AgentMore / 其它能读 SKILL.md 的 AI 助手，**稳定地**完成这几件事：

| 能力 | 怎么做到 |
|---|---|
| 读任意公开 Wokwi 项目 | `fetch_project.py` 一条命令抓出 `sketch.ino` + `diagram.json` + `libraries.txt`（含自定义 chip 文件），并自动校验完整性 |
| 设计新项目 / 考题 | 引脚表 → 电路 → 代码 → 库，按 `exam-checklist.md` 的评分点检查，生成可直接粘贴的三件套 |
| 真实编译验证 | `compile_check.sh` 自动装 arduino-cli + core + 库，`--warnings default` 编译，**警告也要清零** |
| 在网页版真跑一遍 | 无头浏览器把三件套灌进 wokwi.com，运行、拖传感器滑块、截图 |
| 发布成网页链接 | Share → Save → Public，不需要登录，回抓校验文件一致 |

配套 `references/` 里有：diagram.json 格式、零件目录（含“哪些零件根本不存在”的边界）、考试设计清单 + 标准代码骨架，以及一堆真实踩过的坑。

## 一分钟上手

```bash
# 1. 读别人的项目
python3 scripts/fetch_project.py https://wokwi.com/projects/481361322246353921 ./out

# 2. 编译自己的三件套（首次会下载 arduino-cli，约 1~3 分钟）
bash scripts/compile_check.sh examples/ultrasonic-obstacle-car arduino:avr:uno "Servo" "LiquidCrystal I2C"
```

`fetch_project.py` 只依赖 Python 3 标准库；`compile_check.sh` 需要 `curl` + `bash`。

## 目录

```
SKILL.md          工作流 A~E、零件库边界、常见坑（给 AI 看的主文件）
references/       diagram-schema / parts-catalog / exam-checklist
scripts/          fetch_project.py · compile_check.sh
examples/ultrasonic-obstacle-car/   超声波智能避障小车（已跑通）
```

## 示例项目

`examples/ultrasonic-obstacle-car/` —— 对应教材《Arduino程序设计与应用——基于Wokwi的虚拟仿真》6.7 节。
Uno + HC-SR04 + 舵机 + 社区 L298N 芯片 + LCD1602(I2C) + 蜂鸣器 + 4 个带限流电阻的车轮指示灯。
在线运行：https://wokwi.com/projects/484563779606477825

## 怎么用在自己的 AI 助手上

- **清言 AgentMore / 有 `skills/` 目录的助手**：把整个仓库 clone 到 `skills/wokwi/`，对话里提到 Wokwi 就会自动触发。
- **Claude Code**：放到 `~/.claude/skills/wokwi/`（或项目 `.claude/skills/wokwi/`）。
- 其它支持 SKILL.md 约定的工具同理；目录名就是技能名 `wokwi`。

```bash
git clone https://github.com/aanxg/wokwi-skill.git ~/.claude/skills/wokwi
```

## 几条最重要的经验（都在 SKILL.md 里）

- Wokwi **没有**直流电机 / L298N / 小车底盘，小车项目用社区芯片 `chip-l298n`
- Arduino 自动生成的函数原型插在第一个函数定义之前 → **struct 必须写在任何函数之前**
- 坐标表别用 `uint8_t`（最大 255，320 宽的屏幕会被截断）
- 蜂鸣器别接 D1（串口 TX）；摇杆极性和真实模块相反，代码留开关
- `wokwi-cli` 需要 CI 令牌；没有就用无头浏览器驱动网页版

## License

MIT
