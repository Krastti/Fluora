# Нативные библиотеки Fluora

Нативная библиотека — скомпилированный модуль, который предоставляет функции программе Fluora. Подключение выполняется через `using native`, а вызов выглядит как обычный вызов функции:

```minilang
using native "./native_math.so"
print nativeSquare(3)
```

Результат — `9.0`. Готовый пример находится в [examples/fluora/native](../../examples/fluora/native). Внутреннее устройство описано в [документе об архитектуре native](../development/fluora/native-libraries.md).

## Сборка и запуск готового примера

Нужны CMake 3.20 или новее и компилятор C++20. Библиотека использует только публичный [plugin.h](../../libs/fluora/include/fluora/native/plugin.h), без линковки с `FluoraCore` и без Qt.

Выполните из корня репозитория:

```sh
cmake -S . -B /tmp/ds-build -DCMAKE_BUILD_TYPE=Release -DBUILD_GUI=OFF -DBUILD_TESTING=OFF
cmake --build /tmp/ds-build --target FluoraCpp --parallel 2
cmake -S examples/fluora/native -B /tmp/ds-build/native-example -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF
cmake --build /tmp/ds-build/native-example --config Release --parallel 2
/tmp/ds-build/Interpreter/FluoraCpp /tmp/ds-build/native-example/nativeSquare.flu
```

Последняя команда рассчитана на Linux. При другом генераторе или ОС используйте фактический путь к собранному CLI; на Windows исполняемый файл имеет расширение `.exe`.

CMake примера создаёт библиотеку `native_math` и копию `nativeSquare.flu` рядом с ней. В копии программы подставляется `CMAKE_SHARED_MODULE_SUFFIX` текущей платформы. Поэтому запускайте файл из каталога сборки: исходный `.flu` в репозитории содержит Linux-имя `native_math.so`, а библиотека собирается вне исходников. При переносе примера положите библиотеку и `.flu` рядом.

## Правила подключения

```minilang
using "./math.flu"
using native "./native_math.so"
print nativeSquare(square(2))
```

`native` — зарезервированное ключевое слово, которому соответствует отдельный токен лексера `Native`. Его нельзя использовать как имя переменной, параметра, функции, структуры или поля. Регистр имеет значение: `Native`, а также более длинные имена `nativeSquare`, `native1` и `_native` остаются допустимыми идентификаторами.

Все директивы `using` должны находиться перед объявлениями и исполняемыми инструкциями файла. Путь задаётся непустой строкой в двойных кавычках. Обычный `using` читает исходник Fluora; `using native` передаёт файл системному загрузчику библиотек. Расширение само по себе не выбирает вид подключения.

Относительный путь отсчитывается от файла с директивой, в том числе если это подключённая `.flu`-библиотека. Текущий рабочий каталог CLI на этот расчёт не влияет. При загрузке текста без файла в C++ задайте `LoadContext::baseDirectory`. Абсолютные пути также допустимы.

Один канонический путь native-модуля загружается один раз за подготовку программы. Все экспортированные функции попадают в общий реестр, без пространства имён по имени библиотеки. Повторы имён между модулями, совпадения с функциями и структурами Fluora, а также с `readLine`, `readNumber`, `readText` и `writeText` отклоняются.

## Создание nativeSquare

Создайте C++-файл с callback, таблицей функций и экспортируемой точкой входа. Полный исходник [nativeMath.cpp](../../examples/fluora/native/nativeMath.cpp):

```cpp
#include "fluora/native/plugin.h"

#include <cstddef>

namespace {
int FLUORA_NATIVE_CALL nativeSquare(const FluoraNativeValue* arguments, const std::size_t count,
                                   FluoraNativeValue* result, FluoraNativeString* error) {
  if (!result || !error) return 1;
  *error = {};
  if (count != 1 || !arguments) {
    constexpr char message[] = "nativeSquare expects one argument";
    // Литерал живёт до выгрузки модуля, поэтому хост успеет скопировать сообщение
    *error = {.data = "nativeSquare expects one argument", .size = sizeof(message) - 1};
    return 1;
  }
  if (arguments[0].type != FLUORA_NATIVE_NUMBER) {
    constexpr char message[] = "nativeSquare expects a number";
    *error = {.data = "nativeSquare expects a number", .size = sizeof(message) - 1};
    return 1;
  }
  *result = {};
  result->type = FLUORA_NATIVE_NUMBER;
  result->number = arguments[0].number * arguments[0].number;
  return 0;
}

constexpr FluoraNativeFunction functions[] = {{.name = "nativeSquare", .arity = 1, .invoke = nativeSquare}};
const FluoraNativePlugin plugin = {.version = 1, .size = sizeof(FluoraNativePlugin), .count = 1, .functions = functions};
}

extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInitV1() {
  return &plugin;
}
```

`nativeSquare` принимает один числовой аргумент. Хост проверяет арность до вычисления аргументов; callback дополнительно проверяет арность и тип для самостоятельного использования через ABI. Результат записывается в `*result`, возврат `0` сообщает об успехе. При ошибке callback возвращает ненулевой статус и заполняет `*error`.

Имя callback в C++ может отличаться от имени в языке. Именно поле `FluoraNativeFunction::name` делает функцию доступной как `nativeSquare`. Чтобы добавить ещё одну функцию, добавьте callback и запись в таблицу, затем обновите `count`.

