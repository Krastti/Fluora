# Нативные библиотеки Fluora

Нативная библиотека — скомпилированный модуль, который предоставляет функции программе Fluora. Подключение выполняется через `using native`, а вызов выглядит как обычный вызов функции:

```minilang
using native "./native_math.so"
print nativeSquare(3)
```

Результат — `9.0`. Готовый пример находится в [examples/fluora/native](../../examples/fluora/native). Внутреннее устройство описано в [документе об архитектуре native](../development/fluora/native-libraries.md).

## Сборка и запуск готового примера

Нужны CMake 3.20 или новее и компилятор C++20. Библиотека использует только публичный [plugin.h](../../libs/fluora/include/fluora/native/abi/plugin.h), без линковки с `FluoraCore` и без Qt.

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
#include "fluora/native/abi/plugin.h"

namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL start(const FluoraNativeHost*, FluoraSessionId, FluoraCallId, void**, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL finish(void*, const FluoraNativeHost*, FluoraSessionId, FluoraCallId, FluoraNativeError*) { return FLUORA_NATIVE_OK; }
FluoraNativeStatus FLUORA_NATIVE_CALL nativeSquare(void*, const FluoraNativeHost* host, FluoraSessionId session, FluoraCallId call,
                                                 const FluoraValueId* arguments, uint32_t count, FluoraValueId* result, FluoraNativeError* error) {
  if (!result || !error) return FLUORA_NATIVE_ARGUMENT;
  *error = {};
  if (count != 1 || !arguments) {
    error->message = {"nativeSquare expects one argument", 33};
    return FLUORA_NATIVE_ARGUMENT;
  }
  double value;
  const auto status = host->readNumber(session, call, arguments[0], &value, error);
  if (status != FLUORA_NATIVE_OK) return status;
  return host->makeNumber(session, call, value * value, result, error);
}
const FluoraNativeFunction functions[] = {
  {sizeof(FluoraNativeFunction), 1, {"nativeSquare", 12}, nativeSquare},
};
const FluoraNativePlugin plugin = {2, sizeof(FluoraNativePlugin), FLUORA_NATIVE_SCALARS, 0, 1, 0, functions, start, finish};
}

