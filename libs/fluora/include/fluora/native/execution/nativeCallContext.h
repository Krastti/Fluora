#ifndef FLUORA_NATIVE_CALL_CONTEXT_H
#define FLUORA_NATIVE_CALL_CONTEXT_H

#include "fluora/native/abi/plugin.h"
#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include <string>

namespace minilang {

class NativePluginDescriptor;
class NativeRunSession;

/**
 * Этапы работы библиотеки
 * start - запускается библиотека, создаётся её состояние
 * invoke - выполняется экспортируемая функция
 * destroy - уничтожается отдельный ресурс
 * finish - завершается работа библиотеки
 */
enum class NativePhase {
  Start,
  Invoke,
  Destroy,
  Finish
};

class NativeCallContext {
public:
  // Связывает вызов с сессией и библиотекой, запоминает родителя и выдаёт новый номер вызова
  NativeCallContext(NativeRunSession& session, const NativePluginDescriptor& module, NativePhase phase);

  // Даёт доступ к сессии и её хранилищам значений и ресурсов, не владея сессией
  NativeRunSession& session;
  // Указывает, какой библиотеке принадлежит вызов, чтобы проверять её возможности
  const NativePluginDescriptor& module;
  // Определяет этап работы, чтобы хост мог запретить неподходящие для него операции
  NativePhase phase;
  // Позволяет хосту проверить, что библиотека обращается из текущего активного вызова
  FluoraCallId id;
  // Хранит номер внешнего вызова при вложенном обращении или 0, если родителя нет
  FluoraCallId parent;
  // Владеет строками, возвращёнными библиотеке, чтобы их байты жили до уничтожения контекста
  Array<UniquePtr<std::string>> messages;

  // Сохраняет текст отдельно и возвращает его байты, сохраняя указатели на ранее выданные строки
  FluoraBytes message(std::string text);
};
}
#endif
