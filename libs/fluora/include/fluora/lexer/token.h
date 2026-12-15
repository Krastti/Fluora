#ifndef DATASTRUCTURES_TOKEN_H
#define DATASTRUCTURES_TOKEN_H

#include "fluora/lexer/tokenType.h"
#include "fluora/lexer/sourcePosition.h"

#include <string>

struct Token {
  TokenType type;
  std::string lexeme;
  fluora::SourcePosition position{};
};

#endif //DATASTRUCTURES_TOKEN_H
