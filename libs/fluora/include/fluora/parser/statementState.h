#pragma once

// Состояния действий отделены от ожидания следующей инструкции и её разделителя
enum class StatementState {
  Start, Body, Separator, Declaration, Update, Print, Global, Return,
  LoopControl, When, Repeat, For, Function, Struct, Otherwise, Close,
  ConstantDeclaration, ConstantTail, DeclarationTail, ArraySize, ArrayAfterSize,
  ArrayInitializer, ArrayValues,
  ArrayAfterValue, FieldName, FieldTail, DeclarationValue, DeclarationReady,
  UpdateTail, UpdateIndex, UpdateEquals, UpdateValue, GlobalReady,
  WhenReady, RepeatCondition, RepeatReady,
  ForIn, ForRange, ForLeftParen, ForArgument, ForNewline, ForReady,
  FunctionLeftParen, FunctionParameters, FunctionParameter, FunctionAfterParameter,
  FunctionColon, FunctionReady,
  StructNewline, StructFields, StructFieldEnd, StructFieldValue, StructReady
};

enum class StatementEvent {
  Declaration, Update, Print, Global, Return, LoopControl, When, Repeat,
  For, Function, Struct, Otherwise, Close, FunctionEnd, Newline, Completed, Opened,
  ConstantDeclaration, Name, Equals, LeftBracket, RightBracket,
  LeftBrace, RightBrace, Dot,
  LeftParen, RightParen, Comma, While, In, Range, Colon, PlusEquals, MinusEquals,
  ExpressionParsed, InvalidToken
};
