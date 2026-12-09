#!/usr/bin/env python3
"""Build README.en.md from the Russian README using stable Markdown-safe replacements."""

from pathlib import Path
import re


TRANSLATIONS = {
    "Документация": "Documentation",
    "Справочник языка": "Language reference",
    "Примеры": "Examples",
    "Релизы": "Releases",
    "Участие в разработке": "Contributing",
    "участие-в-разработке": "contributing",
    "Fluora — учебный язык программирования с интерпретатором на C++": "Fluora is an educational programming language with an interpreter written in C++",
    "Этот репозиторий содержит ядро языка, консольный интерпретатор, графический редактор и документацию, а также собственные структуры данных и приложения, в которых они используются.": "This repository contains the language core, a command-line interpreter, a graphical editor, documentation, and custom data structures with applications that use them.",
    "CLI и редактор используют общее ядро `FluoraCore`. Его контейнеры, деревья, таблицы и умные указатели реализованы в этом же репозитории.": "The CLI and editor share the `FluoraCore` library. Its containers, trees, maps, and smart pointers are implemented in this repository.",
    "## Установка": "## Installation",
    "Архивы CLI доступны в [релизах](https://github.com/Krastti/Fluora/releases). Инструкции запуска находятся в `RUN.txt` внутри архива.": "CLI archives are available in [Releases](https://github.com/Krastti/Fluora/releases). See `RUN.txt` inside an archive for launch instructions.",
    "Для знакомства с языком начните с [руководства Fluora](docs/fluora/README.md). Правила синтаксиса и поведения описаны в [справочнике](docs/fluora/specification.md).": "To get started, read the [Fluora guide](docs/fluora/README.md). Syntax and behavior are described in the [language reference](docs/fluora/specification.md).",
    "## Сборка из исходников": "## Build from source",
    "Требования, пресеты CMake и команды проверки описаны в [руководстве по сборке](docs/build/README.md).": "Requirements, CMake presets, and verification commands are covered in the [build guide](docs/build/README.md).",
    "Запуск приложений — в [README приложений](apps/README.md).": "For running the applications, see the [applications README](apps/README.md).",
    "Установка команды `fluora` — в [README CLI](apps/fluora_cli/README.md).": "For installing the `fluora` command, see the [CLI README](apps/fluora_cli/README.md).",
    "## Документация": "## Documentation",
    "[Начало работы]": "[Getting started]",
    "[справочник языка]": "[language reference]",
    "и [примеры программ]": "and [program examples]",
    "[Учебные материалы]": "[Coursework]",
    "деревья, индексы, графы и умные указатели.": "trees, indexes, graphs, and smart pointers.",
    "## Участие в разработке": "## Contributing",
    "Ошибки и предложения можно описать в [Issues](https://github.com/Krastti/Fluora/issues), изменения — предложить через pull request. Для сообщения об ошибке приложите программу, команду запуска, ожидаемый результат и фактический вывод.": "Report bugs and propose features in [Issues](https://github.com/Krastti/Fluora/issues), and submit changes through pull requests. When reporting a bug, include a program, the command you ran, and the expected and actual output.",
    "Перед изменениями ознакомьтесь с [правилами контрибьюторов](CONTRIBUTING.md) и [правилами проекта](AGENTS.md). Для новых сообщений доступны шаблоны [ошибки]": "Before contributing, read the [contributor guidelines](CONTRIBUTING.md) and [project instructions](AGENTS.md). New reports use the [bug report]",
    " и [предложения функции]": " and [feature proposal]",
    ", а также [шаблон pull request]": ". Use the [pull request template]",
    ". В описании PR укажите поведение, затронутые компоненты и выполненные проверки.": " and describe the behavior, affected components, and checks performed.",
    "## Лицензия": "## License",
    "Проект распространяется под [лицензией MIT](LICENSE). Автор — [Krastti](https://github.com/Krastti).": "This project is distributed under the [MIT License](LICENSE). Author: [Krastti](https://github.com/Krastti).",
}


# Код, HTML и адреса ссылок сохраняются буквально при замене текста
PROTECTED = re.compile(
    r"(?m)^([ \t]*)(`{3,}|~{3,})[^\n]*\n[\s\S]*?^\1\2[ \t]*(?:\n|$)"
    r"|(`+)[^`\n]*\3|<[^>]+>|(?<=\]\()[^\n)]*(?=\))"
)


def build_english(source: str) -> str:
    protected = {}

    def mask(text: str) -> str:
        def hold(match: re.Match) -> str:
            value = match.group()
            if value not in protected:
                protected[value] = f"\x00{len(protected)}\x00"
            return protected[value]
        return PROTECTED.sub(hold, text)

    switch_ru = '<p align="center">\n  <a href="README.en.md">English</a> |\n  <b>Русский</b>\n</p>'
    switch_en = '<p align="center">\n  <b>English</b> |\n  <a href="README.md">Русский</a>\n</p>'
    if not source.startswith(switch_ru):
        raise ValueError("Missing Russian language switch at the start of README.md")
    result = mask(source[len(switch_ru):])
    for russian, english in sorted(TRANSLATIONS.items(), key=lambda item: len(item[0]), reverse=True):
        # Маскируем и образец, чтобы фразы с кодом и ссылками переводились целиком
        result = result.replace(mask(russian), mask(english))
    if re.search(r"[А-Яа-яЁё]", result):
        raise ValueError("Untranslated Russian text: update TRANSLATIONS before generating README.en.md")
    for value, marker in protected.items():
        result = result.replace(marker, value)
    # Локальный якорь меняется вместе с переведённым заголовком
    result = result.replace('](#участие-в-разработке)', '](#contributing)')
    return switch_en + result


def main() -> None:
    source = Path("README.md").read_text(encoding="utf-8")
    Path("README.en.md").write_text(build_english(source), encoding="utf-8")


if __name__ == "__main__":
    main()
