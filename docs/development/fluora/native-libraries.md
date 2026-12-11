# Устройство native-библиотек Fluora

Единый ABI определён в [plugin.h](../../../libs/fluora/include/fluora/native/abi/plugin.h). Пример, сборка и контракт для автора плагина приведены в [руководстве](../../fluora/native-libraries.md). Точка входа — `fluoraPluginInit`, поле совместимости `version` равно 2; путей загрузки V1/V2 и fallback нет.

## Коротко: порядок вызовов методов

Это схема вызовов для подключения библиотеки и выполнения условной функции
`add(2, 3)`, а не готовый фрагмент программы. Промежуточные вызовы опущены.

```text
1. Загрузить программу и обработать using native
ProgramLoader::load(...)
  → LoadState::loadProgram(...)
  → LoadState::loadImport(...)

2. Открыть библиотеку и проверить её «паспорт»
  → NativeLibrary::NativeLibrary(path)
    → dlopen(...)                     — загрузить .so
    → dlsym(..., "fluoraPluginInit")   — найти точку входа
    → NativePluginDescriptor::load(...)
      → fluoraPluginInit()            — получить описание
      → NativePluginDescriptor(...)   — проверить его

3. Зарегистрировать функции библиотеки
  → NativeLibrary::registerFunctions(...)
    → PluginFunction(...)             — объект для каждой функции
    → NativeFunctionRegistry::addPackage(...)
```

После подготовки программы начинается выполнение:

```text
4. Подготовить библиотеки
Interpreter::execute(...)
  → NativeRunSession::start(...)
    → plugin->start(...)

5. Выполнить, например, add(2, 3)
NativeFunctionRegistry::find("add")
  → PluginFunction::invoke(...)
    → NativeRunSession::invoke(...)
      → function.invoke(...)          — обработчик внутри библиотеки

6. Завершить работу
NativeRunSession::finish()
  → resources.cleanup(...)            — закрыть ресурсы
  → plugin->finish(...)               — завершить библиотеки

7. Позже, при уничтожении владельца библиотеки
NativeLibrary::~NativeLibrary()
  → dlclose(...)                      — освободить .so
```

На Windows вместо `dlopen`, `dlsym`, `dlclose` используются
`LoadLibraryExW`, `GetProcAddress`, `FreeLibrary`.

## Компоненты

| Компонент | Ответственность |
|---|---|
| `Parser::parseFile` | Разделяет обычные и native-подключения по токену `Native` |
| `ProgramLoader / LoadState` | Разрешает пути, устраняет повторные подключения, собирает AST, реестр и сведения об исходниках |
| [NativeLibrary](../../../libs/fluora/src/native/loading/nativeLibrary.cpp) | Владеет handle ОС, находит точку входа, подготавливает пакет функций |
| [NativePluginDescriptor](../../../libs/fluora/src/native/loading/nativePluginDescriptor.cpp) | Проверяет описатель, имена, размеры и обязательные возможности |
| [NativeFunctionRegistry](../../../libs/fluora/src/native/functions/nativeFunctionRegistry.cpp) | Владеет пакетами обёрток и ищет функции по имени |
| [PluginFunction](../../../libs/fluora/src/native/functions/pluginFunction.cpp) | Передаёт вызов активному сеансу |
| [NativeRunSession](../../../libs/fluora/src/native/execution/nativeRunSession.cpp) | Владеет состоянием модулей, кадрами, значениями и ресурсами отдельного запуска |
| [NativeHostServices](../../../libs/fluora/src/native/execution/nativeHostServices.cpp) | Проверяет контекст и предоставляет C-операции над значениями, ресурсами, callbacks и потоками |
| `Interpreter / ExpressionEvaluator` | Запускает сеанс, вычисляет аргументы и передаёт результаты в обычное исполнение |
| CLI и GUI | Удерживают и передают исполнителю весь `PreparedProgram` |

## Подготовка и регистрация

