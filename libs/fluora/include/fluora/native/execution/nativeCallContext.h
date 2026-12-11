#ifndef FLUORA_NATIVE_CALL_CONTEXT_H
#define FLUORA_NATIVE_CALL_CONTEXT_H

#include "fluora/native/abi/plugin.h"
#include "ds/array/Array.h"
#include "smart_pointers/UniquePtr.h"
#include <string>

namespace minilang {

class NativePluginDescriptor;
class NativeRunSession;

enum class NativePhase { Start, Invoke, Destroy, Finish };

class NativeCallContext {
public:
  NativeCallContext(NativeRunSession& session, const NativePluginDescriptor& module, NativePhase phase);
  NativeRunSession& session;
  const NativePluginDescriptor& module;
  NativePhase phase;
  FluoraCallId id;
  FluoraCallId parent;
  Array<UniquePtr<std::string>> messages;
  // Сообщения хранятся отдельно, чтобы вложенные операции не инвалидировали байты
  FluoraBytes message(std::string text);
};
}
#endif
