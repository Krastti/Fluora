# Сборка и тестирование

Нужны CMake 3.20 или новее, Ninja и компилятор C++20. Для MSVC используйте терминал разработчика Visual Studio. Для GUI дополнительно нужны Qt 6.2 или новее с Widgets и Concurrent. GoogleTest нужен только для тестов: CMake находит системную установку или загружает его.

Все команды выполняются из корня репозитория. Пресеты хранятся в [CMakePresets.json](../../CMakePresets.json) формата 2, совместимого с CMake 3.20.

## Подготовка окружения

| ОС | Компилятор и окружение | Инструменты сборки |
|---|---|---|
| Linux | GCC или Clang с поддержкой C++20 | CMake 3.20+ и Ninja в `PATH` |
| macOS | GCC из Homebrew для полного набора библиотек и тестов | CMake 3.20+ и Ninja в `PATH` |
| Windows | MSVC из Visual Studio Build Tools в Developer PowerShell либо MinGW в `PATH` | CMake 3.20+ и Ninja в `PATH` |

В macOS для полной сборки CI использует GCC из Homebrew. Перед первой конфигурацией можно задать его через `CC` и `CXX`, указав установленные исполняемые файлы `gcc-<версия>` и `g++-<версия>`. Системная libc++ некоторых версий Xcode не предоставляет `std::from_chars` для вещественных чисел, который используется в сериализации множеств.

Ninja — переносимый генератор, а не зависимость от Linux. Пресеты не выбирают конкретный компилятор и не содержат `/tmp`, `$HOME` или путей к SDK. CMake использует доступное окружение; `CMAKE_C_COMPILER` и `CMAKE_CXX_COMPILER` при необходимости задаются при первой конфигурации. Qt должен соответствовать используемому компилятору и архитектуре.

Команды `cmake --preset`, `cmake --build --preset` и `ctest --preset` ниже одинаковы для всех трёх ОС. Различаются подготовка окружения, запуск исполняемого файла и настройка `PATH`; примеры даны отдельно в [README CLI](../../apps/fluora_cli/README.md).

| Пресет | Сборка | GUI | Тесты | Каталог |
|---|---|---|---|---|
| `cli` | Release, только `FluoraCpp` | Нет | Нет | `build/cli` |
| `tests` | Release, библиотеки, CLI и тесты | Нет | Да | `build/tests` |
| `debug` | Debug, библиотеки, CLI и тесты | Нет | Да | `build/debug` |
| `gui` | Release, три графических приложения | Да | Нет | `build/gui` |

## CLI

```sh
cmake --preset cli
cmake --build --preset cli
```

Запуск и установка описаны в [README CLI](../../apps/fluora_cli/README.md).

## Сборка и тесты

```sh
cmake --preset tests
cmake --build --preset tests
ctest --preset tests
```

Для Debug замените `tests` на `debug` во всех трёх командах. После изменения исходников достаточно повторить сборку и тесты. Пресеты сборки задают два параллельных задания; число можно изменить через `--parallel`.

Для проверки только интерпретатора:

```sh
cmake --preset tests
cmake --build --preset tests --target InterpreterTests
ctest --preset tests -L Interpreter
```

## Бенчмарки

Замеры собираются отдельно и не входят в обычный CTest:

```sh
cmake --preset tests
cmake --build --preset tests --target InterpreterBenchmarks DictionaryBenchmarks
./build/tests/Interpreter/tests/benchmarks/InterpreterBenchmarks
./build/tests/DictionaryBenchmarks
```

Команды запуска выше предназначены для Bash/Zsh в Linux и macOS. В Windows, PowerShell:

```powershell
.\build\tests\Interpreter\tests\benchmarks\InterpreterBenchmarks.exe
.\build\tests\DictionaryBenchmarks.exe
```

## Графические приложения

```sh
cmake --preset gui
cmake --build --preset gui
```

Для поиска Qt при необходимости передайте `-DCMAKE_PREFIX_PATH=<каталог-Qt>` при конфигурации. Команды запуска находятся в [README приложений](../../apps/README.md#графические-приложения). Для существующих GUI-тестов включите `-DBUILD_TESTING=ON` при конфигурации, затем соберите `GuiTests` и `MiniLangGuiTests` явно и выполните `ctest --test-dir build/gui -L GUI --output-on-failure`.

## Локальные настройки

`CMakeUserPresets.json` предназначен для локальных путей и настроек и исключён из Git. В нём можно создать собственный пресет, наследующий проектный. Общие пресеты не устанавливают CLI автоматически: `FLUORA_AUTO_INSTALL=OFF`.

Если Ninja не установлен или нужен другой генератор, обычные команды CMake остаются доступны. CMake выберет доступный генератор по умолчанию:

```sh
cmake -S . -B build/native -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_TESTING=OFF
cmake --build build/native --config Release --target FluoraCpp --parallel 2
```

Для Visual Studio и других многоконфигурационных генераторов `--config Release` выбирает конфигурацию; бинарник CLI будет в `build/native/Interpreter/Release`. У одноконфигурационных генераторов конфигурация задаётся через `CMAKE_BUILD_TYPE`, а бинарник находится в `build/native/Interpreter`. При смене генератора или компилятора используйте отдельный каталог сборки. Свои варианты можно оформить в `CMakeUserPresets.json`.

## CI и релизы

Обычный CI настраивает сборку и тесты через `tests` в Linux, macOS и Windows. Проверки санитайзеров и Valgrind используют `debug` в Linux. Release workflow собирает `InterpreterTests` через `tests`, запускает проверки интерпретатора и передаёт `build/tests` упаковщику [package_cli.py](../../tools/release/package_cli.py).

Релизные архивы собираются для Linux x86_64, macOS 13.3+ на Apple Silicon и Windows x86_64. Архивы, контрольные суммы SHA-256 и журналы тестов доступны в артефактах запуска. Для тегов `v*` workflow также публикует архивы и контрольные суммы в GitHub Releases после успешной сборки на всех платформах.
