#ifndef DATASTRUCTURES_INTERPRETER_BENCHMARK_RUNTIME_SUPPORT_H
#define DATASTRUCTURES_INTERPRETER_BENCHMARK_RUNTIME_SUPPORT_H

#include "BenchmarkSupport.h"
#include "fluora/runtime/modules/executionContext.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
#include "fluora/runtime/modules/statementExecutor.h"

namespace minilang::bench {

struct Runtime {
  std::istringstream input;
  std::ostringstream output;
  ExecutionContext context;
  ExpressionEvaluator expressions;
  StatementExecutor statements;

  explicit Runtime(const std::string& text = "", RuntimeObserver* observer = nullptr)
    : input(text), context(input, output, observer), expressions(context), statements(context, expressions) {
    context.executeFunction = [&](const ast::Function& function, const Array<Value>& arguments) {
      return statements.executeFunction(function, arguments);
    };
  }
};

struct CountingObserver : RuntimeObserver {
  std::size_t statements = 0;
  std::size_t expressions = 0;
  std::size_t leaves = 0;
  std::size_t results = 0;
  bool throwOnLeave = false;

  void enterStatement(const ast::Statement&) override { ++statements; }
  void enterExpression(const ast::Expr&) override { ++expressions; }
  void leaveCall(const Value* value) override {
    ++leaves;
    if (value) ++results;
    if (throwOnLeave) throw std::runtime_error("observer failure");
  }
};

}

#endif