`using native` располагается до инструкций. Относительный путь отсчитывается от импортирующего файла; для текста без пути используется `LoadContext::baseDirectory`. Один канонический путь загружается один раз за подготовку. Native-модули открываются системным загрузчиком, а обычные `.flu` проходят обход зависимостей с обнаружением циклов.

В Windows используются `LoadLibraryExW`, `GetProcAddress`, `FreeLibrary`; в POSIX — `dlopen(RTLD_NOW | RTLD_LOCAL)`, `dlsym`, `dlclose`. `CMAKE_DL_LIBS` подключает системную зависимость к `FluoraCore` без Qt.

Конструктор `NativeLibrary` ищет `fluoraPluginInit` и проверяет описатель. При отказе handle освобождается. Проверяются версия 2, размеры, обязательные возможности, callbacks жизненного цикла, число экспортов, имена, арность и указатели функций. Неизвестные обязательные возможности запрещены, неизвестные необязательные игнорируются.

`registerFunctions` создаёт весь пакет `PluginFunction` до публикации. Реестр проверяет конфликты с прежними пакетами, дубликаты внутри нового пакета и встроенные имена. Единственное перемещение владельца публикует пакет целиком: дефект поздней записи не оставляет ранние экспорты в реестре. После объединения AST загрузчик проверяет конфликты с объявлениями языка. Ошибка подготовки не возвращает частичный `PreparedProgram`.

## Блок-схема загрузки нативной библиотеки

Схема отражает текущий путь `using native` в `ProgramLoader`. Для читаемости
процесс разделён на четыре последовательных этапа. Метки **А**, **Б** и **В**
соединяют этапы по смыслу: выход с такой меткой продолжает одноимённый вход
следующей схемы. Все схемы читаются сверху вниз; боковые ветви заканчиваются
локально, без общих шин ошибок и обратных стрелок.


В нижней строке каждого блока указаны файлы, выполняющие действие или проверку.
Короткие имена сохраняют ширину схем; полные пути приведены ниже. В блоках
ошибок проверки описателя указан `nativeLibrary.cpp`, поскольку именно там
закрывается handle после исключения. `код плагина` означает реализацию
`fluoraPluginInit` в подключаемой библиотеке.

| Файл на схеме | Путь и назначение |
|---|---|
| `programLoader.cpp` | [loader/programLoader.cpp](../../../libs/fluora/src/loader/programLoader.cpp) — пути, повторы, обход подключений, сборка программы и контекст ошибок |
| `loadState.h` | [loader/loadState.h](../../../libs/fluora/include/fluora/loader/loadState.h) — `LoadContext`, `PreparedProgram` и состояние загрузки |
| `lexer.cpp` | [lexer/lexer.cpp](../../../libs/fluora/src/lexer/lexer.cpp) — преобразование исходного текста в токены |
| `parser.cpp` | [parser/parser.cpp](../../../libs/fluora/src/parser/parser.cpp) — разбор `using native` |
| `nativeLibrary.cpp` | [native/loading/nativeLibrary.cpp](../../../libs/fluora/src/native/loading/nativeLibrary.cpp) — открытие и закрытие модуля, поиск символа, подготовка обёрток |
| `nativePluginDescriptor.cpp` | [native/loading/nativePluginDescriptor.cpp](../../../libs/fluora/src/native/loading/nativePluginDescriptor.cpp) — вызов точки входа и проверка описателя |
| `pluginFunction.cpp` | [native/functions/pluginFunction.cpp](../../../libs/fluora/src/native/functions/pluginFunction.cpp) — обёртка экспортированной функции |
| `nativeFunctionRegistry.cpp` | [native/functions/nativeFunctionRegistry.cpp](../../../libs/fluora/src/native/functions/nativeFunctionRegistry.cpp) — проверка и публикация пакета |
| `код плагина` | Например, [nativeMath.cpp](../../../examples/fluora/native/nativeMath.cpp) — реализация `fluoraPluginInit` и таблица экспортов |

