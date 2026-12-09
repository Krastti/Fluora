#ifndef DATASTRUCTURES_LEXER_H
#define DATASTRUCTURES_LEXER_H

#include "ds/array/Array.h"
#include "fluora/lexer/token.h"
#include "fluora/lexer/lexerEvent.h"
#include "fluora/lexer/lexerState.h"

#include <string>


class Lexer {
private:
  static TokenType singleSymbolType(char symbol);

public:
  static Array<Token> tokenize(const std::string& source);
};

#endif //DATASTRUCTURES_LEXER_H
