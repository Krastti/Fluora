# Устройство native-библиотек Fluora

Этот документ описывает текущий путь от `using native` до вызова callback. Инструкция для автора плагина и пример `nativeSquare` находятся в [руководстве по нативным библиотекам](../../fluora/native-libraries.md).

Постановка задачи, модель предметной области и функциональные требования приведены в [дизайне нативных библиотек](native-design.md).

## Компоненты

| Компонент | Ответственность |
|---|---|
| [Parser::parseFile](../../../libs/fluora/src/parser/parser.cpp) | Отделяет подключения от инструкций, отмечает native-импорты |
| [ProgramLoader / LoadState](../../../libs/fluora/src/loader/programLoader.cpp) | Разрешает пути, обходит зависимости, загружает модули, собирает программу |
| [NativeLibrary](../../../libs/fluora/src/native/nativeLibrary.cpp) | Владеет системным handle, находит точку входа, регистрирует обёртки |
| [plugin.h](../../../libs/fluora/include/fluora/native/plugin.h) | Определяет C ABI между процессом и плагином |
| `PluginFunction` в `nativeLibrary.cpp` | Преобразует значения между ABI и внутренним `Value` |
| [NativeFunction](../../../libs/fluora/include/fluora/native/nativeFunction.h) | Задаёт C++-интерфейс имени, арности и вызова |
| [NativeFunctionRegistry](../../../libs/fluora/src/native/nativeFunctionRegistry.cpp) | Владеет функциями и ищет их по имени |
| [Interpreter](../../../libs/fluora/src/runtime/interpreter.cpp) | Передаёт реестр в контекст отдельного запуска |
| [ExpressionEvaluator](../../../libs/fluora/src/runtime/modules/expressionEvaluator.cpp) | Вычисляет аргументы и вызывает найденную функцию |
| [CLI](../../../apps/fluora_cli/main.cpp) | Удерживает подготовленную программу и запускает её с реестром |

Загрузка файлов и модулей остаётся задачей загрузчика, вычисление выражений — исполнителя. Для вызова не требуется новый вид AST: используется существующий `ast::Call`.

## Путь от текста к результату

```mermaid
sequenceDiagram
    participant CLI
    participant Loader as ProgramLoader
    participant Parser
    participant Library as NativeLibrary
    participant Plugin as Native-плагин
    participant Runtime as Interpreter / ExpressionEvaluator
    CLI->>Loader: load(source, sourcePath)
    Loader->>Parser: parseFile(tokens)
    Parser-->>Loader: imports + nativeImports + statements
    Loader->>Library: открыть канонический путь
    Library->>Plugin: fluoraPluginInitV1()
    Plugin-->>Library: описатель и таблица функций
    Library-->>Loader: функции добавлены в реестр
    Loader-->>CLI: PreparedProgram
    CLI->>Runtime: execute(statements, input, output, nativeFunctions)
    Runtime->>Runtime: найти nativeSquare и проверить arity
    Runtime->>Runtime: вычислить аргументы слева направо
    Runtime->>Plugin: callback(args, count, result, error)
    Plugin-->>Runtime: status + result
    Runtime-->>CLI: вывод 9.0
```

### Разбор директивы

Для строки `using native "./native_math.so"` лексер создаёт обычный токен `Using`, идентификатор с лексемой `native` и строку пути. Отдельный тип токена `Native` не вводится: слово распознаётся по контексту после `using`.

`Parser::ParsedFile` содержит два параллельных массива: `imports` с путями и `nativeImports` с флагами соответствующих подключений. Сам `using` не становится исполняемой инструкцией. Директивы разрешены только до первой инструкции или объявления файла. `Parser::parse` отклоняет программу с подключениями и предлагает использовать загрузчик.

### Подготовка программы

`ProgramLoader::load` создаёт отдельное состояние загрузки. Для каждого подключения `LoadState::loadImport`:

