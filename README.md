# DataStructures

![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)
![CMake 3.20+](https://img.shields.io/badge/CMake-3.20%2B-064F8C.svg)
[![MIT License](https://img.shields.io/badge/License-MIT-green.svg)](LICENSE)

Учебный проект по структурам данных и алгоритмам на C++20. Контейнеры используются в прикладных задачах: поиске по тексту, индексах записей, работе с графами и интерпретаторе языка Fluora. Для части задач есть графические приложения на Qt 6.

[GitHub](https://github.com/Krastti/Fluora) · [Релизы](https://github.com/Krastti/Fluora/releases) · [Fluora: начало работы](Interpreter/docs/README.md) · [Справочник языка](Interpreter/docs/specification.md) · [Сборка](#сборка-и-тесты)

## Fluora

Fluora выполняет программы из файлов `.flu`. В нём есть переменные и константы, строки, условия, циклы, функции с рекурсией, массивы, структуры и подключение библиотек. Для ввода предусмотрены `readLine` и `readNumber`, для файлов — `readText` и `writeText`.

```minilang
function factorial(n) ->
  when n <= 1
    return 1
  end
  return n * factorial(n - 1)
end

print "5! = " + factorial(5)
```

Программа напечатает `5! = 120.0`. Блоки закрываются словом `end`, отдельные инструкции записываются с новой строки. Подробные правила и ограничения собраны в [справочнике](Interpreter/docs/specification.md).

### Быстрый запуск

Из корня репозитория соберите консольный интерпретатор. Нужны компилятор C++20 и CMake 3.20 или новее; Qt и GoogleTest для этого варианта не требуются.

```bash
cmake -S . -B /tmp/ds-build -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_TESTING=OFF
cmake --build /tmp/ds-build --target FluoraCpp --parallel 2
/tmp/ds-build/Interpreter/FluoraCpp Interpreter/examples/main.flu
```

Пример подключает соседний `math.flu` и выводит `2.0` — результат `sqrt(4)`. Чтобы выполнить свой код, сохраните его в файл `.flu` и передайте путь к этому файлу.

### Обновление команды `fluora`

После сборки установите CLI в пользовательский каталог:

```bash
cmake --install /tmp/ds-build --prefix "$HOME/.local"
export PATH="$HOME/.local/bin:$PATH"
command -v fluora
fluora Interpreter/examples/main.flu
```

Установка создаёт `~/.local/bin/fluora`. Прежнюю команду `mini` при миграции удалите вручную, если она больше не нужна; существующие исходники переименуйте из `.mini` в `.flu` и обновите пути `using`. Для постоянной настройки добавьте `~/.local/bin` в `PATH` оболочки. После изменения исходников повторите сборку и установку. При желании включите `-DFLUORA_AUTO_INSTALL=ON`: тогда сборка CLI сама обновит команду в этом каталоге.

Другие примеры, описание библиотек и работа с редактором — в [README Fluora](Interpreter/docs/README.md).

## Что находится в репозитории

| Каталог | Содержание |
|---|---|
| `DataStructures/` | Массивы, последовательности, стек, таблицы, графы и другие структуры, а также их тесты |
| `Labs/` | Лабораторные работы по деревьям, индексам, кратчайшим путям и умным указателям |
| `Interpreter/` | Лексер, парсер, AST, загрузчик библиотек, исполнитель Fluora, примеры и тесты |
| `GUI/` | Графические приложения и виджеты на Qt 6 |
| `docs/development/minilang/` | Дизайн и архитектура интерпретатора |
| `tools/minilang-clion/` | Исходники плагина поддержки Fluora для CLion |

В основе интерпретатора — собственные `Array`, `Map`, `Stack`, `Optional` и умные указатели. CLI и редактор используют одно ядро `FluoraCore`.

## Сборка и тесты

Для консольной сборки с тестами:

```bash
cmake -S . -B /tmp/ds-build -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_TESTING=ON
cmake --build /tmp/ds-build --parallel 2
ctest --test-dir /tmp/ds-build --output-on-failure
```

CMake использует установленный GoogleTest или загружает его при конфигурации. Для проверки только Fluora достаточно собрать цель `InterpreterTests` и запустить CTest с `-L Interpreter`. Если тесты не нужны, задайте `-DBUILD_TESTING=OFF`.

### Графические приложения

Дополнительно нужны Qt 6 Widgets и Concurrent. Например, в Ubuntu зависимости можно установить через `sudo apt install build-essential cmake qt6-base-dev libgtest-dev`.

```bash
cmake -S . -B /tmp/ds-build -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=ON -DBUILD_TESTING=ON
cmake --build /tmp/ds-build --parallel 2
/tmp/ds-build/DataStructuresGui
/tmp/ds-build/Interpreter/FluoraGui
```

Команды запускают два отдельных приложения; для них нужна графическая сессия. `DataStructuresGui` позволяет построить алфавитный указатель по TXT, искать записи о людях и сравнивать алгоритмы кратчайшего пути на графе. `FluoraGui` показывает исходный код, токены, AST, трассу и вывод программы, поддерживает пошаговое выполнение. GUI-тесты в CTest используют Qt offscreen.

## Документация

- [Fluora: сборка, запуск и примеры](Interpreter/docs/README.md)
- [Справочник Fluora](Interpreter/docs/specification.md)
- [Дизайн интерпретатора](docs/development/minilang/design.md) и [архитектура](docs/development/minilang/architecture.md)
- [Умные указатели](Labs/SmartPointers/docs/Дизайн-Умных-Указателей.md)
- [Индексация и поиск](Labs/SecondLab/docs/design.md)
- [Кратчайшие пути](Labs/ThirdLab/docs/design.md)

## Автор и лицензия

Автор — [@Krastti](https://github.com/Krastti). Проект распространяется под [лицензией MIT](LICENSE).
