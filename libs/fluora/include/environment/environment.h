// ReSharper disable CppParameterMayBeConst
#ifndef DATASTRUCTURES_MINILANG_ENVIRONMENT_H
#define DATASTRUCTURES_MINILANG_ENVIRONMENT_H

#include "ds/array/Array.h"
#include "ds/dict/Dict.h"
#include "runtime/callFramePool.h"
#include "environment/value.h"

#include <string>
#include <variant>

namespace fluora {

// Окружение
class Environment {
public:
  using Value = fluora::Value;
  using Variables = Dict<std::string, Value>;

private:
  Variables variables; // Переменные
  Dict<std::string, bool> constants; // Словарь всех переменных
  Array<Variables*> localScopes; // Локальные пространства - массив указателей на словарь переменных

  CallFramePool callFrames;

  void declare(const std::string& name, Value value, std::size_t slot, bool constant);
  [[nodiscard]] Value* findLocalValue(const std::string& name) const;

public:
  Environment() = default;

  Environment(const Environment&) = delete;
  Environment& operator=(const Environment&) = delete;

  void reset();

  [[nodiscard]] const Value& lookup(const std::string& name, std::size_t slot = ast::noLocalSlot) const;

  void declareConstant(const std::string& name, Value value, std::size_t slot = ast::noLocalSlot);

  void declareVariable(const std::string& name, Value value, std::size_t slot = ast::noLocalSlot);

  // В функции записывает только локальное имя или имя, связанное через global
  void assignExisting(const std::string& name, Value value, std::size_t slot = ast::noLocalSlot);

  void assign(const std::string& name, Value value, std::size_t slot = ast::noLocalSlot);

  // Проверяет возможность присваивания без создания или замены значения
  void requireMutable(const std::string& name, std::size_t slot = ast::noLocalSlot) const;

  // Привязывает существующее глобальное имя к текущему вызову функции
  void bindGlobal(const std::string& name);

  // Возвращает существующее значение по тем же правилам видимости, что и lookup
  [[nodiscard]] Value& lookupMutable(const std::string& name, std::size_t slot = ast::noLocalSlot) const;

  // Ссылка на счётчик действует только во время вызова run.
  template<typename Run>
  void withLoopVariable(const std::string& name, Run&& run);

  // Параметры доступны только во время вызова run.
  template<typename Run>
  Value withFunctionScope(const Array<std::string>& parameters, const Array<Value>& arguments, Run&& run);

  template<typename Run>
  auto withFunctionScope(const Array<std::string>& parameters, const Array<Value>& arguments,
                          const Array<std::string>* slotNames, Run&& run);
};

}

#include "environment.tpp"

#endif //DATASTRUCTURES_MINILANG_ENVIRONMENT_H
