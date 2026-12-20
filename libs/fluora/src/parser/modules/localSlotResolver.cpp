#include "parser/modules/localSlotResolver.h"

#include "ds/hash_table/HashTable.h"
#include "ast/statements.h"
#include "ast/visitors.h"

#include <cstddef>
#include <string>
#include <string_view>

namespace {

class LocalSlotResolver final : private ast::StatementVisitor, private ast::ExprVisitor {
public:
  explicit LocalSlotResolver(ast::Function& function) : function(function) {}

  void resolve() {
    for (const auto& parameter : function.parameters) addName(parameter);
    walkBody();
    for (const auto* name : candidates) {
      if (!ambiguous.contains(*name)) addName(*name);
    }
    registering = false;
    expression(function.result.getRoot());
    walkBody();
    while (pendingExpressions.size() != 0) {
      const auto* node = pendingExpressions[pendingExpressions.size() - 1];
      pendingExpressions.pop_back();
      node->accept(*this);
    }
  }

private:
  ast::Function& function;
  bool registering = true;
  HashTable<std::string_view, std::size_t> slots;
  HashTable<std::string_view, bool> ambiguous;
  Array<const std::string*> candidates;
  Array<const ast::Statement*> pendingStatements;
  Array<const ast::Expr*> pendingExpressions;

  // Как загрузчик исходников, обходим длинные цепочки и блоки без рекурсии
  void walkBody() {
    statements(function.body);
    while (pendingStatements.size() != 0) {
      const auto* node = pendingStatements[pendingStatements.size() - 1];
      pendingStatements.pop_back();
      node->accept(*this);
    }
  }

  void addName(const std::string& name) {
    if (slots.contains(name)) return;
    slots.insert(name, function.localSlotNames.size());
    function.localSlotNames.push_back(name);
  }

  [[nodiscard]] std::size_t findSlot(std::string_view name) const {
    if (ambiguous.contains(name)) return ast::noLocalSlot;
    if (const auto* slot = slots.find(name)) return *slot;
    return ast::noLocalSlot;
  }

  void markAmbiguous(std::string_view name) {
    if (registering && !ambiguous.contains(name)) ambiguous.insert(name, true);
  }

  void statements(const Array<UniquePtr<ast::Statement>>& body) {
    for (const auto& statement : body) pendingStatements.push_back(statement.get());
  }

  void expression(const ast::Expr* node) {
    if (!registering && node) pendingExpressions.push_back(node);
  }

  void visit(const ast::Remember& node) override {
    if (registering) {
      if (node.write != ast::VariableWrite::Assignment) candidates.push_back(&node.variable);
    } else {
      node.localSlot = findSlot(node.variable);
    }
    expression(node.right.getRoot());
  }

  void visit(const ast::ArrayDeclaration& node) override {
    if (registering) candidates.push_back(&node.variable);
    else node.localSlot = findSlot(node.variable);
    if (node.size.has_value()) expression(node.size.value().getRoot());
    for (const auto& initializer : node.initializers) expression(initializer.getRoot());
  }

  void visit(const ast::IndexAssignment& node) override {
    if (!registering) node.localSlot = findSlot(node.variable);
    expression(node.index.getRoot());
    for (const auto& index : node.additionalIndices) expression(index.getRoot());
    expression(node.right.getRoot());
  }

  void visit(const ast::FieldAssignment& node) override {
    expression(node.target.getRoot());
    expression(node.right.getRoot());
  }

  void visit(const ast::TryExcept& node) override {
    statements(node.body);
    statements(node.handler);
  }

  void visit(const ast::Throw& node) override { expression(node.expression.getRoot()); }

  void visit(const ast::When& node) override {
    expression(node.condition.getRoot());
    statements(node.thenBranch);
    statements(node.otherwiseBranch);
  }

  void visit(const ast::RepeatWhile& node) override {
    expression(node.condition.getRoot());
    statements(node.body);
  }

  void visit(const ast::For& node) override {
    markAmbiguous(node.variable);
    expression(node.stop.getRoot());
    statements(node.body);
  }

  void visit(const ast::Global& node) override { markAmbiguous(node.variable); }
  void visit(const ast::UpdateStatement& node) override { expression(node.expression.getRoot()); }
  void visit(const ast::Print& node) override { expression(node.forOutput.getRoot()); }
  void visit(const ast::Return& node) override { expression(node.expression.getRoot()); }

  void visit(const ast::IndexAccess& node) override {
    node.localSlot = findSlot(node.variable);
    expression(node.index());
    for (const auto& index : node.additionalIndices) expression(index.getRoot());
  }

  void visit(const ast::Call& node) override {
    for (const auto& argument : node.arguments) expression(argument.getRoot());
  }

  void visit(const ast::Binary& node) override {
    expression(node.leftOperand());
    expression(node.rightOperand());
  }

  void visit(const ast::Identifier& node) override { node.localSlot = findSlot(node.name); }
  void visit(const ast::Update& node) override { node.localSlot = findSlot(node.variable); }
  void visit(const ast::FieldAccess& node) override { expression(node.object()); }
  void visit(const ast::NumberLiteral&) override {}
  void visit(const ast::IntegerLiteral&) override {}
  void visit(const ast::StringLiteral&) override {}
  void visit(const ast::StructDeclaration&) override {}
  void visit(const ast::Function&) override {}
  void visit(const ast::BreakStatement&) override {}
  void visit(const ast::ContinueStatement&) override {}
};

}

void resolveLocalSlots(ast::Function& function) {
  LocalSlotResolver(function).resolve();
}