extern "C" FLUORA_NATIVE_EXPORT const FluoraNativePlugin* FLUORA_NATIVE_CALL fluoraPluginInit() {
  return &plugin;
}
```

Callback получает таблицу хоста, идентификаторы сеанса и кадра, массив `FluoraValueId` и выходной идентификатор результата. `readNumber` проверяет тип аргумента, `makeNumber` создаёт результат в хранилище хоста. Статус `FLUORA_NATIVE_OK` означает успех. Ошибки передаются статусом и `FluoraNativeError::message`.

Описатель содержит `functionCount`, таблицу функций, обязательные `start` и `finish`. Даже плагин без состояния предоставляет эти обработчики. Имя функции задаётся байтами и длиной; завершающий NUL не нужен. Имя C++ callback может отличаться от имени в языке.

Единственная точка входа — `fluoraPluginInit` с C linkage, `FLUORA_NATIVE_EXPORT` и `FLUORA_NATIVE_CALL`. Старые точки входа V1/V2 не поддерживаются. Для миграции обновите заголовок, сигнатуры callbacks и описатель, затем пересоберите модуль.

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

## Контракт единого ABI

Публичный C-совместимый заголовок — `fluora/native/abi/plugin.h`. Суффиксов версий в именах типов нет; поле `version` описателя и таблицы хоста равно **2**. Это числовой маркер совместимости единого контракта, а не выбор между двумя путями загрузки.

| Поле описателя | Требование |
|---|---|
| `version`, `size` | `2` и не меньше `sizeof(FluoraNativePlugin)` |
| `requiredCapabilities` | Содержит `FLUORA_NATIVE_SCALARS`; неизвестные обязательные биты отклоняются |
| `optionalCapabilities` | Неизвестные биты игнорируются; фактическая маска передаётся в `host->capabilities` |
| `functionCount`, `functions` | Не больше 4096; ненулевой указатель при ненулевом количестве |
| `reserved` | Ноль |
| `start`, `finish` | Ненулевые обработчики начала и завершения каждого запуска |
| Функция: `size`, `arity`, `name`, `invoke` | Размер не меньше текущего; арность до 4096; допустимый уникальный идентификатор до 255 байтов; ненулевой callback |

### Значения и возможности хоста

| Возможность | Операции |
|---|---|
| `FLUORA_NATIVE_SCALARS` | `valueKind`, `readNumber/readBool/readString`, `makeNumber/makeBool/makeString`, `retain/release` |
| `FLUORA_NATIVE_ARRAYS` | `arraySize`, `arrayGet`, `makeArray` |
| `FLUORA_NATIVE_STRUCTS` | `structType`, `structFieldCount`, `structFieldName`, `structGet`, `makeStruct` |
| `FLUORA_NATIVE_RESOURCES` | `resourceCreate`, `resourceGet`, `resourceClose` |
| `FLUORA_NATIVE_CALLBACKS` | `callFunction` для вызова объявленной функции Fluora |
| `FLUORA_NATIVE_IO` | `readLine`, `writeBytes` через потоки текущего запуска |

Операции требуют соответствующей согласованной возможности. Массив содержит скаляры; структуры создаются по объявлениям языка с проверкой полей и значений по умолчанию. Значения копируются по правилам Fluora; ресурс хранит идентичность, его алиасы закрывают один объект. Создание ресурса передаёт хосту состояние и обработчик уничтожения только при успехе.

`FluoraValueId`, `FluoraSessionId` и `FluoraCallId` — непрозрачные идентификаторы, а не адреса. Хост проверяет сеанс, активный кадр, поток и принадлежность значений модулю. Использовать произвольный или завершённый идентификатор нельзя.

Аргументы и временные значения действуют в пределах кадра. Для хранения между вызовами используйте `retain`, затем `release`; удержанные значения принадлежат модулю в текущем сеансе. Байты, возвращённые хостом, заимствуются до конца кадра, включая вложенные вызовы. Для дальнейшего хранения сделайте собственную копию либо удерживайте значение и запрашивайте байты заново. `FluoraBytes` содержит указатель и длину, допускает нулевые байты; ненулевая длина требует действительного указателя.

Описатель и таблицы принадлежат модулю до выгрузки. Сообщение ошибки плагина должно оставаться действительным после возврата callback, пока хост его копирует; не возвращайте указатель на локальный массив. Исключения C++ не пересекают ABI. Не передавайте `std::string`, `Value` и контейнеры C++ через эту границу.

### Сеанс, завершение и ограничения

Каждый запуск вызывает `start`, передавая выход `void**` для состояния модуля; это состояние затем поступает в callbacks и `finish`. Даже неуспешный `start` завершается через `finish`. При завершении хост сначала закрывает ресурсы в обратном порядке, затем завершает модули в обратном порядке. Ошибки очистки сохраняются в диагностике. Описатели не хранят состояние конкретного запуска.

Пределы строк, массивов, глубины значений и вызовов, числа ресурсов и бюджета содержимого доступны в `host->limits`. Превышение лимита возвращает ошибку. Обратные вызовы и ввод/вывод выполняются во время рабочего вызова, не при `start` или очистке. GUI передаёт программу вместе с реестром в обычном и пошаговом режимах; перегрузка без входного потока сообщает недоступность ввода вместо чтения из консоли.

Статусы `FLUORA_NATIVE_LOAD`, `COMPATIBILITY`, `REGISTRATION`, `ARGUMENT`, `RESULT`, `EXTERNAL`, `CALLBACK`, `CLEANUP` и `CONTEXT` (с общим префиксом `FLUORA_NATIVE_`) различают этап и причину отказа. Неизвестный ненулевой статус нормализуется в `FLUORA_NATIVE_EXTERNAL` с сохранением исходного кода. Отсутствие `fluoraPluginInit`, несовместимый описатель, конфликт имени и неверный результат прерывают соответствующую операцию с диагностикой.

Модуль должен соответствовать ОС и архитектуре процесса. Это интерфейс специально написанных плагинов, а не механизм вызова произвольной C-функции. Код выполняется в процессе интерпретатора без изоляции; изменяемое глобальное состояние плагина при параллельных запусках синхронизирует его автор.

## Проверка своего плагина

Сначала проверьте callback напрямую: обычный результат, неверную арность и неверный тип. В примере есть [GoogleTest-тесты](../../examples/fluora/native/tests/NativeMathTests.cpp):

```sh
cmake -S examples/fluora/native -B /tmp/ds-build/native-example -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=ON
cmake --build /tmp/ds-build/native-example --config Release --parallel 2
ctest --test-dir /tmp/ds-build/native-example -C Release --output-on-failure
```

Для `BUILD_TESTING=ON` пример требует установленный GoogleTest. По умолчанию тесты отдельного примера выключены.
