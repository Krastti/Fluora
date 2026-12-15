#include "fluora/parser/modules/StatementParser.h"

#include <stdexcept>

namespace {
using State = StatementState;
using Event = StatementEvent;

Event classifySyntaxToken(const TokenType type) {
  switch (type) {
    case TokenType::Identifier: return Event::Name;
    case TokenType::Equals: return Event::Equals;
    case TokenType::LeftBracket: return Event::LeftBracket;
    case TokenType::RightBracket: return Event::RightBracket;
    case TokenType::LeftBrace: return Event::LeftBrace;
    case TokenType::RightBrace: return Event::RightBrace;
    case TokenType::Dot: return Event::Dot;
    case TokenType::LeftParen: return Event::LeftParen;
    case TokenType::RightParen: return Event::RightParen;
    case TokenType::Comma: return Event::Comma;
    case TokenType::While: return Event::While;
    case TokenType::In: return Event::In;
    case TokenType::Range: return Event::Range;
    case TokenType::Arrow: return Event::Arrow;
    case TokenType::PlusEquals: return Event::PlusEquals;
    case TokenType::MinusEquals: return Event::MinusEquals;
    case TokenType::Newline: return Event::Newline;
    case TokenType::End: return Event::Close;
    default: return Event::InvalidToken;
  }
}
}

const Token& StatementParser::readStatementToken(const std::size_t position, const char* message) {
  if (position >= context.tokens().size()) throw std::invalid_argument(message);
  const Token& token = context.at(position);
  if (!statementMachine.step(classifySyntaxToken(token.type))) {
    throw std::invalid_argument(message);
  }
  return token;
}

void StatementParser::advanceStatement(const StatementEvent event) {
  if (!statementMachine.step(event)) {
    throw std::logic_error("Недопустимый переход автомата инструкций");
  }
}

void StatementParser::configureTokenTransitions(Machine& transitions) {
  const auto add = [&transitions](const State from, const State to, const Event event) {
    transitions.addTransition(from, to, event);
  };

  add(State::ConstantDeclaration, State::ConstantTail, Event::Name);
  add(State::ConstantTail, State::DeclarationValue, Event::Equals);
  add(State::ConstantTail, State::ArraySize, Event::LeftBracket);
  add(State::Declaration, State::DeclarationTail, Event::Name);
  add(State::DeclarationTail, State::DeclarationValue, Event::Equals);
  add(State::DeclarationTail, State::ArraySize, Event::LeftBracket);
  add(State::DeclarationTail, State::FieldName, Event::Dot);
  add(State::ArraySize, State::ArrayAfterSize, Event::RightBracket);
  add(State::ArrayAfterSize, State::ArrayInitializer, Event::Equals);
  add(State::ArrayInitializer, State::ArrayValues, Event::LeftBrace);
  add(State::ArrayValues, State::ArrayAfterValue, Event::ExpressionParsed);
  add(State::ArrayAfterValue, State::ArrayValues, Event::Comma);
  add(State::ArrayValues, State::DeclarationReady, Event::RightBrace);
  add(State::ArrayAfterValue, State::DeclarationReady, Event::RightBrace);
  add(State::FieldName, State::FieldTail, Event::Name);
  add(State::FieldTail, State::FieldName, Event::Dot);
  add(State::FieldTail, State::DeclarationValue, Event::Equals);

  add(State::Update, State::UpdateTail, Event::Name);
  add(State::UpdateTail, State::UpdateIndex, Event::LeftBracket);
  add(State::UpdateIndex, State::UpdateEquals, Event::RightBracket);
  add(State::UpdateEquals, State::UpdateValue, Event::Equals);
  add(State::UpdateTail, State::FieldName, Event::Dot);
  add(State::UpdateTail, State::UpdateValue, Event::Equals);
  add(State::UpdateTail, State::UpdateValue, Event::PlusEquals);
  add(State::UpdateTail, State::UpdateValue, Event::MinusEquals);
  add(State::Global, State::GlobalReady, Event::Name);

  add(State::When, State::WhenReady, Event::Newline);
  add(State::Repeat, State::RepeatCondition, Event::While);
  add(State::RepeatCondition, State::RepeatReady, Event::Newline);
  add(State::For, State::ForIn, Event::Name);
  add(State::ForIn, State::ForRange, Event::In);
  add(State::ForRange, State::ForLeftParen, Event::Range);
  add(State::ForLeftParen, State::ForArgument, Event::LeftParen);
  add(State::ForArgument, State::ForNewline, Event::RightParen);
  add(State::ForNewline, State::ForReady, Event::Newline);

  add(State::Function, State::FunctionLeftParen, Event::Name);
  add(State::FunctionLeftParen, State::FunctionParameters, Event::LeftParen);
  add(State::FunctionParameters, State::FunctionAfterParameter, Event::Name);
  add(State::FunctionParameters, State::FunctionArrow, Event::RightParen);
  add(State::FunctionAfterParameter, State::FunctionParameter, Event::Comma);
  add(State::FunctionParameter, State::FunctionAfterParameter, Event::Name);
  add(State::FunctionAfterParameter, State::FunctionArrow, Event::RightParen);
  add(State::FunctionArrow, State::FunctionResult, Event::Arrow);
  add(State::FunctionResult, State::FunctionReady, Event::Newline);
  add(State::FunctionResult, State::FunctionInlineEnd, Event::ExpressionParsed);
  add(State::FunctionInlineEnd, State::FunctionReady, Event::Close);

  add(State::Struct, State::StructNewline, Event::Name);
  add(State::StructNewline, State::StructFields, Event::Newline);
  add(State::StructFields, State::StructFields, Event::Newline);
  add(State::StructFields, State::StructFieldEnd, Event::Name);
  add(State::StructFieldEnd, State::StructFieldValue, Event::Equals);
  add(State::StructFieldValue, State::StructFieldEnd, Event::ExpressionParsed);
  add(State::StructFieldEnd, State::StructFields, Event::Newline);
  add(State::StructFields, State::StructReady, Event::Close);

  for (const State ready : {State::DeclarationValue, State::DeclarationReady,
      State::ArrayAfterSize, State::ArrayInitializer, State::Update, State::UpdateTail,
      State::UpdateValue, State::Print, State::GlobalReady, State::Return,
      State::LoopControl, State::FunctionReady, State::StructReady, State::Close}) {
    add(ready, State::Separator, Event::Completed);
  }
  for (const State ready : {State::WhenReady, State::RepeatReady,
      State::ForReady, State::FunctionReady}) {
    add(ready, State::Body, Event::Opened);
  }
}
