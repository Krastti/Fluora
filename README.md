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

Нужны компилятор с поддержкой C++20 и CMake 3.20 или новее. Выполните из корня репозитория:

```sh
cmake -S . -B /tmp/ds-build -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_TESTING=OFF
cmake --build /tmp/ds-build --target FluoraCpp --parallel 2
/tmp/ds-build/Interpreter/FluoraCpp examples/fluora/main.flu
```

Пример читает строку и выводит её обратно. Qt и GoogleTest для этой сборки не требуются. Команды приведены для Linux; при многоконфигурационной сборке используйте `--config Release` и соответствующий каталог конфигурации.

### Обновление команды `fluora`

Чтобы установить собранный CLI в пользовательский каталог Linux:

```sh
cmake --install /tmp/ds-build --prefix "$HOME/.local"
export PATH="$HOME/.local/bin:$PATH"
fluora examples/fluora/main.flu
```

После изменения исходников повторите сборку и установку. Дополнительные варианты описаны в [руководстве](docs/fluora/README.md).

### Графические приложения

Для GUI нужны Qt 6.2 или новее с модулями Widgets и Concurrent. Включите `-DBUILD_GUI=ON` при конфигурации и соберите нужную цель:

- `FluoraGui` — редактор с просмотром токенов, AST, трассы и пошаговым выполнением; бинарник находится в `Interpreter/` каталога сборки.
- `DataStructuresGui` — индексы текста и записей, визуализация графов и кратчайших путей.
- `TreesGui` — визуализация деревьев и сравнение операций над ними.

Для запуска нужна графическая сессия. Бинарники `DataStructuresGui` и `TreesGui` находятся в корне каталога сборки.

## Сборка и тесты

```sh
cmake -S . -B /tmp/ds-build -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_TESTING=ON
cmake --build /tmp/ds-build --parallel 2
ctest --test-dir /tmp/ds-build --output-on-failure
```

CMake использует установленный GoogleTest или загружает его при конфигурации. Для проверки только интерпретатора соберите `InterpreterTests` и запустите CTest с `-L Interpreter`. Бенчмарки `InterpreterBenchmarks` и `DictionaryBenchmarks` собираются отдельно и не входят в обычный CTest.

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