1. Определяет базовый каталог по файлу с директивой; для текста без пути используется `LoadContext::baseDirectory`.
2. Канонизирует путь, отклоняет нулевые байты и проверяет наличие обычного файла.
3. Для native-импорта проверяет `nativeFiles`: уже загруженный канонический путь пропускается.
4. Создаёт `NativeLibrary` и регистрирует функции в `program.nativeFunctions`.
5. Перемещает владельца модуля в `program.nativeLibraries` и запоминает путь.

Обычные `.flu`-импорты проходят прежний обход через `FileLoadMachine` и стек `FileFrame`: повторы пропускаются, циклы отклоняются. Native-модуль не разбирается как исходник и сам не содержит директив Fluora.

После объединения AST загрузчик проверяет совпадения имён функций и структур с native-реестром. Ошибка подготовки прерывает `load`: вызывающий код не получает частично готовый `PreparedProgram`. Регистрации накапливаются последовательно во внутреннем состоянии, отдельного глобального реестра или кеша нет.

Диагностика ошибок открытия и регистрации содержит этап, путь модуля и цепочку подключений. Финальная проверка конфликта объявления использует метку основного исходника; точная позиция исходного объявления при этой проверке не хранится.

### Открытие модуля

`NativeLibrary` принимает абсолютный путь и сохраняет handle ОС. В Windows используются `LoadLibraryExW`, `GetProcAddress` и `FreeLibrary`; в POSIX-ветке — `dlopen` с `RTLD_NOW | RTLD_LOCAL`, `dlsym` и `dlclose`. Зависимости динамического загрузчика подключаются к `FluoraCore` через `CMAKE_DL_LIBS`, Qt для этого не нужен.

Загрузчик ищет единственный символ `fluoraPluginInitV1` и вызывает его как `FluoraNativeInit`. Возвращённый описатель проверяется на:

- ненулевой указатель;
- `version == 1` и `size >= sizeof(FluoraNativePlugin)`;
- `count <= 4096` и ненулевую таблицу при ненулевом числе функций;
- наличие имени и callback у каждой функции.

Для каждой записи создаётся `PluginFunction`. Она копирует имя и арность, сохраняет указатель callback и передаётся реестру через `UniquePtr<NativeFunction>`. Реестр дополнительно отклоняет пустые имена, дубликаты и имена встроенных функций ввода/вывода. Эти проверки предполагают корректные адреса в доверенном плагине: они не проверяют произвольную память и не изолируют сбой native-кода.

`NativeLibrary::registerFunctions` добавляет записи последовательно. При прямом использовании этого метода ошибка поздней записи может оставить в переданном реестре ранее добавленные функции. В `ProgramLoader::load` такое состояние не выдаётся наружу: вся подготовка завершается исключением и её ресурсы освобождаются.

## Передача реестра исполнителю

CLI сохраняет `PreparedProgram` на всё время исполнения и передаёт `nativeFunctions` явно. При встраивании в C++ используется тот же путь:

```cpp
#include "fluora/loader/programLoader.h"
#include "fluora/runtime/interpreter.h"

#include <iostream>

int main() {
  const auto program = minilang::ProgramLoader::load(
      "using native \"./native_math.so\"\nprint nativeSquare(3)",
      {.baseDirectory = "/path/to/plugins"});
  Interpreter::execute(program.statements, std::cin, std::cout, program.nativeFunctions);
}
```

Путь и имя модуля в этом примере нужно заменить на свои. В варианте с `sourcePath` загрузчик требует существующий исходный файл и отсчитывает подключения от него; одновременно задавать `sourcePath` и `baseDirectory` нельзя.

`ExecutionContext::nativeFunctions` — заимствованный указатель на реестр, действующий только до завершения `execute`. Прежние перегрузки `execute` создают пустой реестр. Поэтому передача одних `program.statements` не делает загруженные native-функции доступными исполнителю.

Сам `NativeFunctionRegistry` также пригоден без динамической загрузки: встраивающее приложение может создать реализацию `NativeFunction`, передать её в `add` через `UniquePtr` и вызвать `execute` с этим реестром. Публичный C ABI нужен именно на границе динамического модуля.

## Вызов функции

