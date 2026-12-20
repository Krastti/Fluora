#include <gtest/gtest.h>

#include "ast/expressionTree.h"
#include "lexer/lexer.h"
#include "loader/programLoader.h"
#include "parser/modules/ParseContext.h"
#include "parser/parser.h"
#include "environment/environment.h"
#include "runtime/modules/executionContext.h"
#include "runtime/modules/expressionEvaluator.h"
#include "runtime/modules/statementExecutor.h"

#include <limits>
#include <locale>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>

namespace {
ast::ExpressionTree number(const char* text) {
  return ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new ast::NumberLiteral(text)));
}
}

TEST(BasicExpressionTree, EmptyTreeHasNoRoot) {
  ast::ExpressionTree tree;
  EXPECT_EQ(tree.getRoot(), nullptr);
  EXPECT_EQ(tree.size(), 0u);
}

TEST(BasicExpressionTree, LeafOwnsItsNode) {
  auto tree = number("2");
  ASSERT_NE(tree.getRoot(), nullptr);
  EXPECT_EQ(tree.size(), 1u);
}

TEST(BasicExpressionTree, BinaryHasTwoOperands) {
  auto tree = ast::ExpressionTree::makeBinary(TokenType::Plus, number("2"), number("3"));
  const auto* sum = dynamic_cast<const ast::Binary*>(tree.getRoot());
  ASSERT_NE(sum, nullptr);
  EXPECT_EQ(sum->operation, TokenType::Plus);
  EXPECT_NE(sum->leftOperand(), nullptr);
  EXPECT_NE(sum->rightOperand(), nullptr);
  EXPECT_EQ(tree.size(), 3u);
}

TEST(BasicExpressionTree, FieldHasObjectAndName) {
  auto tree = ast::ExpressionTree::makeField(number("2"), "x");
  const auto* field = dynamic_cast<const ast::FieldAccess*>(tree.getRoot());
  ASSERT_NE(field, nullptr);
  EXPECT_EQ(field->field, "x");
  EXPECT_NE(field->object(), nullptr);
  EXPECT_EQ(tree.size(), 2u);
}

TEST(BasicExpressionTree, MoveTransfersOwnership) {
  auto source = number("2");
  auto target = std::move(source);
  EXPECT_EQ(source.getRoot(), nullptr);
  EXPECT_EQ(target.size(), 1u);
  source = std::move(target);
  EXPECT_EQ(source.size(), 1u);
  EXPECT_EQ(target.getRoot(), nullptr);
}

TEST(BasicExpressionTree, RejectsEmptyOperands) {
  EXPECT_THROW(ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>{}), std::invalid_argument);
  EXPECT_THROW(ast::ExpressionTree::makeField({}, "x"), std::invalid_argument);
  EXPECT_THROW(ast::ExpressionTree::makeBinary(TokenType::Plus, number("2"), {}), std::invalid_argument);
}

TEST(BasicEnvironment, AssignCreatesAndReplacesValue) {
  fluora::Environment environment;
  environment.assign("x", 2.0);
  EXPECT_EQ(std::get<double>(environment.lookup("x")), 2.0);
  environment.assign("x", 3.0);
  EXPECT_EQ(std::get<double>(environment.lookup("x")), 3.0);
}

TEST(BasicEnvironment, MutableLookupChangesValue) {
  fluora::Environment environment;
  environment.assign("x", 2.0);
  environment.lookupMutable("x") = 3.0;
  EXPECT_EQ(std::get<double>(environment.lookup("x")), 3.0);
}

TEST(BasicEnvironment, ResetRemovesVariables) {
  fluora::Environment environment;
  environment.assign("x", 2.0);
  environment.reset();
  EXPECT_THROW(static_cast<void>(environment.lookup("x")), std::invalid_argument);
  EXPECT_THROW(environment.lookupMutable("x"), std::invalid_argument);
}

