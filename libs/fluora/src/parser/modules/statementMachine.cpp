#include "fluora/parser/modules/StatementParser.h"

#include "ds/stack/stack.h"
#include <stdexcept>
#include <string>
#include <utility>

namespace {
using State = StatementState;
using Event = StatementEvent;
enum class BlockKind { Try, When, While, For, Function };

// Кадр владеет незавершённым блоком и восстанавливает контекст при выходе
struct BlockFrame {
  UniquePtr<ParseContextMachine::Guard> guard;
  UniquePtr<ast::Statement> statement;
  BlockKind kind;
  bool inSecondBranch = false;

  static ContextFrame::BlockKind contextKind(const BlockKind kind) {
    switch (kind) {
      case BlockKind::Try: return ContextFrame::BlockKind::Try;
      case BlockKind::When: return ContextFrame::BlockKind::When;
      case BlockKind::Function: return ContextFrame::BlockKind::Function;
      case BlockKind::For:
      case BlockKind::While: return ContextFrame::BlockKind::Loop;
    }
    throw std::logic_error("Неизвестный вид блока");
  }

  BlockFrame(UniquePtr<ast::Statement> statement, const BlockKind kind, ParseContextMachine& context)
    : guard(new ParseContextMachine::Guard(context, contextKind(kind))),
      statement(std::move(statement)), kind(kind) {}

  [[nodiscard]] Array<UniquePtr<ast::Statement>>& activeBody() const {
    switch (kind) {
      case BlockKind::Try: {
        auto& node = dynamic_cast<ast::TryExcept&>(*statement);
        return inSecondBranch ? node.handler : node.body;
      }
      case BlockKind::When: {
        auto& node = dynamic_cast<ast::When&>(*statement);
        return inSecondBranch ? node.otherwiseBranch : node.thenBranch;
      }
      case BlockKind::Function: return dynamic_cast<ast::Function&>(*statement).body;
      case BlockKind::For: return dynamic_cast<ast::For&>(*statement).body;
      case BlockKind::While: return dynamic_cast<ast::RepeatWhile&>(*statement).body;
    }
    throw std::logic_error("Неизвестный вид блока");
  }

  // Ветка относится только к верхнему кадру, даже если ниже есть подходящий блок
  void enterSecondBranch(const State state) {
    if (state == State::Except) {
      if (kind != BlockKind::Try) throw std::invalid_argument("Неожиданный except вне блока try");
      if (inSecondBranch) throw std::invalid_argument("Повторный except в блоке try");
    } else if (kind != BlockKind::When || inSecondBranch) {
      throw std::invalid_argument(std::string("Неожиданный otherwise в блоке ") + blockName());
    }
    inSecondBranch = true;
  }

  void validateEnd() const {
    if (kind == BlockKind::Try && !inSecondBranch) {
      throw std::invalid_argument("Ожидался except перед end блока try");
    }
  }

  [[nodiscard]] const char* blockName() const {
    switch (kind) {
      case BlockKind::Try: return "try";
      case BlockKind::When: return "when";
      case BlockKind::Function: return "function";
      case BlockKind::For: return "for";
      case BlockKind::While: return "while";
    }
    throw std::logic_error("Неизвестный вид блока");
  }
};

struct ParsedStatement {
  UniquePtr<ast::Statement> statement;
  bool opensBlock = false;
  BlockKind blockKind = BlockKind::While;
};

void validateStatementContext(TokenType type, bool allowDeclarations, const Stack<BlockFrame>& frames) {
  if (type == TokenType::Function && (!allowDeclarations || !frames.empty())) {
    throw std::invalid_argument("Объявление функции допустимо только на верхнем уровне программы");
  }
  if (type == TokenType::Struct && (!allowDeclarations || !frames.empty())) {
    throw std::invalid_argument("Объявление структуры допустимо только на верхнем уровне программы");
  }
  if (type == TokenType::End && frames.empty()) {
    throw std::invalid_argument("Неожиданный end вне блока");
  }
  if (type == TokenType::Except && frames.empty()) {
    throw std::invalid_argument("Неожиданный except вне блока try");
  }
  if (type == TokenType::Otherwise && frames.empty()) {
    throw std::invalid_argument("Неожиданный otherwise вне блока when");
  }
}

Event classifyStatement(const TokenType type) {
  switch (type) {
    case TokenType::Const: return Event::ConstantDeclaration;
    case TokenType::Var:
    case TokenType::Remember: return Event::Declaration;
    case TokenType::Identifier:
    case TokenType::Increment:
    case TokenType::Decrement: return Event::Update;
    case TokenType::Print: return Event::Print;
    case TokenType::Global: return Event::Global;
    case TokenType::Try: return Event::Try;
    case TokenType::Throw: return Event::Throw;
    case TokenType::Except: return Event::Except;
    case TokenType::Return: return Event::Return;
    case TokenType::Break:
    case TokenType::Continue: return Event::LoopControl;
    case TokenType::When: return Event::When;
    case TokenType::While: return Event::While;
    case TokenType::Repeat:
      throw std::invalid_argument("Вместо repeat while используйте while <условие> do <тело> end");
    case TokenType::For: return Event::For;
    case TokenType::Function: return Event::Function;
    case TokenType::Struct: return Event::Struct;
    case TokenType::Otherwise: return Event::Otherwise;
    case TokenType::End: return Event::Close;
    case TokenType::Newline: return Event::Newline;
    case TokenType::Using:
      throw std::invalid_argument("using допускается только в начале файла на верхнем уровне");
    default:
      throw std::invalid_argument("Неожиданный токен в начале инструкции");
  }
}
}