Общий контракт описателя и точки входа определён в
[abi/plugin.h](../../../libs/fluora/include/fluora/native/abi/plugin.h).
Ошибки native-слоя представлены типом из
[errors/nativeError.h](../../../libs/fluora/include/fluora/native/errors/nativeError.h),
его реализация — [nativeError.cpp](../../../libs/fluora/src/native/errors/nativeError.cpp).
Это вспомогательные файлы контракта, а не отдельные этапы загрузки.

### 1. Разбор подключения и разрешение пути

```mermaid
flowchart TD
  P0(["Начало подготовки программы<br/>────────<br/>programLoader.cpp"]) --> P1["Определить каталог подключений:<br/>каталог исходного файла либо baseDirectory<br/>────────<br/>programLoader.cpp"]
  P1 --> P2["Лексер и Parser::parseFile:<br/>разобрать using native и сохранить путь<br/>с признаком nativeImports<br/>────────<br/>lexer.cpp → parser.cpp"]
  P2 --> P3["LoadState::loadImport:<br/>получить очередное native-подключение<br/>────────<br/>programLoader.cpp"]
  P3 --> P4{"Путь относительный,<br/>а базовый каталог отсутствует?<br/>────────<br/>programLoader.cpp"}
  P4 -->|Да| PE1(["Ошибка: для относительного пути<br/>нужен каталог подключений<br/>────────<br/>programLoader.cpp"])
  P4 -->|Нет| P5["Для относительного пути добавить каталог;<br/>абсолютный путь использовать напрямую<br/>────────<br/>programLoader.cpp"]
  P5 --> P6{"Путь содержит нулевой байт?<br/>────────<br/>programLoader.cpp"}
  P6 -->|Да| PE2(["Ошибка: недопустимый путь<br/>────────<br/>programLoader.cpp"])
  P6 -->|Нет| P7["fs::canonical:<br/>получить канонический путь<br/>────────<br/>programLoader.cpp"]
  P7 --> P8{"Путь разрешён<br/>и указывает на обычный файл?<br/>────────<br/>programLoader.cpp"}
  P8 -->|Нет| PE3(["Ошибка: файл не найден,<br/>недоступен или имеет другой тип<br/>────────<br/>programLoader.cpp"])
  P8 -->|Да| P9{"Путь уже есть<br/>в nativeFiles?<br/>────────<br/>programLoader.cpp"}
  P9 -->|Да| PS(["Пропустить повтор;<br/>продолжить обход подключений<br/>────────<br/>programLoader.cpp"])
  P9 -->|Нет| PA(["А · Создать NativeLibrary<br/>────────<br/>nativeLibrary.cpp"])
```

Контекст с одновременно заданными `sourcePath` и `baseDirectory` отклоняется
до разбора программы. Ошибки лексера и парсера также прерывают подготовку.
Канонический путь служит ключом повторных подключений в рамках одной подготовки,
а не глобальным кешем процесса. Обычные `.flu`-подключения проходят отдельный
обход с обнаружением циклов; native-файл как исходный текст не разбирается.

### 2. Открытие модуля и поиск точки входа

```mermaid
flowchart TD
  L0(["А · Конструктор NativeLibrary<br/>────────<br/>nativeLibrary.cpp"]) --> L1{"Путь абсолютный<br/>и без нулевых байтов?<br/>────────<br/>nativeLibrary.cpp"}
  L1 -->|Нет| LE1(["Исключение invalid_argument;<br/>handle ещё не получен<br/>────────<br/>nativeLibrary.cpp"])
  L1 -->|Да| L2["Открыть модуль системным загрузчиком<br/>Windows: LoadLibraryExW<br/>POSIX: dlopen<br/>────────<br/>nativeLibrary.cpp"]
  L2 --> L3{"Получен handle модуля?<br/>────────<br/>nativeLibrary.cpp"}
  L3 -->|Нет| LE2(["NativeError: ошибка загрузки;<br/>закрывать handle не требуется<br/>────────<br/>nativeLibrary.cpp"])
  L3 -->|Да| L4["Найти символ fluoraPluginInit<br/>Windows: GetProcAddress<br/>POSIX: dlsym<br/>────────<br/>nativeLibrary.cpp"]
  L4 --> L5{"Точка входа найдена?<br/>────────<br/>nativePluginDescriptor.cpp"}
  L5 -->|Нет| LE3["Закрыть handle:<br/>FreeLibrary либо dlclose<br/>────────<br/>nativeLibrary.cpp"]
  LE3 --> LE4(["NativeError: несовместимый модуль;<br/>передать ошибку загрузчику программы<br/>────────<br/>nativeLibrary.cpp"])
  L5 -->|Да| L6["Вызвать fluoraPluginInit;<br/>получить указатель FluoraNativePlugin<br/>────────<br/>nativePluginDescriptor.cpp<br/>и код плагина"]
  L6 --> LB(["Б · Проверить описатель ABI<br/>────────<br/>nativePluginDescriptor.cpp"])
```

