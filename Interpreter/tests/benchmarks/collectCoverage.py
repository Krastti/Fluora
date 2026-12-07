#!/usr/bin/env python3
"""Сводка gcov для бенчмарков; запуск: python3 collectCoverage.py <каталог-сборки>.

Сборка должна использовать --coverage, а InterpreterBenchmarks нужно запустить
с MINILANG_BENCHMARK_ITERATIONS=1 MINILANG_BENCHMARK_SAMPLES=1.
Инструментированная сборка служит для проверки покрытия, её время не сравнивается
с результатами обычной Release-сборки.
"""

import argparse
import gzip
import json
from pathlib import Path
import subprocess
import tempfile


def collect(build):
    objects = build / "Interpreter/CMakeFiles/MiniLangCore.dir/sources"
    notes = sorted(objects.rglob("*.gcno"))
    if not notes:
        raise RuntimeError("В сборке MiniLangCore нет файлов gcov; добавьте --coverage")
    results = []
    with tempfile.TemporaryDirectory(prefix="minilang-benchmark-gcov-") as temporary:
        destination = Path(temporary)
        for note in notes:
            if not note.with_suffix(".gcda").exists():
                raise RuntimeError(f"Нет результатов запуска для {note}")
            subprocess.run(["gcov", "--json-format", "-b", "-c", str(note)],
                           cwd=destination, check=True, stdout=subprocess.DEVNULL)
        for path in sorted(destination.glob("*.gcov.json.gz")):
            data = json.loads(gzip.decompress(path.read_bytes()))
            for source in data["files"]:
                normalized = source["file"].replace("\\", "/")
                if "/Interpreter/sources/" not in normalized:
                    continue
                lines = source["lines"]
                functions = source["functions"]
                branches = [branch for line in lines for branch in line["branches"]]
                results.append({
                    "module": normalized.split("/Interpreter/sources/", 1)[1],
                    "lines": len(lines),
                    "covered_lines": sum(line["count"] > 0 for line in lines),
                    "functions": len(functions),
                    "covered_functions": sum(item["execution_count"] > 0 for item in functions),
                    "branches": len(branches),
                    "covered_branches": sum(branch["count"] > 0 for branch in branches),
                    "missing_lines": [line["line_number"] for line in lines if line["count"] == 0],
                    "missing_functions": [item["demangled_name"] for item in functions if item["execution_count"] == 0],
                })
    return sorted(results, key=lambda item: item["module"])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("build", type=Path)
    parser.add_argument("--output", type=Path)
    arguments = parser.parse_args()
    results = collect(arguments.build.resolve())
    for item in results:
        print(f'{item["module"]}: '
              f'{item["covered_functions"]}/{item["functions"]} функций; '
              f'{item["covered_lines"]}/{item["lines"]} строк; '
              f'{item["covered_branches"]}/{item["branches"]} ветвей')
    for key in ("functions", "lines", "branches"):
        total = sum(item[key] for item in results)
        covered = sum(item["covered_" + key] for item in results)
        print(f"{key}: {covered}/{total} ({100 * covered / total:.2f}%)")
    if arguments.output:
        arguments.output.write_text(json.dumps(results, ensure_ascii=False, indent=2) + "\n")


if __name__ == "__main__":
    main()
