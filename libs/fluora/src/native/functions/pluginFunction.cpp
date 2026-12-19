#include "native/functions/pluginFunction.h"
#include "native/execution/nativeRunSession.h"
#include "native/errors/nativeError.h"
#include "runtime/modules/executionContext.h"
namespace fluora {

PluginFunction::PluginFunction(const NativePluginDescriptor& module, const FluoraNativeFunction &function) : module(module), function(function) {}

std::string PluginFunction::name() const {
  return NativeError::copyMessage(function.name);
}

std::size_t PluginFunction::arity() const {
  return function.arity;
}

Value PluginFunction::invoke(const Array<Value>&) const {
  throw NativeError(9, "Native ABI требует активный контекст запуска");
}

Value PluginFunction::invoke(const Array<Value>& arguments, ExecutionContext& context) const {
  if (!context.nativeSession) throw NativeError(9, "сессия отсутствует");
  return context.nativeSession->invoke(module, function, arguments);
}
}