TEST(BasicEnvironment, LoopVariableExistsOnlyInsideCallback) {
  fluora::Environment environment;
  environment.withLoopVariable("i", [&](auto& value) {
    value = 2.0;
    EXPECT_EQ(std::get<double>(environment.lookup("i")), 2.0);
  });
  EXPECT_THROW(static_cast<void>(environment.lookup("i")), std::invalid_argument);
}

TEST(BasicEnvironment, FunctionScopeBindsParameterAndReturnsValue) {
  fluora::Environment environment;
  Array<std::string> parameters;
  parameters.push_back("x");
  Array<fluora::Value> arguments;
  arguments.push_back(2.0);
  auto result = environment.withFunctionScope(parameters, arguments, [&] {
    return environment.lookup("x");
  });
  EXPECT_EQ(std::get<double>(result), 2.0);
  EXPECT_THROW(static_cast<void>(environment.lookup("x")), std::invalid_argument);
}

TEST(BasicParseContext, ReadsTokensAndMovesCursor) {
  const auto tokens = Lexer::tokenize("print 2");
  ParseContext context(tokens);
  EXPECT_EQ(&context.tokens(), &tokens);
  EXPECT_EQ(context.position(), 0u);
  context.moveTo(1);
  EXPECT_EQ(context.position(), 1u);
  EXPECT_EQ(context.at(1).lexeme, "2");
  EXPECT_EQ(context.requireToken(1, TokenType::Number, "число").lexeme, "2");
}

TEST(BasicParseContext, RejectsInvalidPositionsAndTypes) {
  const auto tokens = Lexer::tokenize("2");
  ParseContext context(tokens);
  EXPECT_THROW(static_cast<void>(context.at(tokens.size())), std::invalid_argument);
  EXPECT_THROW(context.moveTo(tokens.size() + 1), std::invalid_argument);
  EXPECT_THROW(context.requireToken(0, TokenType::Print, "print"), std::invalid_argument);
}

TEST(BasicLoader, LoadsEmptyProgram) {
  const auto program = fluora::ProgramLoader::load("");
  EXPECT_EQ(program.statements.size(), 0u);
  ASSERT_EQ(program.tokens.size(), 1u);
  EXPECT_EQ(program.tokens[0].type, TokenType::EndOfFile);
}

TEST(BasicLoader, LoadsSinglePrint) {
  const auto program = fluora::ProgramLoader::load("print 2");
  ASSERT_EQ(program.statements.size(), 1u);
  EXPECT_NE(dynamic_cast<const ast::Print*>(program.statements[0].get()), nullptr);
}

class BasicRuntime : public testing::Test {
protected:
  std::istringstream input;
  std::ostringstream output;
  fluora::ExecutionContext context{input, output};
  fluora::ExpressionEvaluator expressions{context};
  fluora::StatementExecutor statements{context, expressions};
};

TEST_F(BasicRuntime, EvaluatesLiteral) {
  ast::NumberLiteral literal("2");
  EXPECT_EQ(std::get<double>(expressions.evaluate(literal)), 2.0);
}

TEST_F(BasicRuntime, ReadsFieldThroughDerivedIdentifier) {
  struct Alias : ast::Identifier {
    Alias() : ast::Identifier("missing"), target("point") {}
    void accept(ast::ExprVisitor& visitor) const override { target.accept(visitor); }
    ast::Identifier target;
  };

  fluora::StructValue point(UniquePtr<fluora::StructInstance>(new fluora::StructInstance{}));
  point.get().fields.insert("x", 7.0);
  context.environment.assign("point", std::move(point));

  const auto field = ast::ExpressionTree::makeField(
    ast::ExpressionTree::makeLeaf(UniquePtr<ast::Expr>(new Alias)), "x");
  EXPECT_EQ(std::get<double>(expressions.evaluate(*field.getRoot())), 7.0);
}

