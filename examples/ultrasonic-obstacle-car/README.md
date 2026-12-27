# 超声波智能避障小车（示例）

Uno + HC-SR04 + 舵机 + 社区 chip-l298n + LCD1602(I2C) + 蜂鸣器 + 4 个带 220Ω 的车轮指示灯。
状态机实现，全程无 delay；接近障碍减速、左右查看择路、死路掉头。

- 在线运行：<https://wokwi.com/projects/484563779606477825>
- 编译：`bash ../../scripts/compile_check.sh . arduino:avr:uno "Servo" "LiquidCrystal I2C"`
- 结构说明：三个文件头部注释有完整接线表与设计要点
