// ReSharper disable CppParameterMayBeConst
#ifndef DATASTRUCTURES_MINILANG_ENVIRONMENT_H
#define DATASTRUCTURES_MINILANG_ENVIRONMENT_H

#include "Array/Array.h"
#include "Dict/Dict.h"
#include "Stack/stack.h"
#include "value.h"

#include <cstddef>
#include <string>
#include <variant>

namespace minilang {

// Окружение
class Environment {
public:
  using Value = minilang::Value;
  using Variables = Dict<std::string, Value>;

  Environment() = default;
  Environment(const Environment&) = delete;
  Environment& operator=(const Environment&) = delete;

  void reset();

  [[nodiscard]] const Value& lookup(const std::string& name) const;

  void declareConstant(const std::string& name, Value value);

  void assign(const std::string& name, Value value);

  // Проверяет возможность присваивания без создания или замены значения
  void requireMutable(const std::string& name) const;

  // Привязывает существующее глобальное имя к текущему вызову функции
  void bindGlobal(const std::string& name);

  // Возвращает существующее значение по тем же правилам видимости, что и lookup
  [[nodiscard]] Value& lookupMutable(const std::string& name) const;

  // Ссылка на счётчик действует только во время вызова run.
  template<typename Run>
  void withLoopVariable(const std::string& name, Run&& run);

  // Параметры доступны только во время вызова run.
  template<typename Run>
  Value withFunctionScope(const Array<std::string>& parameters, const Array<Value>& arguments, Run&& run);

private:
  Variables variables;
  Dict<std::string, bool> constants;
  Array<Variables*> localScopes;

  struct CallFrame {
    Variables locals;
    Dict<std::string, bool> globals;
    Dict<std::string, bool> constants;
    // С этой позиции начинаются области циклов текущей функции.
    std::size_t firstLoopScope;
    std::size_t depth;

    CallFrame(std::size_t firstLoopScope, std::size_t depth)
      : firstLoopScope(firstLoopScope), depth(depth) {}

    CallFrame(const CallFrame&) = delete;
    CallFrame(CallFrame&&) = default;
  };

  Stack<CallFrame> callFrames;

  [[nodiscard]] Variables* findLocalScope(const std::string& name) const;
};

}

#include "environment.tpp"

#endif //DATASTRUCTURES_MINILANG_ENVIRONMENT_H
