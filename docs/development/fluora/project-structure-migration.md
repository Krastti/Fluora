# Карта перехода к компонентной структуре

## Область текущего изменения

Этапы 1–6 выполнены: компоненты, приложения, примеры и материалы перенесены.
Карта ниже сохраняет исходные пути для сопоставления с новой структурой.
Имена целей и прежние выходные пути бинарников сохранены. Перенос ЛР-1 разрешён
пользователем. Алгоритмы и поведение языка сохранены.

## Целевая карта

Все пути указаны относительно корня репозитория. Исходная карта показывает соответствие старых и новых путей.

| Текущий путь | Целевой путь | Цели сборки и потребители |
| --- | --- | --- |
| `DataStructures/{Array,Sequence,Stack,Graph,HashTable,Dict,Iterator,Optional}/` | `libs/data_structures/include/ds/{array,sequence,stack,graph,hash_table,dict,iterator,optional}/` | `Array`, `Sequence`, `Stack`, `Graph`, `Optional`; учебные библиотеки, Fluora и GUI |
| `Labs/FirstLab/headers/BinaryTree*`, `RedBlackTree*` | `../../../libs/data_structures/include/ds/trees` | `BinaryTree`; графы, индексы, Fluora и GUI деревьев |
| `Labs/FirstLab/headers/Set*` | `../../../libs/data_structures/include/ds/sets` | `BinaryTree`; существующие потребители множеств |
| `DataStructures/tests/` и `Labs/FirstLab/tests/` | `../../../libs/data_structures/tests` | `ArrayTests`, `DictTests`, `HashTableTests`, `StackTests`, `EnumeratorTests`, `TreesTests` |
| `DataStructures/tests/HashTable/DictionaryBenchmarks.cpp` | `../../../libs/data_structures/benchmarks` | `DictionaryBenchmarks`, запускается отдельно |
| `Labs/SmartPointers/include/` и `../../../tests` | `../../../libs/smart_pointers/include/smart_pointers` и `tests/` | `SmartPointer`, `SmartPointersTests`; индексы и Fluora |
| `Labs/SecondLab/include/`, `source/`, `../../../tests`, `examples/` | `../../../libs/indexes/include/indexes`, `src/`, `tests/`, `examples/` | `SecondLabIndexes`, `SecondLabTests`; GUI индексов |
| `Labs/ThirdLab/headers/algoritms/` | `../../../libs/graph_algorithms/include/graph_algorithms` | `ThirdLabPaths`; графический интерфейс |
| `Labs/ThirdLab/headers/StateMachine/` и `tests/StateMachineTests.cpp` | `../../../libs/state_machine/include/state_machine` и `tests/` | `ThirdLabStateMachine`, `ThirdLabTests`; Fluora |
| `Interpreter/headers/`, `enums/`, `sources/` | `../../../libs/fluora/include/fluora` и `src/` с разделением по подсистемам | `FluoraCore`; CLI, GUI, тесты и замеры |
| `Interpreter/tests/` | `../../../libs/fluora/tests` и `benchmarks/` | `InterpreterBasicTests`, `InterpreterTests`, `InterpreterBenchmarks`; существующая CLI-проверка |
| `Interpreter/main.cpp` | `../../../apps/fluora_cli/main.cpp` | `FluoraCpp`, установленная команда `fluora` |
| `GUI/source/MiniLangGui.cpp` и соответствующий тест | `../../../apps/fluora_gui` | `FluoraGui`, `MiniLangGuiTests` |
| `GUI/source/TreesGui.cpp` | `../../../apps/trees_gui` | `TreesGui`, защищённая область ЛР-1 |
| Остальной код `GUI/` | `../../../apps/data_structures_gui` | `DataStructuresGuiWidgets`, `DataStructuresGui`, `GuiTests` |
| `Interpreter/examples/` | `../../../examples/fluora` | Примеры CLI и материалы релиза |
| Учебные задания, дизайны, теория и отчёты | `docs/coursework/{trees,indexes,smart_pointers,graphs}/` | Перенос только отдельным согласованным этапом |
| Пользовательская документация интерпретатора | `../../fluora` | Отдельный этап с обновлением ссылок |
| Общие тестовые помощники из `DataStructures/tests/` | `../../../tests/support` | Только помощники нескольких компонентов; локальные остаются в компоненте |

Шаблонные `.tpp` остаются рядом с заголовками. В `include/` попадает интерфейс,
необходимый потребителям; внутренние заголовки интерпретатора переносятся в `src/`.
Определение публичного интерфейса Fluora выполняется на этапе его переноса.
Существующие документы разработки остаются в `..`, документы
Spec Kit — в `docs/specs/`. Создание пустых компонентов и каталогов не требуется.

## Разделение сборки на этапе 2

