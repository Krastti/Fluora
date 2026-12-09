<p align="center">
  <picture>
    <source media="(prefers-color-scheme: dark)" srcset="docs/assets/fluora-logo-dark.png">
    <img src="docs/assets/fluora-logo.png" alt="Fluora" width="360">
  </picture>
</p>

# Fluora

[Документация](docs/fluora/README.md) · [Справочник языка](docs/fluora/specification.md) · [Примеры](examples/fluora) · [Релизы](https://github.com/Krastti/Fluora/releases) · [Участие в разработке](#участие-в-разработке)

[![CI](https://github.com/Krastti/Fluora/actions/workflows/ci.yml/badge.svg)](https://github.com/Krastti/Fluora/actions/workflows/ci.yml)
[![MIT](https://img.shields.io/badge/license-MIT-blue.svg)](LICENSE)

Fluora — учебный язык программирования с интерпретатором на C++20. Этот репозиторий содержит ядро языка, консольный интерпретатор, графический редактор и документацию, а также собственные структуры данных и приложения, в которых они используются.

В языке есть переменные и константы, функции, условия и циклы, массивы, структуры, ввод и вывод, работа с файлами и подключение библиотек.

```text
function square(value) -> value * value end

print square(7)
```

CLI и редактор используют общее ядро `FluoraCore`. Его контейнеры, деревья, таблицы и умные указатели реализованы в этом же репозитории.

## Установка

Архивы CLI доступны в [релизах](https://github.com/Krastti/Fluora/releases). Инструкции запуска находятся в `RUN.txt` внутри архива.

Для знакомства с языком начните с [руководства Fluora](docs/fluora/README.md). Правила синтаксиса и поведения описаны в [справочнике](docs/fluora/specification.md).

## Сборка из исходников

Требования, пресеты CMake и команды проверки описаны в [руководстве по сборке](docs/build/README.md). Запуск приложений — в [README приложений](apps/README.md), установка команды `fluora` — в [README CLI](apps/fluora_cli/README.md).

## Документация

- [Начало работы](docs/fluora/README.md), [справочник языка](docs/fluora/specification.md) и [примеры программ](examples/fluora).
- [Дизайн](docs/development/minilang/design.md), [архитектура](docs/development/minilang/architecture.md) и [план разработки](docs/development/minilang/implementation-plan.md).
- [Учебные материалы](docs/coursework): деревья, индексы, графы и умные указатели.

Библиотеки находятся в [`libs/`](libs), приложения — в [`apps/`](apps), общие тестовые помощники — в [`tests/support/`](tests/support). Тесты отдельных компонентов расположены рядом с их кодом.

## Участие в разработке

Ошибки и предложения можно описать в [Issues](https://github.com/Krastti/Fluora/issues), изменения — предложить через pull request. Для сообщения об ошибке приложите программу, команду запуска, ожидаемый результат и фактический вывод.

Перед изменениями ознакомьтесь с [правилами проекта](AGENTS.md). В pull request опишите поведение, затронутые компоненты и выполненные проверки.

## Лицензия

Проект распространяется под [лицензией MIT](LICENSE). Автор — [Krastti](https://github.com/Krastti).
