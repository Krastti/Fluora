#include <gtest/gtest.h>

#include "fluora/ast/statements.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/runtime/interpreter.h"

#include <sstream>
#include <stdexcept>
#include <string>

namespace {

std::string runProgram(const std::string& source) {
  Parser parser;
  Interpreter interpreter;
  std::ostringstream output;
  interpreter.execute(parser.parse(Lexer::tokenize(source)), output);
  return output.str();
}

}

TEST(LocalSlotTests, ParserResolvesOnlyUnambiguousNames) {
  const auto program = Parser{}.parse(Lexer::tokenize(R"(
function sample(parameter) ->
  remember local = parameter
  for counter in range(1)
    remember counter = local
  end
  global shared
  remember shared = local
  return local
end
)"));
  const auto* function = dynamic_cast<const ast::Function*>(program[0].get());
  ASSERT_NE(function, nullptr);
  ASSERT_EQ(function->localSlotNames.size(), 2);
  EXPECT_EQ(function->localSlotNames[0], "parameter");
  EXPECT_EQ(function->localSlotNames[1], "local");

  const auto* local = dynamic_cast<const ast::Remember*>(function->body[0].get());
  ASSERT_NE(local, nullptr);
  EXPECT_EQ(local->localSlot, 1);
  const auto* parameter = dynamic_cast<const ast::Identifier*>(local->right.getRoot());
  ASSERT_NE(parameter, nullptr);
  EXPECT_EQ(parameter->localSlot, 0);

  const auto* loop = dynamic_cast<const ast::For*>(function->body[1].get());
  ASSERT_NE(loop, nullptr);
  const auto* counter = dynamic_cast<const ast::Remember*>(loop->body[0].get());
  ASSERT_NE(counter, nullptr);
  EXPECT_EQ(counter->localSlot, ast::noLocalSlot);
  const auto* shared = dynamic_cast<const ast::Remember*>(function->body[3].get());
  ASSERT_NE(shared, nullptr);
  EXPECT_EQ(shared->localSlot, ast::noLocalSlot);
}

TEST(LocalSlotTests, RecursionAndReusedFramesKeepEachCallsBindings) {
  EXPECT_EQ(runProgram(R"(
remember total = 90
function sum(n) ->
  remember total = n
  when n > 0
    total += sum(n - 1)
  end
  return total
end
function sibling(total) -> total end
print sum(4)
print sibling(21)
print sum(1)
print total
)"), "10.0\n21.0\n1.0\n90.0\n");
}

TEST(LocalSlotTests, InactiveSlotReadsGlobalUntilLocallyAssigned) {
  EXPECT_EQ(runProgram(R"(
remember value = 40
function conditional(flag) ->
  when flag > 0
    remember value = 2
  end
  return value
end
print conditional(1)
print conditional(0)
print value
)"), "2.0\n40.0\n40.0\n");
}

TEST(LocalSlotTests, LoopCounterShadowsParameterAndGlobalUpdatesStayDynamic) {
  EXPECT_EQ(runProgram(R"(
remember calls = 0
function collect(i) ->
  global calls
  remember subtotal = 0
  for i in range(4)
    subtotal += i
    calls++
  end
  return subtotal + i
end
print collect(10)
print calls
)"), "16.0\n4.0\n");
}

TEST(LocalSlotTests, SlottedArraysAndConstantsKeepTheirSemantics) {
  EXPECT_EQ(runProgram(R"(
function compute(x) ->
  const fixed = 3
  remember items[2]
  items[0] = ++x
  items[1] = fixed
  return items[0] + items[1]
end
print compute(5)
)"), "9.0\n");
  EXPECT_THROW(runProgram(R"(
function bad() ->
  const fixed = 3
  fixed += 1
  return fixed
end
print bad()
)"), std::invalid_argument);
  EXPECT_THROW(runProgram(R"(
const fixed = 3
function bad() ->
  remember fixed = 4
  return fixed
end
print bad()
)"), std::invalid_argument);
}

TEST(LocalSlotTests, StaleHintDoesNotOverrideAstName) {
  auto program = Parser{}.parse(Lexer::tokenize(R"(
remember shared = 7
function sample(local) -> local end
print sample(2)
)"));
  const auto* function = dynamic_cast<const ast::Function*>(program[1].get());
  ASSERT_NE(function, nullptr);
  auto* identifier = const_cast<ast::Identifier*>(dynamic_cast<const ast::Identifier*>(function->result.getRoot()));
  ASSERT_NE(identifier, nullptr);
  ASSERT_EQ(identifier->localSlot, 0);
  identifier->name = "shared";
  std::ostringstream output;
  Interpreter{}.execute(program, output);
  EXPECT_EQ(output.str(), "7.0\n");
}
