#include "RuntimeSupport.h"

namespace minilang::bench {
namespace {
TEST(ExpressionInvalidAstBenchmarks, MalformedLiteralAndCallArguments) {
  Runtime runtime;
  const ast::StringLiteral badString("unquoted");
  measureError([&] { runtime.expressions.evaluate(badString); }, "строковый литерал", "rejectMalformedString");
  Array<std::string> fields;
  fields.push_back("x"); fields.push_back("y");
  Array<ast::ExpressionTree> defaults;
  defaults.push_back(expression("1"));
  const ast::StructDeclaration malformed("P", std::move(fields), std::move(defaults));
  runtime.context.structures.insert("P", &malformed);
  const auto tree = expression("P()");
  measureError([&] { runtime.expressions.evaluate(*tree.getRoot()); }, "по умолчанию", "rejectMissingDefault");

  Array<std::string> validFields;
  validFields.push_back("x");
  const ast::StructDeclaration valid("Q", std::move(validFields));
  runtime.context.structures.insert("Q", &valid);
  Array<ast::ExpressionTree> arguments;
  arguments.push_back(ast::ExpressionTree{});
  const ast::Call badCall("Q", std::move(arguments));
  measureError([&] { runtime.expressions.evaluate(badCall); }, "отсутствует аргумент структуры", "rejectMissingStructArgument");
}

TEST(StatementInvalidAstBenchmarks, MissingExpressionsAndInvalidFieldTarget) {
  Runtime runtime;
  Array<UniquePtr<ast::Statement>> ast;
  ast.push_back(UniquePtr<ast::Statement>(new ast::FieldAssignment(expression("1"), expression("2"))));
  measureError([&] { runtime.statements.executeStatements(ast); }, "присваивание полю", "rejectMissingFieldTarget");
  ast[0] = UniquePtr<ast::Statement>(new ast::Remember("x", {}));
  measureError([&] { runtime.statements.executeStatements(ast); }, "выражение remember", "rejectMissingRememberValue");
  ast[0] = UniquePtr<ast::Statement>(new ast::Print({}));
  measureError([&] { runtime.statements.executeStatements(ast); }, "выражение print", "rejectMissingPrintValue");
  ast[0] = UniquePtr<ast::Statement>(new ast::UpdateStatement({}));
  measureError([&] { runtime.statements.executeStatements(ast); }, "выражение изменения", "rejectMissingUpdateValue");
  ast[0] = UniquePtr<ast::Statement>(new ast::Return({}));
  measureError([&] { runtime.statements.executeStatements(ast); }, "вне вызова", "rejectReturnOutsideCall");
  ExecutionFrame frame{ExecutionFrame::Kind::Function};
  runtime.context.currentFrame = &frame;
  measureError([&] { runtime.statements.executeStatements(ast); }, "выражение return", "rejectMissingReturnValue");
  runtime.context.currentFrame = &runtime.context.rootFrame;
  ast[0] = UniquePtr<ast::Statement>(new ast::For("i", {}, {}));
  measureError([&] { runtime.statements.executeStatements(ast); }, "граница range", "rejectMissingRangeBound");
}
}
}