Windows использует флаги `LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR |
LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`, POSIX — `RTLD_NOW | RTLD_LOCAL`.
Вызов `fluoraPluginInit` получает описатель; callback `start` на этом этапе
не вызывается. Если получение или проверка описателя завершается исключением,
конструктор закрывает уже открытый handle и повторно передаёт исключение.

### 3. Проверка описателя и экспортов

```mermaid
flowchart TD
  D0(["Б · NativePluginDescriptor<br/>────────<br/>nativePluginDescriptor.cpp"]) --> D1{"Описатель не null;<br/>size достаточен;<br/>version равен 2?<br/>────────<br/>nativePluginDescriptor.cpp"}
  D1 -->|Нет| DE1(["Отказ ABI;<br/>закрыть handle в NativeLibrary<br/>────────<br/>nativeLibrary.cpp"])
  D1 -->|Да| D2{"reserved равен 0;<br/>обязателен SCALARS;<br/>нет неизвестных обязательных битов?<br/>────────<br/>nativePluginDescriptor.cpp"}
  D2 -->|Нет| DE2(["Отказ совместимости;<br/>закрыть handle в NativeLibrary<br/>────────<br/>nativeLibrary.cpp"])
  D2 -->|Да| D3{"Есть start и finish;<br/>functionCount не больше 4096;<br/>при ненулевом числе есть functions?<br/>────────<br/>nativePluginDescriptor.cpp"}
  D3 -->|Нет| DE3(["Отказ: неполный описатель;<br/>закрыть handle в NativeLibrary<br/>────────<br/>nativeLibrary.cpp"])
  D3 -->|Да| D4["Вычислить доступные возможности:<br/>объединить required и optional,<br/>оставить известные биты<br/>────────<br/>nativePluginDescriptor.cpp"]
  D4 --> D5["Для каждого экспорта проверить:<br/>размер FluoraNativeFunction и invoke;<br/>arity не больше 4096;<br/>длину имени и указатель на его байты<br/>────────<br/>nativePluginDescriptor.cpp"]
  D5 --> D6{"Все записи корректны?<br/>────────<br/>nativePluginDescriptor.cpp"}
  D6 -->|Нет| DE4(["Отказ: неполный экспорт;<br/>закрыть handle в NativeLibrary<br/>────────<br/>nativeLibrary.cpp"])
  D6 -->|Да| D7["Проверить имена всех экспортов:<br/>от 1 до 255 ASCII-символов;<br/>сначала буква или подчёркивание,<br/>далее также допустимы цифры;<br/>не ключевое слово и без повторов<br/>────────<br/>nativePluginDescriptor.cpp"]
  D7 --> D8{"Все имена допустимы<br/>и уникальны внутри модуля?<br/>────────<br/>nativePluginDescriptor.cpp"}
  D8 -->|Нет| DE5(["Отказ: недопустимое или повторное имя;<br/>закрыть handle в NativeLibrary<br/>────────<br/>nativeLibrary.cpp"])
  D8 -->|Да| DC(["В · Модуль проверен;<br/>подготовить регистрацию<br/>────────<br/>nativePluginDescriptor.cpp"])
```

