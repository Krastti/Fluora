#ifndef DATASTRUCTURES_TOKEN_TYPE_H
#define DATASTRUCTURES_TOKEN_TYPE_H

enum class TokenType {
  Remember,
  Const,
  Global,
  Print,

  Identifier,
  Number,
  String,

  Plus,
  Minus,
  Star,
  Slash,
  Percent,

  Equals,
  EqualEqual,
  BangEqual,
  Less,
  LessEqual,
  Greater,
  GreaterEqual,

  LeftBracket,
  RightBracket,
  LeftBrace,
  RightBrace,
  LeftParen,
  RightParen,
  Newline,
  EndOfFile,

  When,
  Otherwise,
  Repeat,
  While,
  Do,
  End,

  For,
  In,
  Range,

  Function,
  Arrow,
  Colon,
  Comma,
  Return,
  Try,
  Except,
  Throw,
  Increment,
  Decrement,
  PlusEquals,
  MinusEquals,
  Using,
  Native,
  Break,
  Continue,
  Struct,
  Dot,
  Var,
};

#endif // DATASTRUCTURES_TOKEN_TYPE_H
