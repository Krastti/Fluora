#ifndef DATASTRUCTURES_EXPRESSION_TREE_H
#define DATASTRUCTURES_EXPRESSION_TREE_H

#include "smart_pointers/UniquePtr.h"
#include "ds/trees/BinaryTreeBase.h"
#include "fluora/ast/expressions.h"

#include <cstddef>
#include <string>

namespace ast {

class ExpressionTree : private BinaryTreeBase<Expr> {
public:
  ExpressionTree() = default;
  ExpressionTree(ExpressionTree&&) noexcept = default;
  ExpressionTree& operator=(ExpressionTree&&) noexcept = default;

  // Забирает узел из UniquePtr и делает его единственным узлом дерева.
  static ExpressionTree makeLeaf(UniquePtr<Expr> leaf);

  // Создаёт узел операции и присоединяет к нему два непустых дерева как левую и правую ветви.
  // После успешного объединения оба исходных дерева пусты.
  static ExpressionTree makeBinary(TokenType operation, ExpressionTree&& left, ExpressionTree&& right);

  // Первый индекс хранится в левой ветви, остальные деревья принадлежат узлу доступа
  static ExpressionTree makeIndex(std::string variable, ExpressionTree&& index,
                                  Array<ExpressionTree> additionalIndices = {});

  // Присоединяет выражение объекта как единственную ветвь доступа к полю
  static ExpressionTree makeField(ExpressionTree&& object, std::string field);

  void setPosition(const fluora::SourcePosition& position) const noexcept;

  // Указатель остаётся действительным, пока узел принадлежит живому дереву.
  [[nodiscard]] const Expr* getRoot() const noexcept;
  [[nodiscard]] std::size_t size() const noexcept;
};

}

#endif //DATASTRUCTURES_EXPRESSION_TREE_H