- Корневой `../../../CMakeLists.txt`: версия CMake, стандарт C++, параметры и подключение компонентов.
- `../../../cmake/Dependencies.cmake`: GoogleTest и Threads только при `BUILD_TESTING=ON`.
- `../../../libs/data_structures/CMakeLists.txt`: существующие структуры, деревья, их тесты и замеры.
- `../../../libs/smart_pointers/CMakeLists.txt`: указатели и их тесты.
- `../../../libs/indexes/CMakeLists.txt`: индексы и их тесты.
- `../../../libs/graph_algorithms/CMakeLists.txt`: алгоритмы кратчайшего пути.
- `../../../libs/state_machine/CMakeLists.txt`: автомат и существующая цель `ThirdLabTests`.
- `../../../libs/fluora/CMakeLists.txt`: ядро, тесты и бенчмарки; `apps/fluora_cli/CMakeLists.txt`: CLI.
- GUI-цели находятся в отдельных `../../../CMakeLists.txt` каталогов `apps/trees_gui`, `apps/fluora_gui`, `apps/data_structures_gui`.

Новые файлы компонентов пока ссылаются на исходники через `PROJECT_SOURCE_DIR`.
Параметры `BUILD_GUI` и `FLUORA_AUTO_INSTALL` объявляются до подключения компонентов.
Состав существующих целей сохраняется; `DictTests` также включается в общий `UnitTests`.
Тестовые бинарники и архив `SecondLabIndexes` сохраняют прежние выходные каталоги.
Замеры остаются `EXCLUDE_FROM_ALL` и не регистрируются в CTest.

## Порядок дальнейших этапов

1. Перенести структуры и указатели вместе с тестами; ЛР-1 — после явного разрешения.
2. Перенести индексы, графовые алгоритмы и автомат.
3. Перенести ядро Fluora и CLI, сохранив поведение языка.
4. Отдельно согласовать перенос GUI, примеров и документов, обновление ссылок и упаковки.

Перед началом обнаружены пользовательские изменения в графе, примере Fluora,
парсере структур и бенчмарках, добавленный бенчмарк, удаления инструментов и
неотслеживаемый документ о производительности. Эти изменения сохраняются.
В частности, release workflow ссылается на удаляемый `tools/release/package.py`;
его восстановление либо замена не входят в этапы 1 и 2.

## Выделенный этап проверки

После разделения CMake:

1. Конфигурация и полная сборка Release в `/tmp/ds-build` с `BUILD_GUI=OFF`,
   `BUILD_TESTING=ON`, `FLUORA_AUTO_INSTALL=OFF`.
2. Один запуск существующих unit-тестов: `ArrayTests`, `DictTests`, `HashTableTests`,
   `StackTests`, `EnumeratorTests`, `TreesTests`, `SmartPointersTests`,
   `SecondLabTests`, `ThirdLabTests`, `InterpreterBasicTests`, `InterpreterTests`.
   Существующая `FluoraCliTests` исключается из этого unit-прогона.
3. Отдельная конфигурация и сборка `FluoraCpp` с `BUILD_TESTING=OFF` и отключённым
   поиском GTest, подтверждающая независимость CLI от тестовых зависимостей.
4. Проверка сохранения имён целей, выходных путей, исключения замеров из обычной
   сборки, отсутствия изменений в исходниках и защищённом каталоге ЛР-1.

Новые тесты для механического разделения CMake не добавляются. GUI не собирается
и не конфигурируется с `BUILD_GUI=ON` согласно конституции; его работоспособность
не заявляется как проверенная. Фактические результаты сообщаются в отчёте задачи.

## Результат этапов 1 и 2

Карта зафиксирована, сборка разделена. Release-сборка без GUI завершилась успешно;
все 550 выбранных unit-тестов прошли. Отдельная сборка `FluoraCpp` с
`BUILD_TESTING=OFF` и `CMAKE_DISABLE_FIND_PACKAGE_GTest=ON` завершилась успешно.
CMake не обращался к поиску GTest в этой конфигурации и сообщил, что параметр
отключения поиска не использован. GUI и существующая CLI-проверка не запускались.

## Состояние после этапа 6

GUI-приложения перенесены в `apps`, примеры — в `../../../examples/fluora`, справочник —
в `docs/fluora`, учебные дизайны — в `docs/coursework`. Дизайн хеш-таблицы находится
в `docs/development/hash_table`. Существующие материалы разработки остаются в
`fluora`; документы Spec Kit остаются в `docs/specs`.
Локальные ссылки и инструкции сборки обновлены. Удалённый `package.py` не восстановлен:
его заменяет `tools/release/package_cli.py`, подключённый в release workflow.
Проверка этапа 6 включает Release-сборку без GUI, один запуск существующих тестов,
создание Linux-архива с проверкой примеров, контрольной суммы и ссылок в архиве.
GUI не конфигурируется и не собирается согласно конституции.
