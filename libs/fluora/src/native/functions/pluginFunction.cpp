#include "fluora/native/functions/pluginFunction.h"
#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/runtime/modules/executionContext.h"
namespace minilang {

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
