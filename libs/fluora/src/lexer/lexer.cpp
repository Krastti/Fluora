#include "fluora/lexer/lexer.h"

#include "state_machine/StateMachine.h"
#include <cstddef>
#include <stdexcept>
#include <string>

namespace {
using State = LexerState;
using Event = LexerEvent;

bool isDigit(const char symbol) {
  return symbol >= '0' && symbol <= '9';
}

bool isIdentifierStart(const char symbol) {
  return (symbol >= 'a' && symbol <= 'z') ||
         (symbol >= 'A' && symbol <= 'Z') || symbol == '_';
}

LexerEvent classify(const char symbol) {
  if (isDigit(symbol)) return LexerEvent::Digit;
  if (isIdentifierStart(symbol)) return LexerEvent::WordStart;

  switch (symbol) {
    case ' ':
    case '\t':
      return LexerEvent::Space;
    case '"':
      return LexerEvent::Quote;
    case '=':
      return LexerEvent::EqualsSign;
    case '<':
      return LexerEvent::LessSign;
    case '>':
      return LexerEvent::GreaterSign;
    case '+':
      return LexerEvent::PlusSign;
    case '-':
      return LexerEvent::MinusSign;
    case '.':
      return LexerEvent::Dot;
    case '!':
      return LexerEvent::Bang;
    case '*':
    case '/':
    case '%':
    case '[':
    case ']':
    case '{':
    case '}':
    case '(':
    case ')':
    case ':':
    case ',':
      return LexerEvent::SingleSymbol;
    case '\r':
      return LexerEvent::CR;
    case '\n':
      return LexerEvent::LF;
    default:
      return LexerEvent::Other;
  }
}

StateMachine<State, Event> makeLexerMachine() {
  StateMachine<State, Event> machine(State::Start);
  machine.addTransition(State::Start, State::ReadingNumber, Event::Digit);
  machine.addTransition(State::Start, State::ReadingWord, Event::WordStart);
  machine.addTransition(State::ReadingNumber, State::ReadingNumber, Event::Digit);
  machine.addTransition(State::ReadingNumber, State::AfterDecimalPoint, Event::Dot);
  machine.addTransition(State::AfterDecimalPoint, State::ReadingFraction, Event::Digit);
  machine.addTransition(State::ReadingFraction, State::ReadingFraction, Event::Digit);
  machine.addTransition(State::ReadingWord, State::ReadingWord, Event::WordStart);
  machine.addTransition(State::ReadingWord, State::ReadingWord, Event::Digit);

  machine.addTransition(State::Start, State::ReadingString, Event::Quote);
  machine.addTransition(State::ReadingString, State::StringClosed, Event::Quote);

  constexpr Event stringContentEvents[] = {
    Event::WordStart, Event::Digit, Event::Space, Event::EqualsSign,
    Event::LessSign, Event::GreaterSign, Event::PlusSign, Event::MinusSign,
    Event::Dot, Event::Bang, Event::SingleSymbol, Event::Other
  };
  for (Event event : stringContentEvents) {
    machine.addTransition(State::ReadingString, State::ReadingString, event);
  }

  machine.addTransition(State::Start, State::AfterEquals, Event::EqualsSign);
  machine.addTransition(State::Start, State::AfterLess, Event::LessSign);
  machine.addTransition(State::Start, State::AfterGreater, Event::GreaterSign);
  machine.addTransition(State::Start, State::AfterPlus, Event::PlusSign);
  machine.addTransition(State::Start, State::AfterMinus, Event::MinusSign);
  machine.addTransition(State::Start, State::AfterBang, Event::Bang);
  machine.addTransition(State::Start, State::SingleSymbol, Event::SingleSymbol);
  machine.addTransition(State::Start, State::SingleSymbol, Event::Dot);
  machine.addTransition(State::AfterEquals, State::TwoCharOperator, Event::EqualsSign);
  machine.addTransition(State::AfterLess, State::TwoCharOperator, Event::EqualsSign);
  machine.addTransition(State::AfterGreater, State::TwoCharOperator, Event::EqualsSign);
  machine.addTransition(State::AfterPlus, State::TwoCharOperator, Event::PlusSign);
  machine.addTransition(State::AfterPlus, State::TwoCharOperator, Event::EqualsSign);
  machine.addTransition(State::AfterMinus, State::TwoCharOperator, Event::MinusSign);
  machine.addTransition(State::AfterMinus, State::TwoCharOperator, Event::EqualsSign);
  machine.addTransition(State::AfterMinus, State::TwoCharOperator, Event::GreaterSign);
  machine.addTransition(State::AfterBang, State::TwoCharOperator, Event::EqualsSign);

  machine.addTransition(State::Start, State::Newline, Event::LF);
  machine.addTransition(State::Start, State::AfterCR, Event::CR);
  machine.addTransition(State::AfterCR, State::Newline, Event::LF);

  return machine;
}

// Обычные токены и переводы строк внутри комментариев используют один счётчик строк
struct TokenWriter {
  Array<Token>& tokens;
  const std::string& source;
  std::size_t line = 1;
  std::size_t lineStart = 0;

