#include "runtime/interpreter.h"

#include "runtime/modules/executionContext.h"
#include "runtime/modules/expressionEvaluator.h"
#include "runtime/modules/statementExecutor.h"

#include <sstream>

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& outputStream,
                          Observer* trace) {
  std::istringstream emptyInput;
  execute(statements, emptyInput, outputStream, trace);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& inputStream,
                          std::ostream& outputStream, Observer* trace) {
  minilang::ExecutionContext context(inputStream, outputStream, trace);
  minilang::ExpressionEvaluator expressions(context);
  minilang::StatementExecutor executor(context, expressions);
  context.executeFunction = [&executor](const ast::Function& function, const Array<Value>& arguments) {
    return executor.executeFunction(function, arguments);
  };
  executor.executeStatements(statements);
}