Точка входа должна называться точно `fluoraPluginInitV1`, иметь C linkage и calling convention `FLUORA_NATIVE_CALL`. Макрос `FLUORA_NATIVE_EXPORT` делает её видимой загрузчику. Описатель и таблица функций в примере имеют статическое время жизни.

## Сборка своей библиотеки

За основу возьмите [CMakeLists.txt примера](../../examples/fluora/native/CMakeLists.txt). Минимальная цель:

```cmake
cmake_minimum_required(VERSION 3.20)
project(MyNativeMath LANGUAGES CXX)

add_library(NativeMath MODULE nativeMath.cpp)
target_compile_features(NativeMath PRIVATE cxx_std_20)
target_include_directories(NativeMath PRIVATE "${FLUORA_INCLUDE_DIR}")
set_target_properties(NativeMath PROPERTIES PREFIX "" OUTPUT_NAME "native_math")
```

`FLUORA_INCLUDE_DIR` задайте при конфигурации как путь к `libs/fluora/include` вашего checkout. Скопируйте `.flu` рядом с модулем и укажите в `using native` фактическое имя файла. Linux использует `.so`, Windows — `.dll`; на macOS берите расширение из результата CMake для цели `MODULE`, не подставляйте `.dylib` автоматически.

## Контракт ABI v1

| Элемент | Смысл |
|---|---|
| `FluoraNativePlugin.version` | Для текущего хоста — `1` |
| `size` | `sizeof(FluoraNativePlugin)`; хост принимает не меньший размер |
| `count`, `functions` | Число функций и указатель на таблицу; предел хоста — 4096 |
| `FluoraNativeFunction.name` | Непустая строка с завершающим NUL; выбирайте допустимый идентификатор Fluora |
| `arity` | Точное число аргументов |
| `invoke` | Ненулевой указатель на callback |

Значения передаются через `FluoraNativeValue`:

| Тег `type` | Поле | Представление |
|---|---|---|
| `FLUORA_NATIVE_NUMBER` | `number` | `double` |
| `FLUORA_NATIVE_BOOL` | `boolean` | `0` или `1` |
| `FLUORA_NATIVE_STRING` | `string` | Указатель на байты и их число |

Массивы, структуры и внутреннее служебное значение Fluora через ABI не передаются. Строки не требуют завершающего NUL и могут содержать нулевые байты. Пара `data == nullptr`, `size == 0` означает пустую строку; при ненулевом размере указатель обязан быть действительным. Хост копирует байты без проверки кодировки.

Аргументы и их строки принадлежат хосту и действуют до возврата callback. Сохранять их указатели для следующих вызовов нельзя. Строка результата или ошибки должна оставаться действительной после возврата callback и до следующего вызова: используйте, например, статический буфер или хранилище модуля, а не локальный массив на стеке. Хост сразу копирует её в свою строку. Отдельного callback освобождения памяти в текущем ABI нет.

Исключения C++ не должны выходить из callback или точки входа. Если внутри функции есть операции, которые могут бросить исключение, перехватите его внутри плагина и верните ненулевой статус с сообщением. Не передавайте через эту границу `std::string`, `Value`, контейнеры проекта или объекты C++.

## Ошибки и ограничения

| Сообщение или ситуация | Что проверить |
|---|---|
| Не удалось разрешить путь | Файл существует, путь отсчитан от импортирующего `.flu` |
| Не удалось загрузить native-библиотеку | Формат, архитектуру модуля и наличие его системных зависимостей |
| Отсутствует `fluoraPluginInitV1` | Экспорт, точное имя, `extern "C"` и calling convention |
| Несовместимый описатель | Версию, размер, число функций и указатель таблицы |
| Имя уже занято | Повторную регистрацию и совпадения со встроенными функциями |
| Неверное число аргументов | Поле `arity` и вызов в программе |
| Некорректный тип результата | Callback заполнил `result.type` одним из поддержанных тегов |

Это ABI для специально написанных плагинов Fluora: произвольную C-функцию из существующей библиотеки вызвать без обёртки нельзя. Модуль должен соответствовать ОС, архитектуре и платформенному ABI процесса. Он выполняется внутри процесса интерпретатора с его правами, поэтому подключайте доверенные библиотеки. Совместное использование изменяемого хранилища плагина из параллельных запусков требует синхронизации со стороны плагина.

CLI передаёт реестр исполнителю. Поддержка native-запусков в GUI в эту реализацию не включена. При встраивании в C++ используйте перегрузку `execute` с реестром, как показано в [описании устройства](../development/fluora/native-libraries.md#передача-реестра-исполнителю).

## Проверка своего плагина

Сначала проверьте callback напрямую: обычный результат, неверную арность и неверный тип. В примере есть [GoogleTest-тесты](../../examples/fluora/native/tests/NativeMathTests.cpp):

```sh
cmake -S examples/fluora/native -B /tmp/ds-build/native-example -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build /tmp/ds-build/native-example --config Release --parallel 2
ctest --test-dir /tmp/ds-build/native-example -C Release --output-on-failure
```

Для `BUILD_TESTING=ON` пример требует установленный GoogleTest. По умолчанию тесты отдельного примера выключены.