TEST_F(BasicRuntime, NumericLiteralIgnoresGlobalLocale) {
  struct CommaPunctuation : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
  };
  struct LocaleGuard {
    std::locale original = std::locale();
    ~LocaleGuard() { std::locale::global(original); }
  } guard;
  std::locale::global(std::locale(std::locale::classic(), new CommaPunctuation));
  ast::NumberLiteral literal("1.25");
  EXPECT_EQ(std::get<double>(expressions.evaluate(literal)), 1.25);
}

TEST_F(BasicRuntime, RejectsMalformedAndOutOfRangeNumericLiterals) {
  for (const char* text : {"", " 1", "+1", "1x", "1e9999", "1e-9999", "nan", "inf"}) {
    ast::NumberLiteral literal(text);
    EXPECT_THROW(expressions.evaluate(literal), std::invalid_argument) << text;
  }
}

TEST_F(BasicRuntime, DiscardedUpdateStillChangesVariable) {
  context.environment.assign("x", 2.0);
  ast::Update update("x", TokenType::Increment, false);
  expressions.evaluateDiscarded(update);
  EXPECT_EQ(std::get<double>(expressions.lookupNumber("x")), 3.0);
}

TEST_F(BasicRuntime, ConditionRequiresBoolean) {
  auto condition = ast::ExpressionTree::makeBinary(TokenType::Less, number("2"), number("3"));
  EXPECT_TRUE(expressions.evaluateCondition(condition, "when"));
  EXPECT_THROW(expressions.evaluateCondition(number("2"), "when"), std::invalid_argument);
}

TEST_F(BasicRuntime, ResolvesVariableAssignmentTarget) {
  context.environment.assign("x", 2.0);
  ast::Identifier name("x");
  expressions.resolveTarget(name) = 3.0;
  EXPECT_EQ(std::get<double>(expressions.lookupNumber("x")), 3.0);
}

TEST_F(BasicRuntime, ExecutesSinglePrint) {
  const auto program = Parser::parse(Lexer::tokenize("print 2"));
  statements.executeStatements(program);
  EXPECT_EQ(output.str(), "2\n");
}

TEST_F(BasicRuntime, ExecutesFunctionDirectly) {
  const auto program = Parser::parse(Lexer::tokenize("function f(): 2 end"));
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  EXPECT_EQ(std::get<int>(statements.executeFunction(*function, {}).value()), 2);
}

TEST_F(BasicRuntime, EvaluatesIntegerLiteralAndRejectsOutOfRange) {
  EXPECT_EQ(std::get<int>(expressions.evaluate(ast::IntegerLiteral("-42"))), -42);
  EXPECT_THROW(expressions.evaluate(ast::IntegerLiteral(std::string(40, '9'))), std::invalid_argument);
}

TEST(BasicEvaluator, KeepsIntegerArithmeticAndPromotesDivisionAndMixedOperands) {
  using fluora::ExpressionEvaluator;
  EXPECT_EQ(std::get<int>(ExpressionEvaluator::applyNumericOperation(TokenType::Plus, 2, 3)), 5);
  EXPECT_EQ(std::get<double>(ExpressionEvaluator::applyNumericOperation(TokenType::Slash, 5, 2)), 2.5);
  EXPECT_EQ(std::get<double>(ExpressionEvaluator::applyNumericOperation(TokenType::Star, 2.5, 2)), 5.0);
  EXPECT_TRUE(std::get<bool>(ExpressionEvaluator::applyNumericOperation(TokenType::EqualEqual, 2, 2.0)));
  const int minimum = std::numeric_limits<int>::min();
  EXPECT_EQ(std::get<int>(ExpressionEvaluator::applyNumericOperation(TokenType::Percent, minimum, -1)), 0);
}

