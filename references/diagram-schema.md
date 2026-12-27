# diagram.json 结构（Wokwi 电路文件）

```json
{
  "version": 1,
  "author": "名字",
  "editor": "wokwi",
  "parts": [
    { "type": "wokwi-arduino-uno", "id": "uno", "top": 160, "left": 0, "attrs": {} },
    { "type": "wokwi-ili9341", "id": "lcd", "top": -20, "left": 330, "rotate": 90, "attrs": {} },
    { "type": "wokwi-buzzer", "id": "buzzer", "top": 20, "left": 0, "attrs": { "volume": "0.08" } },
    { "type": "wokwi-pushbutton", "id": "p1p", "top": 460, "left": -70,
      "attrs": { "color": "red", "label": "P1 PUNCH" } }
  ],
  "connections": [
    ["lcd:VCC", "uno:5V", "red", []],
    ["p1p:2.l", "uno:2", "red", []],
    ["p1p:1.l", "uno:GND.3", "black", []]
  ]
}
```

## 规则

- `parts[]`：`type` 必须是 Wokwi 零件目录里的全名（见 parts-catalog.md）；`id` 唯一且简短；
  `top/left` 为像素坐标，可为负；`rotate` 可选 0/90/180/270；`attrs` 可选。
- `connections[]`：`["<元件id>:<引脚名>", "<元件id>:<引脚名>", "<颜色>", []]`，第四项保留空数组。
  引脚名**必须精确匹配**，写错会报 "Could not find pin"。
- 颜色名：red/black/orange/yellow/green/blue/purple/cyan/gold/grey/white/pink/brown。
- 同一板子的 GND 有多个（`GND.1` `GND.2` `GND.3`），可以分散接，不要把所有线挤一个孔。
- 元件摆放留足间距（≥80px），按钮一排 90px 间隔；屏幕/主板放上方，输入设备放下方。
- 新建零件连线前，先在 `fetch_project.py` 抓下来的项目或 Wokwi 文档确认引脚名，不要猜。

## 常用 attrs

| 零件 | attrs |
|---|---|
| wokwi-pushbutton | `color`、`label`（显示在按钮下方） |
| wokwi-analog-joystick | `color`（red/blue/green…） |
| wokwi-buzzer | `volume`（0~1） |
| wokwi-led | `color`、`label` |
| wokwi-resistor | `value`（如 "10k"） |
| wokwi-lcd1602 / lcd2004 | `pins`（16 或 I2C 模式） |
| wokwi-arduino-uno | （无常用属性） |
| wokwi-esp32-devkit-v1 | （无常用属性） |

## 校验

抓取脚本会自动 `json.loads`。手写后至少跑一遍：

```bash
python3 -c "import json;d=json.load(open('diagram.json'));print(len(d['parts']),len(d['connections']))"
```
再检查每条连线的两端 `id` 都在 `parts` 里。
