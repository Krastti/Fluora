#ifndef FLUORA_PLUGIN_FUNCTION_H
#define FLUORA_PLUGIN_FUNCTION_H
#include "fluora/native/functions/nativeFunction.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
namespace minilang {
class PluginFunction : public NativeFunction {
  const NativePluginDescriptor& module;
  FluoraNativeFunction function;
public:
  PluginFunction(const NativePluginDescriptor& module, FluoraNativeFunction function);
  [[nodiscard]] std::string name() const override;
  [[nodiscard]] std::size_t arity() const override;
  [[nodiscard]] bool acceptsArrays() const override { return true; }
  [[nodiscard]] Value invoke(const Array<Value>& arguments) const override;
  Value invoke(const Array<Value>& arguments, ExecutionContext& context) const override;
};
}
#endif