  void append(TokenType type, std::size_t start, std::size_t length) {
    tokens.push_back({.type = type, .lexeme = source.substr(start, length),
                      .position = {line, start - lineStart + 1, start}});
    if (type == TokenType::Newline) {
      ++line;
      lineStart = start + length;
    }
  }
};

// Текст комментария пропускается, но переводы строк сохраняют границы инструкций
std::size_t skipBlockComment(TokenWriter& writer, std::size_t position) {
  const auto& source = writer.source;
  position += 3;
  while (position < source.size()) {
    if (source[position] == '*' && source.compare(position, 3, "*//") == 0) {
      return position + 3;
    }

    if (source[position] == '\n') {
      writer.append(TokenType::Newline, position, 1);
    } else if (source[position] == '\r' && position + 1 < source.size() && source[position + 1] == '\n') {
      writer.append(TokenType::Newline, position, 2);
      ++position;
    }
    ++position;
  }
  throw std::invalid_argument("Ожидалось `*//` для закрытия комментария");
}

TokenType twoCharOperatorType(const char firstSymbol, const char secondSymbol) {
  switch (firstSymbol) {
    case '=': return TokenType::EqualEqual;
    case '!': return TokenType::BangEqual;
    case '<': return TokenType::LessEqual;
    case '>': return TokenType::GreaterEqual;
    case '+': return secondSymbol == '+' ? TokenType::Increment : TokenType::PlusEquals;
    case '-':
      if (secondSymbol == '-') return TokenType::Decrement;
      return secondSymbol == '=' ? TokenType::MinusEquals : TokenType::Arrow;
    default: throw std::logic_error("Неизвестный двухсимвольный оператор");
  }
}
}

