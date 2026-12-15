#include "fluora/runtime/modules/executionControl.h"
#include "fluora/loader/fileLoadMachine.h"

#include <gtest/gtest.h>
#include <stdexcept>
#include <string>
#include <variant>

using fluora::ExecutionControl;

TEST(AutomataExecutionControl, ReturnOwnsValueUntilTaken) {
  ExecutionControl control;
  EXPECT_EQ(control.kind(), ExecutionControl::Kind::Normal);
  control.signalReturn(std::string("result"));
  EXPECT_EQ(control.consumeLoopSignal(), ExecutionControl::Kind::Return);
  EXPECT_EQ(control.kind(), ExecutionControl::Kind::Return);
  EXPECT_EQ(std::get<std::string>(control.takeReturn().value()), "result");
  EXPECT_EQ(control.kind(), ExecutionControl::Kind::Normal);
}

TEST(AutomataExecutionControl, LoopConsumesOnlyBreakAndContinue) {
  ExecutionControl control;
  EXPECT_EQ(control.consumeLoopSignal(), ExecutionControl::Kind::Normal);
  control.signalBreak();
  EXPECT_EQ(control.consumeLoopSignal(), ExecutionControl::Kind::Break);
  EXPECT_EQ(control.kind(), ExecutionControl::Kind::Normal);
  control.signalContinue();
  EXPECT_EQ(control.consumeLoopSignal(), ExecutionControl::Kind::Continue);
  EXPECT_EQ(control.kind(), ExecutionControl::Kind::Normal);
}

TEST(AutomataExecutionControl, RejectsOverwritingSignalsAndMissingReturn) {
  for (int signal = 0; signal < 3; ++signal) {
    ExecutionControl control;
    if (signal == 0) control.signalBreak();
    else if (signal == 1) control.signalContinue();
    else control.signalReturn(std::string("saved"));
    const auto previous = control.kind();
    EXPECT_THROW(control.signalBreak(), std::logic_error);
    EXPECT_THROW(control.signalContinue(), std::logic_error);
    EXPECT_THROW(control.signalReturn(2.0), std::logic_error);
    EXPECT_EQ(control.kind(), previous);
    if (signal == 2) EXPECT_EQ(std::get<std::string>(control.takeReturn().value()), "saved");
    else EXPECT_THROW(control.takeReturn(), std::logic_error);
  }
  ExecutionControl control;
  EXPECT_THROW(control.takeReturn(), std::logic_error);
  EXPECT_EQ(control.kind(), ExecutionControl::Kind::Normal);
}

using fluora::FileLoadEvent;
using fluora::FileLoadMachine;
using fluora::FileLoadState;

TEST(AutomataLoader, DiscoverStartsSkipsOrDetectsCycle) {
  const auto start = FileLoadMachine::transition(FileLoadState::Unvisited, FileLoadEvent::Discover);
  EXPECT_EQ(start.state, FileLoadState::Loading);
  EXPECT_EQ(start.action, FileLoadMachine::Action::Start);

  const auto cycle = FileLoadMachine::transition(FileLoadState::Loading, FileLoadEvent::Discover);
  EXPECT_EQ(cycle.state, FileLoadState::Loading);
  EXPECT_EQ(cycle.action, FileLoadMachine::Action::Cycle);

  const auto skip = FileLoadMachine::transition(FileLoadState::Loaded, FileLoadEvent::Discover);
  EXPECT_EQ(skip.state, FileLoadState::Loaded);
  EXPECT_EQ(skip.action, FileLoadMachine::Action::Skip);
}

TEST(AutomataLoader, FinishCompletesOnlyLoadingFile) {
  auto state = FileLoadState::Loading;
  const auto result = FileLoadMachine::transition(state, FileLoadEvent::Finish);
  EXPECT_EQ(result.state, FileLoadState::Loaded);
  EXPECT_EQ(result.action, FileLoadMachine::Action::Complete);

  for (const auto previous : {FileLoadState::Unvisited, FileLoadState::Loaded}) {
    state = previous;
    EXPECT_THROW(state = FileLoadMachine::transition(state, FileLoadEvent::Finish).state,
                 std::logic_error);
    EXPECT_EQ(state, previous);
  }
}

#include "fluora/parser/modules/parseContextMachine.h"

TEST(AutomataParserContext, InheritsPermissionsAndCutsLoopAtFunctionBoundary) {
  ParseContextMachine machine;
  EXPECT_FALSE(machine.canUseFunctionControl());
  EXPECT_FALSE(machine.canUseLoopControl());
  {
    ParseContextMachine::Guard loop(machine, ContextFrame::BlockKind::Loop);
    ParseContextMachine::Guard when(machine, ContextFrame::BlockKind::When);
    EXPECT_TRUE(machine.canUseLoopControl());
    {
      ParseContextMachine::Guard function(machine, ContextFrame::BlockKind::Function);
      EXPECT_TRUE(machine.canUseFunctionControl());
      EXPECT_FALSE(machine.canUseLoopControl());
      ParseContextMachine::Guard innerLoop(machine, ContextFrame::BlockKind::Loop);
      ParseContextMachine::Guard innerWhen(machine, ContextFrame::BlockKind::When);
      EXPECT_TRUE(machine.canUseLoopControl());
      EXPECT_TRUE(machine.canUseFunctionControl());
    }
    EXPECT_TRUE(machine.canUseLoopControl());
    EXPECT_FALSE(machine.canUseFunctionControl());
  }
  EXPECT_FALSE(machine.canUseLoopControl());
}

TEST(AutomataParserContext, RestoresAfterExceptionAndRejectsInvalidTransitions) {
  ParseContextMachine machine;
  EXPECT_THROW(machine.leave(), std::logic_error);
  try {
    ParseContextMachine::Guard function(machine, ContextFrame::BlockKind::Function);
    EXPECT_THROW(machine.enter(ContextFrame::BlockKind::Program), std::invalid_argument);
    EXPECT_TRUE(machine.canUseFunctionControl());
    EXPECT_FALSE(machine.canUseLoopControl());
    throw std::runtime_error("test");
  } catch (const std::runtime_error&) {
  }
  EXPECT_FALSE(machine.canUseFunctionControl());
  EXPECT_FALSE(machine.canUseLoopControl());
  EXPECT_THROW(machine.leave(), std::logic_error);
}