TEST_F(BasicRuntime, RejectsIntegerOverflowBeforeAssignment) {
  const int maximum = std::numeric_limits<int>::max();
  const int minimum = std::numeric_limits<int>::min();
  context.environment.assign("x", maximum);
  ast::Update update("x", TokenType::Increment, true);
  EXPECT_THROW(expressions.evaluate(update), std::invalid_argument);
  EXPECT_EQ(std::get<int>(expressions.lookupNumber("x")), maximum);
  EXPECT_THROW(expressions.applyNumericOperation(TokenType::Minus, minimum, 1), std::invalid_argument);
  EXPECT_THROW(expressions.applyNumericOperation(TokenType::Star, minimum, -1), std::invalid_argument);
}

TEST(BasicEvaluator, AddsNumbersAndFormatsResult) {
  const auto value = fluora::ExpressionEvaluator::applyNumericOperation(TokenType::Plus, 2.0, 3.0);
  EXPECT_EQ(std::get<double>(value), 5.0);
  EXPECT_EQ(fluora::ExpressionEvaluator::formatValue(value), "5.0");
}

TEST_F(BasicRuntime, ContextKeepsStreams) {
  EXPECT_EQ(&context.input, &input);
  EXPECT_EQ(&context.output, &output);
}

TEST(BasicStructValue, CopyOwnsIndependentInstance) {
  fluora::StructValue original(UniquePtr<fluora::StructInstance>(new fluora::StructInstance{}));
  original.get().typeName = "Point";
  auto copy = original;
  copy.get().typeName = "Other";
  const auto& constant = original;
  EXPECT_EQ(constant.get().typeName, "Point");
  original = copy;
  EXPECT_EQ(original.get().typeName, "Other");
}

TEST(BasicStructValue, MoveTransfersInstance) {
  fluora::StructValue original(UniquePtr<fluora::StructInstance>(new fluora::StructInstance{}));
  original.get().typeName = "Point";
  auto moved = std::move(original);
  EXPECT_EQ(moved.get().typeName, "Point");
  EXPECT_THROW(original.get(), std::logic_error);
  original = std::move(moved);
  EXPECT_EQ(original.get().typeName, "Point");
  const auto& constant = moved;
  EXPECT_THROW(static_cast<void>(constant.get()), std::logic_error);
}

TEST(BasicStructValue, RejectsNullInstance) {
  EXPECT_THROW(fluora::StructValue(UniquePtr<fluora::StructInstance>{}), std::invalid_argument);
}

TEST_F(BasicRuntime, RejectsNonNumericVariable) {
  context.environment.assign("x", std::string("text"));
  EXPECT_THROW(static_cast<void>(expressions.lookupNumber("x")), std::invalid_argument);
}

TEST_F(BasicRuntime, RejectsLiteralAsAssignmentTarget) {
  ast::NumberLiteral literal("2");
  EXPECT_THROW(expressions.resolveTarget(literal), std::invalid_argument);
}

TEST(BasicEvaluator, RejectsDivisionByZero) {
  EXPECT_THROW(fluora::ExpressionEvaluator::applyNumericOperation(TokenType::Slash, 2, 0),
               std::invalid_argument);
}

TEST(BasicParseContext, RequiresEndOfFile) {
  const Array<Token> tokens;
  EXPECT_THROW(ParseContext context(tokens), std::invalid_argument);
}

TEST(BasicEnvironment, RemovesLoopScopeAfterException) {
  fluora::Environment environment;
  EXPECT_THROW(environment.withLoopVariable("i", [](auto&) {
    throw std::invalid_argument("stop");
  }), std::invalid_argument);
  EXPECT_THROW(static_cast<void>(environment.lookup("i")), std::invalid_argument);
}

TEST(BasicEnvironment, RejectsWrongArgumentCount) {
  fluora::Environment environment;
  Array<std::string> parameters;
  parameters.push_back("x");
  const auto run = [] { return fluora::Value{2.0}; };
  Array<fluora::Value> arguments;
  arguments.push_back(2.0);
  EXPECT_EQ(std::get<double>(environment.withFunctionScope(parameters, arguments, run)), 2.0);
  EXPECT_THROW(environment.withFunctionScope(parameters, {}, run), std::invalid_argument);
}

