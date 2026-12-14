// ReSharper disable CppMemberFunctionMayBeConst
#include "fluora/parser/modules/ParseContext.h"
#include <stdexcept>

ParseContext::ParseContext(const Array<Token>& tokens) : tokens_(tokens) {
  if (tokens.size() == 0 || tokens[tokens.size() - 1].type != TokenType::EndOfFile) {
    throw std::invalid_argument("Ожидался токен конца файла");
  }
}

void ParseContext::moveTo(const std::size_t position) {
  if (position > tokens_.size()) throw std::invalid_argument("Позиция за пределами токенов");
  position_ = position;
}

const Token& ParseContext::at(const std::size_t position) const {
  if (position >= tokens_.size()) throw std::invalid_argument("Чтение за пределами токенов");
  return tokens_[position];
}

const Token& ParseContext::requireToken(const std::size_t position, const TokenType expected, const char* message) {
  if (position >= tokens_.size() || tokens_[position].type != expected) {
    throw std::invalid_argument(message);
  }
  return tokens_[position];
}