Проверки записей и их имён на схеме сгруппированы для чтения. В коде
`NativePluginDescriptor` проверяет запись и имя вместе при последовательном
обходе экспортов и останавливается на первой ошибке. Неизвестные необязательные
возможности игнорируются. Число экспортов может быть нулевым.

### 4. Регистрация и завершение подготовки программы

```mermaid
flowchart TD
  R0(["В · NativeLibrary::registerFunctions<br/>────────<br/>nativeLibrary.cpp"]) --> R1["Создать Array владельцев PluginFunction<br/>для всех проверенных экспортов<br/>────────<br/>nativeLibrary.cpp<br/>pluginFunction.cpp"]
  R1 --> R2["NativeFunctionRegistry::addPackage:<br/>создать временный пакет;<br/>проверить каждую обёртку и имя<br/>────────<br/>nativeFunctionRegistry.cpp"]
  R2 --> R3{"Есть пустая обёртка,<br/>недопустимое или занятое имя?<br/>────────<br/>nativeFunctionRegistry.cpp"}
  R3 -->|Да| RE1(["Отказ регистрации;<br/>временный пакет не публикуется;<br/>подготовка программы прерывается<br/>────────<br/>nativeFunctionRegistry.cpp<br/>programLoader.cpp"])
  R3 -->|Нет| R4["Опубликовать весь пакет<br/>одним перемещением владельца<br/>────────<br/>nativeFunctionRegistry.cpp"]
  R4 --> R5["Переместить NativeLibrary<br/>в program.nativeLibraries;<br/>добавить путь в nativeFiles<br/>────────<br/>programLoader.cpp"]
  R5 --> R6["Продолжить обход остальных подключений;<br/>собрать общий AST и сведения об исходниках<br/>────────<br/>programLoader.cpp"]
  R6 --> R7["Проверить имена функций и структур AST<br/>на конфликт с native-реестром<br/>────────<br/>programLoader.cpp"]
  R7 --> R8{"Есть конфликт<br/>с объявлением языка?<br/>────────<br/>programLoader.cpp"}
  R8 -->|Да| RE2(["Ошибка подготовки;<br/>частичный PreparedProgram не возвращается<br/>────────<br/>programLoader.cpp"])
  R8 -->|Нет| R9(["Вернуть PreparedProgram:<br/>AST, реестр, владельцы библиотек<br/>и сведения об исходниках<br/>────────<br/>programLoader.cpp<br/>loadState.h"])
```

Занятым считается имя из прежнего пакета, повтор в новом пакете либо встроенное
имя `readLine`, `readNumber`, `readText` или `writeText`. Проверка всего пакета
предшествует его публикации; ошибка позднего экспорта не публикует ранние.
При любом исключении подготовки вызывающий код не получает частичную программу.
`LoadState::fail` добавляет этап, путь и цепочку подключений; для `NativeError`
из открытия или регистрации сохраняется исходный статус.

На этом **загрузка и подготовка завершены**. При последующем исполнении
`NativeRunSession` вызывает `start`, затем обслуживает native-вызовы и вызывает
`finish` при завершении. Это отдельный жизненный цикл запуска: готовность
`PreparedProgram` ещё не означает успешный `start`. Владельцы в программе
удерживают handle до разрушения программы; выгрузка выполняется через
`FreeLibrary` или `dlclose` после завершения использования модуля.

## Передача реестра исполнителю

```cpp
#include "fluora/loader/programLoader.h"
#include "fluora/runtime/interpreter.h"
#include <iostream>

int main() {
  const auto program = minilang::ProgramLoader::load(
      "using native \"./native_math.so\"\nprint nativeSquare(3)",
      {.baseDirectory = "/path/to/plugins"});
  Interpreter::execute(program, std::cin, std::cout);
}
```

Путь заменяется на фактический каталог модуля. `PreparedProgram` содержит AST, native-реестр, владельцев библиотек и сведения об исходниках для диагностики. Перегрузки `execute` с одним AST создают пустой реестр; ручная перегрузка с реестром остаётся доступной для встраивания. Передача всей программы также сохраняет контекст исходных файлов в ошибках.

