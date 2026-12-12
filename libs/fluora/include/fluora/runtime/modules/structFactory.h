#ifndef FLUORA_STRUCT_FACTORY_H
#define FLUORA_STRUCT_FACTORY_H
#include "fluora/ast/statements.h"
#include "fluora/runtime/value.h"
#include <functional>
namespace minilang {
struct ExecutionContext;
class StructFactory {
public:
  static Value construct(const ast::StructDeclaration& declaration, std::size_t count,
                         const std::function<Value(std::size_t)>& argument,
                         const std::function<Value(const ast::Expr&)>& evaluate);
  static Value named(ExecutionContext& context, const std::string& type,
                     const Array<std::string>& names, const Array<Value>& values);
};
}
#endif
