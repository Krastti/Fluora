#ifndef DATASTRUCTURES_PARSECONTEXT_H
#define DATASTRUCTURES_PARSECONTEXT_H

#include "ds/array/Array.h"
#include "fluora/lexer/token.h"
#include "fluora/parser/modules/parseContextMachine.h"
#include <cstddef>

class ParseContext {
public:
  explicit ParseContext(const Array<Token>& tokens);

  ParseContext(const ParseContext&) = delete;
  ParseContext& operator=(const ParseContext&) = delete;

  [[nodiscard]] const Array<Token>& tokens() const {
    return tokens_;
  }

  [[nodiscard]] std::size_t position() const {
    return position_;
  }

  [[nodiscard]] ParseContextMachine& machine() {
    return machine_;
  }

  void moveTo(std::size_t position);

  [[nodiscard]] const Token& at(std::size_t position) const;

  // Проверяет токен без сдвига курсора, сообщение задаёт вызывающий компонент
  const Token& requireToken(
    std::size_t position, TokenType expected, const char* message
  );

private:
  ParseContextMachine machine_;
  const Array<Token>& tokens_;
  std::size_t position_ = 0;
};

#endif
