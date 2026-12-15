#include "fluora/runtime/interpreter.h"

#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/modules/statementExecutor.h"

#include <sstream>
#include <exception>
#include "fluora/native/execution/nativeRunSession.h"
#include "fluora/native/errors/nativeError.h"
#include "fluora/loader/loadState.h"

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& outputStream,
                          Observer* trace) {
  std::istringstream emptyInput;
  const fluora::NativeFunctionRegistry nativeFunctions;
  run(statements, emptyInput, outputStream, nativeFunctions, trace, false, nullptr);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements,
    std::istream& inputStream,
    std::ostream& outputStream, Observer* trace
    )
  {
  const fluora::NativeFunctionRegistry nativeFunctions;
  execute(statements, inputStream, outputStream, nativeFunctions, trace);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::ostream& output,
                          const fluora::NativeFunctionRegistry& nativeFunctions, Observer* trace) {
  std::istringstream emptyInput;
  run(statements, emptyInput, output, nativeFunctions, trace, false, nullptr);
}

void Interpreter::execute(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                          std::ostream& output, const fluora::NativeFunctionRegistry& nativeFunctions,
                          Observer* trace) {
  run(statements, input, output, nativeFunctions, trace, true, nullptr);
}

void Interpreter::run(const Array<UniquePtr<ast::Statement>>& statements, std::istream& input,
                      std::ostream& output, const fluora::NativeFunctionRegistry& nativeFunctions,
                      Observer* trace, bool inputAvailable, const Dict<const void*, std::string>* sources) {
  fluora::ExecutionContext context(input, output, trace);
  context.nativeFunctions = &nativeFunctions;
  context.nativeInputAvailable = inputAvailable;
  context.sources = sources;
  fluora::ExpressionEvaluator expressions(context);
  fluora::StatementExecutor executor(context, expressions);
  context.executeFunction = [&executor](const ast::Function& function, const Array<Value>& arguments) {
    return executor.executeFunction(function, arguments);
  };
  fluora::NativeRunSession session(context);
  context.nativeSession = &session;
  try {
    session.start(nativeFunctions.modules());
    executor.executeStatements(statements);
  } catch (fluora::NativeError& error) {
    for (const auto& secondary : session.finish()) error.secondaryErrors.push_back(secondary);
    throw;
  } catch (const std::exception& error) {
    const auto secondary = session.finish();
    if (secondary.size()) {
      fluora::NativeError combined(6, error.what());
      if (const auto* diagnostic = dynamic_cast<const fluora::RuntimeDiagnostic*>(&error)) {
        static_cast<fluora::RuntimeDiagnostic&>(combined) = *diagnostic;
      }
      combined.secondaryErrors = secondary;
      throw combined;
    }
    throw;
  } catch (...) { session.finish(); throw; }
  const auto errors = session.finish();
  if (errors.size()) {
    fluora::NativeError error(8, errors[0]);
    for (std::size_t i = 1; i < errors.size(); ++i) error.secondaryErrors.push_back(errors[i]);
    throw error;
  }
}

void Interpreter::execute(const fluora::PreparedProgram& program, std::istream& input, std::ostream& output, Observer* trace) {
  run(program.statements, input, output, program.nativeFunctions, trace, true, &program.sources);
}
void Interpreter::execute(const fluora::PreparedProgram& program, std::ostream& output, Observer* trace) {
  std::istringstream input;
  run(program.statements, input, output, program.nativeFunctions, trace, false, &program.sources);
}