CLI передаёт входной и выходной потоки. GUI использует перегрузку с программой, выходом и наблюдателем, без входного потока. Обычный и пошаговый режимы проходят через `ExecutionObserver::run` с полным `PreparedProgram`. Пошаговый поток заканчивает работу до разрушения программы. Native-ввод при отсутствии входного потока возвращает ошибку контекста; вывод использует поток текущего запуска.

## Сеанс и вызов

`Interpreter` создаёт `NativeRunSession`, связывает его с `ExecutionContext` и запускает модули в порядке регистрации. Состояние `void*` принадлежит плагину; запись модуля сохраняется до вызова `start`, чтобы даже частично созданное состояние поступило в `finish`.

`ExpressionEvaluator` проверяет арность до вычисления аргументов. Аргументы вычисляются один раз слева направо и собираются в собственный `Array<Value>`. `PluginFunction` требует активный контекст запуска и передаёт вызов сеансу. Новый кадр преобразует аргументы в `FluoraValueId`; callback получает состояние модуля, таблицу хоста, идентификаторы сеанса и кадра, аргументы и выход результата. После успешного статуса хост проверяет и копирует значение результата, затем удаляет временные значения кадра.

`NativeValueStore` хранит значения и проверяет типы, принадлежность, глубину и бюджет. `retain` создаёт удержанную запись, `release` освобождает её. Массивы содержат скаляры; структуры создаются через общую фабрику по объявлениям языка. `NativeResourceStore` отвечает за идентичность ресурсов и однократное уничтожение состояния, включая алиасы. Внутренние `Value`, `Array`, `Dict` и `UniquePtr` через ABI не передаются.

Шлюз хоста держит рекурсивную блокировку при поиске сеанса и выполнении операции. Проверяются поток запуска, активный кадр, возможности модуля и допустимость операции в текущей фазе. Обратный вызов `callFunction` использует исполнитель того же запуска, допускает вложенный native-вызов и ограничивает глубину. Байты, возвращённые хостом, хранятся до конца породившего их кадра, включая вложенные вызовы.

Таблица живых сеансов использует `Dict` под `UniquePtr`. Первая регистрация публикует полностью готовую таблицу; уничтожение последнего сеанса освобождает её буферы. Она не оставляет постоянных выделений после обычной программы. Идентификаторы сеансов не переиспользуются; обращение после завершения или из другого потока отклоняется.

## Владение, завершение и ошибки

`PreparedProgram` удерживает библиотеки дольше реестра и AST. Обёртки и описатели заимствуют адреса кода и таблиц модуля; модуль нельзя выгружать во время исполнения. При ручном связывании реестр разрушается раньше библиотеки.

`NativeRunSession` владеет состоянием одного запуска: кадрами, хранилищем значений и записями ресурсов. При успехе и исключении сначала закрываются ресурсы в обратном порядке создания, затем вызывается `finish` модулей в обратном порядке запуска. Очистка идемпотентна; вторичные ошибки сохраняются рядом с основной, а не скрывают её. Удержанные значения удаляются при завершении модуля.

`NativeError` сохраняет категорию, исходный статус, сообщение и ошибки очистки. Сообщения копируются до завершения соответствующего кадра. Неизвестные статусы нормализуются в категорию внешней ошибки. Наблюдатель получает обычные события вычисления выражений; native callbacks не заменяют семантику языка.

## Проверки и границы

Unit-тесты в `libs/fluora/tests/advanced/Native*Tests.cpp` проверяют регистрацию, загрузку, описатели, значения, ресурсы, сеансы, callbacks, ввод/вывод и диагностику. `MiniLangArrayFailure.ReleasesPartialArrayOnElementError` проверяет освобождение памяти при ошибке обычной программы. `NativeMathTests` проверяет пример через таблицу хоста.

ABI рассчитан на доверенные плагины той же ОС и архитектуры. Он не проверяет произвольные адреса машинного кода и не изолирует модуль от процесса. Синхронизация глобального изменяемого состояния плагина остаётся ответственностью автора. Произвольные функции C требуют обёртки с описанным контрактом.
