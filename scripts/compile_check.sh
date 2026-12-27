#!/usr/bin/env bash
# Wokwi 项目编译检查：自动准备 arduino-cli 工具链，编译指定的 sketch 目录。
#
# 用法:  compile_check.sh <含 sketch.ino 的目录> [FQBN] [库1 库2 ...]
#   FQBN 默认 arduino:avr:uno；ESP32 用 esp32:esp32:dev
# 示例:
#   compile_check.sh ./my-proj
#   compile_check.sh ./my-proj arduino:avr:uno "Servo" "LiquidCrystal I2C"
#   compile_check.sh ./my-proj esp32:esp32:dev "Adafruit GFX Library" "Adafruit ILI9341"
#   需要联网：首次运行下载 arduino-cli (~56MB) 并安装对应 core / 库
set -euo pipefail

DIR="${1:?用法: compile_check.sh <sketch目录> [FQBN] [库名...]}"
FQBN="${2:-arduino:avr:uno}"
shift $(( $# > 1 ? 2 : 1 ))
LIBS=("$@")

export ARDUINO_DIRECTORIES_DATA=/tmp/arduino-data
export ARDUINO_DIRECTORIES_DOWNLOADS=/tmp/arduino-dl
export ARDUINO_DIRECTORIES_USER=/tmp/arduino-user
CLI=/tmp/arduino-cli

if [ ! -x "$CLI" ]; then
  echo "下载 arduino-cli ..." >&2
  curl -sL -o /tmp/cli.tgz \
    https://downloads.arduino.cc/arduino-cli/arduino-cli_latest_Linux_64bit.tar.gz
  tar -xzf /tmp/cli.tgz -C /tmp
  "$CLI" core update-index >/dev/null
fi

# 按需安装 core（平台索引：esp32 需额外索引）
case "$FQBN" in
  esp32:*) "$CLI" core update-index --additional-urls \
            https://espressif.github.io/arduino-esp32/package_esp32_index.json >/dev/null
           "$CLI" core install esp32:esp32 \
            --additional-urls https://espressif.github.io/arduino-esp32/package_esp32_index.json >/dev/null ;;
  *) CORE="$(cut -d: -f1,2 <<<"$FQBN")"     # arduino:avr:uno → arduino:avr
     "$CLI" core install "$CORE" >/dev/null ;;
esac

for lib in "${LIBS[@]}"; do
  "$CLI" lib install "$lib" >/dev/null 2>&1 || true
done

# arduino-cli 要求目录名与 .ino 同名，Wokwi 固定叫 sketch.ino → 复制到临时目录 sketch/
WORK="$(mktemp -d /tmp/wokwi-cc-XXXXXX)/sketch"
mkdir -p "$WORK"
cp "$DIR"/*.ino "$WORK"/ 2>/dev/null || { echo "目录里没有 .ino 文件: $DIR" >&2; exit 1; }
for extra in "$DIR"/*.h "$DIR"/*.cpp "$DIR"/*.c; do [ -f "$extra" ] && cp "$extra" "$WORK"/; done

"$CLI" compile -b "$FQBN" --warnings default "$WORK"
rm -rf "$(dirname "$WORK")"
