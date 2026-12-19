# Приложения

Все команды выполняются из корня репозитория. Требования и параметры описаны в [руководстве по сборке](../docs/build/README.md).

## Консольный интерпретатор

[Fluora CLI](fluora_cli/README.md) выполняет программы `.flu` и устанавливается как команда `fluora`.

## Графические приложения

Нужны Qt 6.2 или новее с Widgets и Concurrent и графическая сессия.

```sh
cmake --preset gui
cmake --build --preset gui
```

| Приложение | Назначение | Запуск в Linux и macOS |
|---|---|---|
| `DataStructuresGui` | Индексы текста и записей, графы и кратчайшие пути | `./build/gui/DataStructuresGui` |
| `TreesGui` | Деревья и сравнение операций над ними | `./build/gui/TreesGui` |

В Windows, PowerShell:

```powershell
.\build\gui\DataStructuresGui.exe
.\build\gui\TreesGui.exe
```

Пресет `gui` собирает оба приложения без GoogleTest.
