#!/usr/bin/env python3
"""抓取 Wokwi 项目的全部文件（sketch.ino / diagram.json / libraries.txt）。

用法:
    python3 fetch_project.py <项目URL或ID> [输出目录]

示例:
    python3 fetch_project.py https://wokwi.com/projects/481361322246353921 ./out
    python3 fetch_project.py 481361322246353921

输出目录默认: ./wokwi-project-<id>/
"""
import json
import re
import sys
import urllib.request
from pathlib import Path

UA = ("Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 "
      "(KHTML, like Gecko) Chrome/124.0 Safari/537.36")


def fetch_page(project_id: str) -> str:
    url = f"https://wokwi.com/projects/{project_id}"
    req = urllib.request.Request(url, headers={"User-Agent": UA})
    with urllib.request.urlopen(req, timeout=30) as r:
        return r.read().decode("utf-8", errors="ignore")


def unescape_js(raw: str) -> str:
    """把 RSC 载荷里的 JS 字符串转义还原。"""
    out = []
    i = 0
    n = len(raw)
    while i < n:
        c = raw[i]
        if c == "\\" and i + 1 < n:
            d = raw[i + 1]
            if d == "n":
                out.append("\n"); i += 2
            elif d == "t":
                out.append("\t"); i += 2
            elif d == "u" and i + 5 < n:
                try:
                    out.append(chr(int(raw[i + 2:i + 6], 16))); i += 6
                except ValueError:
                    out.append(c); i += 1
            elif d == "\\":
                out.append("\\"); i += 2
            else:
                out.append(d); i += 2
        else:
            out.append(c); i += 1
    return "".join(out)


def extract_files(html: str) -> dict:
    """解析页面内嵌的项目数据，返回 {文件名: 内容}。"""
    # 1) 文件名 -> 内容：要么是引用 id（"content":"$52"），要么内联 JSON 字符串
    #    只认带扩展名的文件名，避免误抓 <meta name content> 之类的 RSC 记录
    files = {}
    file_pat = r'\\"name\\":\\"([^\\"]+\.[A-Za-z0-9]{1,8})\\",\\"content\\":'
    refs = []
    for m in re.finditer(file_pat, html):
        name, rest = m.group(1), html[m.end():]
        if rest.startswith('\\"'):
            body = rest[2:]
            end = re.search(r'(?<!\\)\\"', body)
            # 内联字符串比 T 块多一层转义，需要解码两遍
            val = unescape_js(unescape_js(body[:end.start()] if end else body))
            if val.startswith("$") and val[1:].isdigit():
                refs.append((name, val[1:]))
            else:
                files[name] = val
    if not files and not refs:
        raise RuntimeError("页面中未找到项目文件（可能是私有项目或已删除）")

    # 2) 每个 id 对应一段 RSC 字符串块：<id>:T<hash>,<转义后的正文>
    #    按引用 id 精确定位（块前不一定有换行分隔符，可能直接紧跟 "}"）
    #    载荷里的换行是字面量 "\n"（反斜杠+n 两个字符），不是真实换行符
    chunks = {}
    for _, cid in refs:
        m = re.search(cid + r":T[0-9a-f]+,", html)
        if not m:
            continue
        start = m.end()
        # 块边界有两种：字面量\n + 记录id + 冒号；或紧贴的 <数字>:T<十六进制>,（下一块无换行分隔）
        end_m = re.search(r"\\n[A-Za-z0-9]+:|\d+:T[0-9a-f]+,", html[start:])
        end = start + (end_m.start() if end_m else len(html) - start)
        chunks[cid] = html[start:end]

    for name, cid in refs:
        if cid not in chunks:
            raise RuntimeError(f"未找到 {name} 的正文块 (id={cid})")
        files[name] = unescape_js(chunks[cid])
    return files


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 1
    target = sys.argv[1].rstrip("/").split("/")[-1]
    if not target.isdigit():
        print("无法识别项目 ID:", target)
        return 1

    outdir = Path(sys.argv[2]) if len(sys.argv) > 2 else Path(f"wokwi-project-{target}")
    outdir.mkdir(parents=True, exist_ok=True)

    files = extract_files(fetch_page(target))
    for name, content in files.items():
        safe = Path(name).name
        (outdir / safe).write_text(content, encoding="utf-8")
        print(f"  ✓ {safe:<16} {len(content):>6} 字节")

    # 基本校验
    if "diagram.json" in files:
        try:
            d = json.loads(files["diagram.json"])
            print(f"  电路校验通过: {len(d.get('parts', []))} 个元件, "
                  f"{len(d.get('connections', []))} 条连线")
        except json.JSONDecodeError as e:
            print("  ! diagram.json 解析失败:", e)

    ino = next((n for n in files if n.endswith(".ino")), None)
    if ino:
        src = files[ino]
        bal = src.count("{") - src.count("}")
        tail_ok = src.rstrip().endswith("}")
        print(f"  代码校验: 括号差 {bal} ({'OK' if bal == 0 else '!!'}), "
              f"结尾完整 ({'OK' if tail_ok else '!!'})")
        if bal or not tail_ok:
            print("  ! sketch 可能被截断，请用 web_reader 复核")

    print("输出目录:", outdir.resolve())
    return 0


if __name__ == "__main__":
    sys.exit(main())
