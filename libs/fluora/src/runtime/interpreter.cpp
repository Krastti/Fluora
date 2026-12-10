#include "fluora/runtime/interpreter.h"

#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/modules/statementExecutor.h"

#include <sstream>

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& outputStream,
                          Observer* trace) {
  std::istringstream emptyInput;
  execute(statements, emptyInput, outputStream, trace);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements,
    std::istream& inputStream,
    std::ostream& outputStream, Observer* trace
    )
  {
  const minilang::NativeFunctionRegistry nativeFunctions;
  execute(statements, inputStream, outputStream, nativeFunctions, trace);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
                          const minilang::NativeFunctionRegistry& nativeFunctions, Observer* trace) {
  std::istringstream emptyInput;
  execute(statements, emptyInput, output, nativeFunctions, trace);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                          std::ostream& output, const minilang::NativeFunctionRegistry& nativeFunctions,
                          Observer* trace) {
  minilang::ExecutionContext context(input, output, trace);

  context.nativeFunctions = &nativeFunctions;

  minilang::ExpressionEvaluator expressions(context);
  minilang::StatementExecutor executor(context, expressions);

  context.executeFunction = [&executor](const ast::Function& function, const Array<Value>& arguments) {
    return executor.executeFunction(function, arguments);
  };
  executor.executeStatements(statements);
}
