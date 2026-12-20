#include "ast/expressionTree.h"
#include "ast/expressions.h"
#include "ast/statements.h"
#include "ast/visitors.h"

#include <charconv>
#include <cmath>
#include <locale>
#include <sstream>
#include <system_error>
#include <utility>

namespace {
// Сохраняем быстрый разбор там, где он доступен, и поддерживаем libc++ без from_chars для double
template<typename Number>
bool parseNumberLiteral(const std::string& text, Number& number) {
  if (text.empty() || text.front() == '+') return false;
  if constexpr (requires { std::from_chars(text.data(), text.data() + text.size(), number); }) {
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, number);
    return result.ec == std::errc{} && result.ptr == end;
  } else {
    std::istringstream input(text);
    input.imbue(std::locale::classic());
    input >> std::noskipws >> number;
    if (!input || !input.eof()) return false;
    // Ненулевая мантисса не должна незаметно округляться в ноль при выходе за диапазон
    return number != 0 || text.find_first_of("123456789") >= text.find_first_of("eE");
  }
}

Optional<double> decodeNumberLiteral(const std::string& lexeme) {
  double number = 0.0;
  // Ошибка остаётся отложенной до вычисления узла
  if (!parseNumberLiteral(lexeme, number) || !std::isfinite(number)) return {};
  return Optional{number};
}

Optional<int> decodeIntegerLiteral(const std::string& lexeme) {
  int number = 0;
  if (!parseNumberLiteral(lexeme, number) || !std::isfinite(number)) return {};
  return Optional{number};
}
}

namespace ast {

FieldAccess::FieldAccess(std::string field) : field(std::move(field)) {}

StructDeclaration::StructDeclaration(std::string name, Array<std::string> fields,
                                     Array<ExpressionTree> defaults)
    : name(std::move(name)), fields(std::move(fields)), defaults(std::move(defaults)) {}

FieldAssignment::FieldAssignment(ExpressionTree target, ExpressionTree right)
    : target(std::move(target)), right(std::move(right)) {}

void FieldAccess::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void StructDeclaration::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void FieldAssignment::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

NumberLiteral::NumberLiteral(std::string lexeme)
  : lexeme(std::move(lexeme)), parsedNumber(decodeNumberLiteral(this->lexeme)) {}

IntegerLiteral::IntegerLiteral(std::string lexeme)
  : lexeme(std::move(lexeme)), parsedNumber(decodeIntegerLiteral(this->lexeme)) {}

StringLiteral::StringLiteral(std::string lexeme) : lexeme(std::move(lexeme)) {}

Identifier::Identifier(std::string name) : name(std::move(name)) {}

Call::Call(std::string name, Array<ExpressionTree> arguments)
    : name(std::move(name)), arguments(std::move(arguments)) {}

Call::~Call() = default;

Binary::Binary(const TokenType operation) : operation(operation) {}

Update::Update(std::string variable, const TokenType operation, const bool postfix)
    : variable(std::move(variable)), operation(operation), postfix(postfix) {}

Remember::Remember(std::string variable, ExpressionTree right, const TokenType operation,
                   const bool isConstant, const VariableWrite write)
    : variable(std::move(variable)), right(std::move(right)), operation(operation), isConstant(isConstant), write(write) {}

UpdateStatement::UpdateStatement(ExpressionTree expression) : expression(std::move(expression)) {}

Print::Print(ExpressionTree forOutput) : forOutput(std::move(forOutput)) {}

Throw::Throw(ExpressionTree expression) : expression(std::move(expression)) {}

Return::Return(ExpressionTree expression) : expression(std::move(expression)) {}

When::When(ExpressionTree condition, Array<UniquePtr<Statement>> thenBranch,
           Array<UniquePtr<Statement>> otherwiseBranch)
    : condition(std::move(condition)),
      thenBranch(std::move(thenBranch)),
      otherwiseBranch(std::move(otherwiseBranch)) {}

RepeatWhile::RepeatWhile(ExpressionTree condition, Array<UniquePtr<Statement>> body)
    : condition(std::move(condition)), body(std::move(body)) {}

For::For(std::string variable, ExpressionTree stop, Array<UniquePtr<Statement>> body)
    : variable(std::move(variable)), stop(std::move(stop)), body(std::move(body)) {}

Function::Function(std::string name, Array<std::string> parameters, ExpressionTree result,
                   Array<UniquePtr<Statement>> body)
    : name(std::move(name)), parameters(std::move(parameters)), body(std::move(body)),
      result(std::move(result)) {}

Global::Global(std::string variable) : variable(std::move(variable)) {}

ArrayDeclaration::ArrayDeclaration(std::string variable, Optional<ExpressionTree> size,
                                   Array<ExpressionTree> initializers, const bool isDeclaration)
    : variable(std::move(variable)), size(std::move(size)), initializers(std::move(initializers)),
      isDeclaration(isDeclaration) {}

IndexAssignment::IndexAssignment(std::string variable, ExpressionTree index, ExpressionTree right,
                                 Array<ExpressionTree> additionalIndices)
    : variable(std::move(variable)), index(std::move(index)), additionalIndices(std::move(additionalIndices)),
      right(std::move(right)) {}

ArrayInitializer::ArrayInitializer(Array<ExpressionTree> elements) : elements(std::move(elements)) {}
ArrayInitializer::~ArrayInitializer() = default;

void ArrayInitializer::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void ExprVisitor::visit(const ArrayInitializer& node) {
  for (const auto& element : node.elements) element.getRoot()->accept(*this);
}

IndexAccess::~IndexAccess() = default;

IndexAccess::IndexAccess(std::string variable) : variable(std::move(variable)) {}

void NumberLiteral::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void IntegerLiteral::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void Identifier::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void StringLiteral::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void Call::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void Binary::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void Update::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

void Global::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void Remember::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void UpdateStatement::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void BreakStatement::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void ContinueStatement::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void Print::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void Return::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void Throw::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void TryExcept::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void When::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void RepeatWhile::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void For::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void Function::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void ArrayDeclaration::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void IndexAssignment::accept(StatementVisitor& visitor) const {
  visitor.visit(*this);
}

void IndexAccess::accept(ExprVisitor& visitor) const {
  visitor.visit(*this);
}

}
