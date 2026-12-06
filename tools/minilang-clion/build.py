#!/usr/bin/env python3
"""Сборка ZIP по локальному SDK: python3 build.py --ide /path/to/clion."""

import argparse
import io
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile


def main():
  parser = argparse.ArgumentParser(description=__doc__)
  parser.add_argument("--ide", default=os.environ.get("CLION_HOME"),
                      help="Каталог CLion с product-info.json (или переменная CLION_HOME)")
  parser.add_argument("--output", type=Path, default=Path("/tmp/ds-build/minilang-clion"))
  args = parser.parse_args()
  if not args.ide:
    parser.error("Укажите --ide или CLION_HOME")
  ide = Path(args.ide).expanduser().resolve()
  info = json.loads((ide / "product-info.json").read_text())
  branch = info["buildNumber"].split(".")[0]
  if branch != "263":
    parser.error("Эта версия плагина рассчитана на SDK 263 (CLion 2026.3)")
  root = Path(__file__).resolve().parent
  javac = ide / "jbr/bin/javac"
  if not javac.is_file():
    javac = shutil.which("javac")
  if not javac:
    parser.error("Нужен JDK 25 с javac")
  sources = sorted((root / "src/main/java").rglob("*.java"))
  args.output.mkdir(parents=True, exist_ok=True)
  with tempfile.TemporaryDirectory(prefix="minilang-plugin-", dir=args.output) as work:
    classes = Path(work) / "classes"
    classes.mkdir()
    subprocess.run([str(javac), "--release", "25", "-encoding", "UTF-8", "-classpath",
                    str(ide / "lib/*"), "-d", str(classes), *map(str, sources)], check=True)
    jar = io.BytesIO()
    with zipfile.ZipFile(jar, "w", zipfile.ZIP_DEFLATED) as archive:
      for base in (classes, root / "src/main/resources"):
        for file in sorted(base.rglob("*")):
          if file.is_file():
            archive.write(file, file.relative_to(base).as_posix())
    output = args.output / "minilang-clion-0.1.0.zip"
    with zipfile.ZipFile(output, "w", zipfile.ZIP_DEFLATED) as archive:
      archive.writestr("minilang/lib/minilang-0.1.0.jar", jar.getvalue())
  print(f"SDK: {info['name']} {info['version']} ({info['buildNumber']})")
  print(f"ZIP: {output.resolve()}")


if __name__ == "__main__":
  main()
