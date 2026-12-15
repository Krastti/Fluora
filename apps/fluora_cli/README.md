# Fluora CLI

Нужны CMake 3.20 или новее, Ninja и компилятор C++20. Qt и GoogleTest не требуются. Выполняйте команды из корня репозитория.

## Сборка и запуск

Эти команды конфигурации и сборки одинаковы в Linux, macOS и Windows:

```text
cmake --preset cli
cmake --build --preset cli
```

Запуск в Linux и macOS, из Bash или Zsh:

```sh
./build/cli/Interpreter/FluoraCpp examples/fluora/main.flu
```

Запуск в Windows, из PowerShell:

```powershell
.\build\cli\Interpreter\FluoraCpp.exe examples/fluora/main.flu
```

Пример вызывает функцию `printHello()` и выводит `Hello`. Передайте путь к своей программе вместо `examples/fluora/main.flu`. Для MSVC используйте Developer PowerShell или терминал с настроенным окружением Visual Studio; для MinGW компилятор должен быть доступен через `PATH`.

## Обновление команды `fluora`

Linux и macOS, Bash или Zsh:

```sh
cmake --install build/cli --prefix "$HOME/.local"
export PATH="$HOME/.local/bin:$PATH"
fluora examples/fluora/main.flu
```

Для постоянной настройки добавьте `~/.local/bin` в `PATH` своей оболочки. После изменения исходников повторите сборку и установку. В Linux и macOS для автоматической установки после сборки можно явно включить `cmake --preset cli -DFLUORA_AUTO_INSTALL=ON`; это обновляет команду в `~/.local/bin`. Вернуть обычную сборку можно повторной конфигурацией `cmake --preset cli`.

Windows, PowerShell:

```powershell
cmake --install build/cli --prefix "$env:LOCALAPPDATA/Fluora"
$env:Path = "$env:LOCALAPPDATA/Fluora/bin;$env:Path"
fluora.exe examples/fluora/main.flu
```

Изменение `PATH` в этих примерах действует в текущем терминале. Для постоянной настройки в Windows добавьте `%LOCALAPPDATA%\Fluora\bin` в пользовательскую переменную `PATH` через параметры системы. Установка в выбранный пользовательский каталог не требует изменения системных каталогов.

[Руководство языка](../../docs/fluora/README.md) · [Все пресеты и тесты](../../docs/build/README.md) · [Приложения](../README.md)