`ExpressionEvaluator::visit(ast::Call)` сначала обрабатывает существующие встроенные функции, затем ищет имя в native-реестре, после него — среди структур и функций AST. Конфликты native-имён отклоняются при регистрации или проверке объявлений, поэтому этот порядок не используется для молчаливого переопределения функций.

Для найденной native-функции исполнитель проверяет `arity()` до вычисления аргументов. При совпадении он вычисляет каждое дерево аргумента ровно один раз, слева направо, складывает результаты в собственный `Array<Value>` и вызывает `invoke`. Возвращённое значение попадает в `lastValue` и далее участвует в обычном вычислении выражения.

`PluginFunction::invoke` переводит скалярные `Value` в `Array<FluoraNativeValue>`. Число и bool копируются, строка аргумента передаётся как указатель и длина. Для пустого набора аргументов callback получает `nullptr` и `count == 0`. Массивы, структуры и служебные значения отклоняются.

Перед callback поле `result.type` получает значение `UINT32_MAX`. Если плагин вернул успех, но не записал поддержанный тег, хост сообщит ошибку типа результата. Ненулевой статус превращается в `std::runtime_error` с именем функции и скопированным сообщением. При успехе число и bool преобразуются в `Value`, строка копируется в `std::string`. Для bool результата допустимы только `0` и `1`.

События наблюдателя и обработка исключений проходят через обычный `ExpressionEvaluator::evaluate`. Вызов native-функции не создаёт кадр функции языка и не предоставляет callback доступ к окружению Fluora.

## Владение и освобождение

```text
PreparedProgram
  ├─ nativeLibraries: Array<UniquePtr<NativeLibrary>> → handles ОС
  ├─ nativeFunctions: NativeFunctionRegistry
  │    └─ Dict<string, UniquePtr<NativeFunction>> → PluginFunction → callback в модуле
  ├─ tokens
  └─ statements → AST

ExecutionContext → заимствованный указатель на nativeFunctions
```

`Array` хранит владельцев модулей и аргументы, `Dict` обеспечивает поиск функций и учёт загруженных путей, `UniquePtr` задаёт единственного владельца ресурсов. Внутренние контейнеры не пересекают C ABI.

Поля `PreparedProgram` разрушаются в обратном порядке объявления: сначала AST и токены, затем реестр с обёртками, затем модули. Так callback не остаётся доступным в реестре после выгрузки его кода. При ошибке загрузки локальные владельцы и частичная программа также освобождаются. Внутренние обёртки не вызывают callback плагина при разрушении; отдельной операции завершения плагина текущий ABI не содержит.

Если `NativeLibrary` и реестр создаются вручную, вызывающий код обязан сохранить библиотеку до завершения всех вызовов и разрушить реестр раньше неё. Один экземпляр библиотеки нельзя освобождать во время активного callback.

Таблицы описателей принадлежат плагину и живут до его выгрузки. Указатели аргументов заимствуются только на время callback. Строки результата и ошибки остаются действительными до следующего вызова и копируются хостом сразу после возврата. Подробный контракт приведён в [руководстве](../../fluora/native-libraries.md#контракт-abi-v1).

## Проверки и границы текущей реализации

| Исходник | Что проверяет |
|---|---|
| [NativeFunctionTests.cpp](../../../libs/fluora/tests/advanced/NativeFunctionTests.cpp) | Регистрацию, вызовы, арность, порядок аргументов, конфликты и независимость запусков |
| [NativeLibraryTests.cpp](../../../libs/fluora/tests/advanced/NativeLibraryTests.cpp) | Загрузку тестового модуля, скалярные результаты, ошибки версии и точки входа, разбор и разрешение native-импортов |
| [NativeMathTests.cpp](../../../examples/fluora/native/tests/NativeMathTests.cpp) | Прямой вызов `nativeSquare`, результат `9`, ошибки арности и типа |

Текущая интеграция подключена к CLI. GUI не передаёт подготовленный native-реестр исполнителю. Поддержка ABI не означает совместимость бинарников разных ОС или архитектур; проверка указателей произвольного машинного кода, изоляция процесса, автоматическая синхронизация callbacks и вызов произвольных C-функций в эту реализацию не входят.