StatementParser::Machine StatementParser::makeStatementMachine() {
  Machine transitions(State::Start);
  const auto addAction = [&transitions](const State action, const Event event) {
    transitions.addTransition(State::Start, action, event);
    transitions.addTransition(State::Body, action, event);
  };
  addAction(State::Declaration, Event::Declaration);
  addAction(State::ConstantDeclaration, Event::ConstantDeclaration);
  addAction(State::Update, Event::Update);
  addAction(State::Print, Event::Print);
  addAction(State::Global, Event::Global);
  addAction(State::Throw, Event::Throw);
  addAction(State::Try, Event::Try);
  addAction(State::Return, Event::Return);
  addAction(State::LoopControl, Event::LoopControl);
  addAction(State::When, Event::When);
  addAction(State::While, Event::While);
  addAction(State::For, Event::For);
  addAction(State::Function, Event::Function);
  addAction(State::Struct, Event::Struct);
  addAction(State::Close, Event::Close);
  transitions.addTransition(State::Body, State::Except, Event::Except);
  transitions.addTransition(State::Except, State::Body, Event::Newline);
  transitions.addTransition(State::Body, State::Otherwise, Event::Otherwise);
  transitions.addTransition(State::Otherwise, State::Body, Event::Newline);
  transitions.addTransition(State::Body, State::Body, Event::Newline);
  transitions.addTransition(State::Separator, State::Body, Event::Newline);
  transitions.addTransition(State::Separator, State::Close, Event::FunctionEnd);
  configureTokenTransitions(transitions);
  return transitions;
}

const StatementParser::Machine& StatementParser::statementTransitions() {
  static const auto transitions = makeStatementMachine();
  return transitions;
}

StatementParser::StatementParser(ParseContext& context, ExpressionParser& expressions)
  : statementMachine(statementTransitions().makeCursor()), context(context), expressions(expressions) {}

UniquePtr<ast::Statement> StatementParser::parseTopLevelStatement() {
  return runMachine(true);
}

UniquePtr<ast::Statement> StatementParser::runMachine(const bool allowDeclarations) {
  statementMachine.reset();
  Stack<BlockFrame> frames;

  // Возвращает false после разделителя, чтобы цикл перешёл к следующему токену
  const auto prepareNextStatement = [&]() {
    const State state = statementMachine.getCurrentState();
    if (state != State::Start && state != State::Body && state != State::Separator) return true;

    const TokenType type = context.at(context.position()).type;
    if (state != State::Start && type == TokenType::EndOfFile) {
      throw std::invalid_argument(std::string("Ожидался end для блока ") + frames.top().blockName());
    }
    if (state == State::Separator && type == TokenType::End && frames.top().kind == BlockKind::Function) {
      advanceStatement(Event::FunctionEnd);
      return true;
    }
    if (state == State::Separator) {
      readStatementToken(context.position(), "Ожидался перевод строки после инструкции в блоке");
      context.moveTo(context.position() + 1);
      return false;
    }
    if (type == TokenType::Newline && state == State::Body) {
      advanceStatement(Event::Newline);
      context.moveTo(context.position() + 1);
      return false;
    }

    validateStatementContext(type, allowDeclarations, frames);
    advanceStatement(classifyStatement(type));
    return true;
  };

  const auto parseAction = [&](const State state) -> ParsedStatement {
    switch (state) {
      case State::ConstantDeclaration:
      case State::Declaration: return {.statement = parseDeclaration()};
      case State::Update: return {.statement = parseUpdate()};
      case State::Print: return {.statement = parsePrint()};
      case State::Global: return {.statement = parseGlobal()};
      case State::Throw: return {.statement = parseThrow()};
      case State::Return: return {.statement = parseReturn()};
      case State::LoopControl: return {.statement = parseLoopControl()};
      case State::Struct: return {.statement = parseStructDeclaration()};
      case State::Try: return {.statement = parseTryHeader(), .opensBlock = true, .blockKind = BlockKind::Try};
      case State::When: return {.statement = parseWhenHeader(), .opensBlock = true, .blockKind = BlockKind::When};
      case State::While: return {.statement = parseRepeatWhileHeader(), .opensBlock = true, .blockKind = BlockKind::While};
      case State::For: return {.statement = parseForHeader(), .opensBlock = true, .blockKind = BlockKind::For};
      case State::Function: return {.statement = parseFunctionHeader(), .opensBlock = true, .blockKind = BlockKind::Function};
      default:
        throw std::logic_error("Неизвестное действие автомата инструкций");
    }
  };

  const auto enterSecondBranch = [&](const State state) {
    frames.top().enterSecondBranch(state);
    context.moveTo(context.position() + 1);
    readStatementToken(context.position(), state == State::Except
      ? "Ожидался перевод строки после except" : "Ожидался перевод строки после otherwise");
    context.moveTo(context.position() + 1);
  };

  const auto closeBlock = [&]() {
    frames.top().validateEnd();
    auto statement = std::move(frames.top().statement);
    frames.pop();
    context.moveTo(context.position() + 1);
    return statement;
  };

  const auto openBlock = [&](ParsedStatement result) {
    frames.push(BlockFrame(std::move(result.statement), result.blockKind, context.machine()));
    advanceStatement(Event::Opened);
  };

  while (true) {
    if (!prepareNextStatement()) continue;

    const State state = statementMachine.getCurrentState();
    if (state == State::Otherwise || state == State::Except) {
      enterSecondBranch(state);
      continue;
    }

    ParsedStatement result;
    if (state == State::Close) {
      result.statement = closeBlock();
    } else {
      const auto position = context.at(context.position()).position;
      result = parseAction(state);
      result.statement->position = position;
    }

    if (result.opensBlock) {
      openBlock(std::move(result));
      continue;
    }
    advanceStatement(Event::Completed);
    if (frames.empty()) return std::move(result.statement);
    frames.top().activeBody().push_back(std::move(result.statement));
  }
}
