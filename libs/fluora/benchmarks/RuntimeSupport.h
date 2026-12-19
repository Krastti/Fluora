#ifndef DATASTRUCTURES_INTERPRETER_BENCHMARK_RUNTIME_SUPPORT_H
#define DATASTRUCTURES_INTERPRETER_BENCHMARK_RUNTIME_SUPPORT_H

#include "BenchmarkSupport.h"
#include "runtime/modules/executionContext.h"
#include "runtime/modules/expressionEvaluator.h"
#include "runtime/modules/statementExecutor.h"

namespace fluora::bench {

struct Runtime {
  std::istringstream input;
  std::ostringstream output;
  ExecutionContext context;
  ExpressionEvaluator expressions;
  StatementExecutor statements;

  explicit Runtime(const std::string& text = "")
    : input(text), context(input, output), expressions(context), statements(context, expressions) {
    context.executeFunction = [&](const ast::Function& function, const Array<Value>& arguments) {
      return statements.executeFunction(function, arguments);
    };
  }
};

}

#endif
