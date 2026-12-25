#!/usr/bin/env python3
"""Dump PE import modules and named exports with RVAs using GNU objdump."""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("dll", type=Path, help="Windows PE DLL to inspect")
    parser.add_argument("-o", "--output", type=Path)
    args = parser.parse_args()

    if not args.dll.is_file():
        parser.error(f"file not found: {args.dll}")

    try:
        text = subprocess.check_output(
            ["objdump", "-p", str(args.dll)],
            text=True,
            errors="replace",
        )
    except (FileNotFoundError, subprocess.CalledProcessError) as exc:
        print(f"objdump failed: {exc}", file=sys.stderr)
        return 2

    image_base_match = re.search(r"ImageBase\s+([0-9a-fA-F]+)", text)
    image_base = int(image_base_match.group(1), 16) if image_base_match else 0

    rvas: dict[int, int] = {}
    for match in re.finditer(
        r"^\s*\[\s*(\d+)\] \+base\[\s*\d+\] "
        r"([0-9a-fA-F]{8}) Export RVA$",
        text,
        re.MULTILINE,
    ):
        rvas[int(match.group(1))] = int(match.group(2), 16)

    names: dict[int, str] = {}
    for match in re.finditer(
        r"^\s*\[\s*(\d+)\] \+base\[\s*\d+\] "
        r"\s*[0-9a-fA-F]+ (\S+)$",
        text,
        re.MULTILINE,
    ):
        names[int(match.group(1))] = match.group(2)

    imports = re.findall(r"\bDLL Name: (\S+)", text)
    lines = [
        f"# PE export report: {args.dll.name}",
        "",
        f"Image base: 0x{image_base:08x}",
        f"Named exports: {sum(1 for index in names if index in rvas)}",
        "",
        "## Imported DLLs",
        "",
    ]
    lines.extend(f"- {name}" for name in imports)
    lines += ["", "## Named exports", "", "| RVA | VA | Name |", "|---:|---:|---|"]
    for index, name in sorted(names.items(), key=lambda item: rvas.get(item[0], 0)):
        if index not in rvas:
            continue
        rva = rvas[index]
        lines.append(f"| 0x{rva:08x} | 0x{image_base + rva:08x} | `{name}` |")

    output = "\n".join(lines) + "\n"
    if args.output:
        args.output.write_text(output, encoding="utf-8")
    else:
        print(output, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