TEST(BasicEnvironment, GlobalBindingWritesThroughAndEndsWithCallFrame) {
  fluora::Environment environment;
  environment.assign("counter", 1.0);
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    environment.bindGlobal("counter");
    environment.bindGlobal("counter");
    environment.assign("counter", 2.0);
    EXPECT_EQ(std::get<double>(environment.lookup("counter")), 2.0);
    environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
      environment.assign("counter", 99.0);
      return 0.0;
    });
    EXPECT_EQ(std::get<double>(environment.lookup("counter")), 2.0);
    return 0.0;
  });
  EXPECT_EQ(std::get<double>(environment.lookup("counter")), 2.0);
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    environment.assign("counter", 3.0);
    return 0.0;
  });
  EXPECT_EQ(std::get<double>(environment.lookup("counter")), 2.0);
}

TEST(BasicEnvironment, RejectsInvalidGlobalBindingsAndShadowing) {
  fluora::Environment environment;
  environment.assign("x", 1.0);
  EXPECT_THROW(environment.bindGlobal("x"), std::invalid_argument);
  Array<std::string> parameters;
  parameters.push_back("x");
  Array<fluora::Value> arguments;
  arguments.push_back(2.0);
  environment.withFunctionScope(parameters, arguments, [&]() -> fluora::Value {
    EXPECT_THROW(environment.bindGlobal("x"), std::invalid_argument);
    return 0.0;
  });
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    EXPECT_THROW(environment.bindGlobal("missing"), std::invalid_argument);
    environment.withLoopVariable("x", [&](auto&) {
      EXPECT_THROW(environment.bindGlobal("x"), std::invalid_argument);
    });
    environment.bindGlobal("x");
    EXPECT_THROW(environment.declareConstant("x", 3.0), std::invalid_argument);
    EXPECT_THROW(environment.withLoopVariable("x", [](auto&) {}), std::invalid_argument);
    return 0.0;
  });
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    environment.assign("x", 2.0);
    EXPECT_THROW(environment.bindGlobal("x"), std::invalid_argument);
    return 0.0;
  });
}

TEST(BasicEnvironment, GlobalBindingPreservesConstantsAndUnwindsAfterFailure) {
  fluora::Environment environment;
  environment.declareConstant("fixed", 10.0);
  environment.assign("x", 1.0);
  const auto failInScope = [&]() -> fluora::Value {
    environment.bindGlobal("fixed");
    EXPECT_EQ(std::get<double>(environment.lookup("fixed")), 10.0);
    EXPECT_THROW(environment.assign("fixed", 2.0), std::invalid_argument);
    EXPECT_THROW(environment.lookupMutable("fixed"), std::invalid_argument);
    environment.bindGlobal("x");
    throw std::invalid_argument("ошибка тела");
  };
  EXPECT_THROW(environment.withFunctionScope({}, {}, failInScope), std::invalid_argument);
  environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    environment.assign("x", 5.0);
    return 0.0;
  });
  EXPECT_EQ(std::get<double>(environment.lookup("x")), 1.0);
}

TEST(BasicStatementExecutor, ExecutesGlobalBindingThroughVisitor) {
  std::istringstream input;
  std::ostringstream output;
  fluora::ExecutionContext context{input, output};
  fluora::ExpressionEvaluator expressions(context);
  fluora::StatementExecutor statements(context, expressions);
  context.environment.assign("x", 1.0);
  context.environment.withFunctionScope({}, {}, [&]() -> fluora::Value {
    Array<UniquePtr<ast::Statement>> body;
    body.push_back(UniquePtr<ast::Statement>(new ast::Global("x")));
    body.push_back(UniquePtr<ast::Statement>(new ast::Remember("x", number("4"))));
    statements.executeStatements(body);
    return 0.0;
  });
  EXPECT_EQ(std::get<double>(context.environment.lookup("x")), 4.0);
}