Array<Token> Lexer::tokenize(const std::string& source) {
  static const auto transitions = makeLexerMachine();
  auto machine = transitions.makeCursor();
  Array<Token> tokens;
  TokenWriter writer{tokens, source};

  for (std::size_t position = 0; position < source.size();) {
    if (classify(source[position]) == Event::Space) {
      ++position;
      continue;
    }

    if (source[position] == '/' && source.compare(position, 3, "//*") == 0) {
      position = skipBlockComment(writer, position);
      continue;
    }

    const bool startsLineComment = source[position] == '/' &&
                                   position + 1 < source.size() &&
                                   source[position + 1] == '/';
    if (startsLineComment) {
      position += 2;
      while (position < source.size() && source[position] != '\n' && source[position] != '\r') {
        ++position;
      }
      continue;
    }

    if (source[position] == '.' && position + 1 < source.size() && isDigit(source[position + 1])) {
      throw std::invalid_argument("Ожидалось имя поля после точки");
    }
    const std::size_t start = position;
    machine.reset();
    // Символ без перехода остаётся на этой позиции для следующего токена
    while (position < source.size() && machine.step(classify(source[position]))) {
      ++position;
    }

    const std::size_t length = position - start;
    TokenType type;
    switch (machine.getCurrentState()) {
      case State::ReadingNumber:
      case State::ReadingFraction:
        type = TokenType::Number;
        break;
      case State::AfterDecimalPoint:
        throw std::invalid_argument("Ожидалась цифра после десятичной точки");
      case State::ReadingWord:
        type = TokenType::Identifier;
        if (source.compare(start, length, "var") == 0) type = TokenType::Var;
        else if (source.compare(start, length, "remember") == 0) type = TokenType::Remember;
        else if (source.compare(start, length, "global") == 0) type = TokenType::Global;
        else if (source.compare(start, length, "const") == 0) type = TokenType::Const;
        else if (source.compare(start, length, "struct") == 0) type = TokenType::Struct;
        else if (source.compare(start, length, "print") == 0) type = TokenType::Print;
        else if (source.compare(start, length, "when") == 0) type = TokenType::When;
        else if (source.compare(start, length, "otherwise") == 0) type = TokenType::Otherwise;
        else if (source.compare(start, length, "repeat") == 0) type = TokenType::Repeat;
        else if (source.compare(start, length, "end") == 0) type = TokenType::End;
        else if (source.compare(start, length, "while") == 0) type = TokenType::While;
        else if (source.compare(start, length, "do") == 0) type = TokenType::Do;
        else if (source.compare(start, length, "for") == 0) type = TokenType::For;
        else if (source.compare(start, length,"in") == 0) type = TokenType::In;
        else if (source.compare(start, length, "range") == 0) type = TokenType::Range;
        else if (source.compare(start, length, "function") == 0) type = TokenType::Function;
        else if (source.compare(start, length, "try") == 0) type = TokenType::Try;
        else if (source.compare(start, length, "except") == 0) type = TokenType::Except;
        else if (source.compare(start, length, "throw") == 0) type = TokenType::Throw;
        else if (source.compare(start, length, "return") == 0) type = TokenType::Return;
        else if (source.compare(start, length, "using") == 0) type = TokenType::Using;
        else if (source.compare(start, length, "native") == 0) type = TokenType::Native;
        else if (source.compare(start, length, "break") == 0) type = TokenType::Break;
        else if (source.compare(start, length, "continue") == 0) type = TokenType::Continue;
        break;
      case State::StringClosed:
        type = TokenType::String;
        break;
      case State::TwoCharOperator:
        type = twoCharOperatorType(source[start], source[start + 1]);
        break;
      case State::Newline:
        type = TokenType::Newline;
        break;
      case State::SingleSymbol:
      case State::AfterEquals:
      case State::AfterLess:
      case State::AfterGreater:
      case State::AfterPlus:
      case State::AfterMinus:
        type = singleSymbolType(source[start]);
        break;
      case State::Start:
      case State::AfterBang:
      case State::AfterCR:
        throw std::invalid_argument(std::string("Неожиданный символ: ") + source[start]);
      case State::ReadingString:
        if (position == source.size()) {
          throw std::invalid_argument("Ожидалась закрывающая кавычка");
        }
        throw std::invalid_argument("Строка не закрыта до перевода строки");
      default:
        throw std::logic_error("Неизвестное состояние лексера");
    }

    writer.append(type, start, length);
  }

  writer.append(TokenType::EndOfFile, source.size(), 0);
  return tokens;
}

TokenType Lexer::singleSymbolType(const char symbol) {
  switch (symbol) {
    case '+': return TokenType::Plus;
    case '-': return TokenType::Minus;
    case '*': return TokenType::Star;
    case '/': return TokenType::Slash;
    case '%': return TokenType::Percent;
    case '=': return TokenType::Equals;
    case '<': return TokenType::Less;
    case '>': return TokenType::Greater;
    case '[': return TokenType::LeftBracket;
    case ']': return TokenType::RightBracket;
    case '{': return TokenType::LeftBrace;
    case '}': return TokenType::RightBrace;
    case '(': return TokenType::LeftParen;
    case ')': return TokenType::RightParen;
    case ':': return TokenType::Colon;
    case ',': return TokenType::Comma;
    case '.': return TokenType::Dot;
    default:
      throw std::logic_error("Неизвестный односимвольный токен");
  }
}
