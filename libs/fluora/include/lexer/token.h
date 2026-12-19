#ifndef DATASTRUCTURES_TOKEN_H
#define DATASTRUCTURES_TOKEN_H

#include "lexer/tokenType.h"
#include "lexer/sourcePosition.h"

#include <string>

struct Token {
  TokenType type;
  std::string lexeme;
  fluora::SourcePosition position{};
};

#endif //DATASTRUCTURES_TOKEN_H
