#include "fluora/ast/expressionTree.h"

#include <stdexcept>
#include <utility>

namespace ast {

ExpressionTree ExpressionTree::makeLeaf(UniquePtr<Expr> leaf) {
  if (!leaf) throw std::invalid_argument("Ожидался лист дерева выражения");

  ExpressionTree tree;
  tree.root = leaf.release();
  tree.nodeCount = 1;
  return tree;
}

ExpressionTree ExpressionTree::makeBinary(const TokenType operation, ExpressionTree&& left, ExpressionTree&& right) {
  if (&left == &right || left.root == nullptr || right.root == nullptr) {
    throw std::invalid_argument("Ожидались два отдельных непустых дерева выражений");
  }

  // Сначала создаём узел операции. Если выделение памяти не удастся, обе ветви останутся у вызывающего кода.
  ExpressionTree tree;
  auto* node = new Binary(operation);
  node->left = std::exchange(left.root, nullptr);
  node->right = std::exchange(right.root, nullptr);
  node->left->parent = node;
  node->right->parent = node;

  tree.root = node;
  tree.nodeCount = left.nodeCount + right.nodeCount + 1;
  left.nodeCount = 0;
  right.nodeCount = 0;
  return tree;
}

ExpressionTree ExpressionTree::makeField(ExpressionTree&& object, std::string field) {
  if (!object.root) throw std::invalid_argument("Ожидался объект для доступа к полю");
  ExpressionTree tree;
  auto* node = new FieldAccess(std::move(field));
  node->left = std::exchange(object.root, nullptr);
  node->left->parent = node;
  tree.root = node;
  tree.nodeCount = object.nodeCount + 1;
  object.nodeCount = 0;
  return tree;
}

ExpressionTree ExpressionTree::makeIndex(std::string variable, ExpressionTree&& index,
                                         Array<ExpressionTree> additionalIndices) {
  if (!index.root) throw std::invalid_argument("Ожидалось выражение индекса массива");
  ExpressionTree tree;
  auto* node = new IndexAccess(std::move(variable));
  node->additionalIndices = std::move(additionalIndices);
  node->left = std::exchange(index.root, nullptr);
  node->left->parent = node;
  tree.root = node;
  tree.nodeCount = index.nodeCount + 1;
  index.nodeCount = 0;
  return tree;
}

void ExpressionTree::setPosition(const fluora::SourcePosition& position) const noexcept {
  if (root) root->position = position;
}

const Expr* ExpressionTree::getRoot() const noexcept {
  return root;
}

std::size_t ExpressionTree::size() const noexcept {
  return nodeCount;
}

}
