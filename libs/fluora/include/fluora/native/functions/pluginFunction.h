#ifndef FLUORA_PLUGIN_FUNCTION_H
#define FLUORA_PLUGIN_FUNCTION_H
#include "fluora/native/functions/nativeFunction.h"
#include "fluora/native/loading/nativePluginDescriptor.h"
namespace minilang {
// Связывает общий интерфейс нативной функции с вызовом обработчика подключённой библиотеки через сессию
class PluginFunction : public NativeFunction {

  // Ссылается на описание библиотеки, которое должно существовать всё время жизни этой функции
  const NativePluginDescriptor& module;

  // Хранит копию описателя функции с её именем, количеством аргументов и адресом обработчика
  FluoraNativeFunction function;
public:

  // Связывает функцию с библиотекой, не принимая владение самой библиотекой
  PluginFunction(const NativePluginDescriptor& module, const FluoraNativeFunction &function);

  // Возвращает имя, под которым библиотека предоставила функцию
  [[nodiscard]] std::string name() const override;

  // Возвращает количество аргументов из описателя функции
  [[nodiscard]] std::size_t arity() const override;

  // Разрешает передавать массивы целиком, их поддержку для модуля дополнительно проверяет сессия
  [[nodiscard]] bool acceptsArrays() const override { return true; }

  // Сообщает об ошибке, поскольку вызов через ABI требует контекст с активной нативной сессией
  [[nodiscard]] Value invoke(const Array<Value>& arguments) const override;

  // Передаёт аргументы в нативную сессию из контекста и возвращает результат обработчика библиотеки
  Value invoke(const Array<Value>& arguments, ExecutionContext& context) const override;
};
}
#endif
