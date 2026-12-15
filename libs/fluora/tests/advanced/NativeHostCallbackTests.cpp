#include <gtest/gtest.h>
#include "NativeSupport.h"
#include "fluora/runtime/modules/statementExecutor.h"
#include "fluora/runtime/modules/expressionEvaluator.h"
using namespace nativeTest;
TEST(NativeHostCallbackTests, CallsDeclaredFunctionAndPreservesOuterBorrowedBytes) {
  Harness h;
  auto statements = Parser::parse(Lexer::tokenize("function twice(x):\nreturn x * 2\nend\nfunction empty(): return end"));
  ExpressionEvaluator expressions(h.context); StatementExecutor executor(h.context,expressions);
  h.context.executeFunction = [&](const ast::Function& function,const Array<Value>& args) { return executor.executeFunction(function,args); };
  executor.executeStatements(statements);
  auto value = h.session.values.add(3.0,*h.frame);
  const auto textId = h.session.values.add(std::string("keep"),*h.frame);
  FluoraBytes text{}; FluoraValueId result{}; FluoraNativeError error{};
  ASSERT_EQ(h.host->readString(h.session.id,h.frame->id,textId,&text,&error),0);
  EXPECT_EQ(h.host->callFunction(h.session.id,h.frame->id,bytes("twice"),&value,1,&result,&error),0);
  EXPECT_EQ(std::get<double>(h.session.values.get(result,*h.frame)),6.0);
  EXPECT_EQ(std::string(text.data,text.size),"keep");
  EXPECT_EQ(h.host->callFunction(h.session.id,h.frame->id,bytes("missing"),&value,1,&result,&error),7);
  EXPECT_EQ(h.host->callFunction(h.session.id,h.frame->id,bytes("twice"),nullptr,0,&result,&error),7);
  EXPECT_EQ(h.host->callFunction(h.session.id,h.frame->id,bytes("empty"),nullptr,0,&result,&error),7);
  ArrayValue array; array.elements.push_back(1.0); value = h.session.values.add(Value{array},*h.frame);
  EXPECT_NE(h.host->callFunction(h.session.id,h.frame->id,bytes("twice"),&value,1,&result,&error),0);
}
TEST(NativeHostCallbackTests, LimitsDepthAndDisallowsCallbacksDuringStart) {
  Harness h; h.session.values.limits.callDepth = 1;
  EXPECT_THROW(h.session.push(h.module,NativePhase::Invoke),NativeError);
  h.frame->phase = NativePhase::Start;
  FluoraValueId result{}; FluoraNativeError error{};
  EXPECT_EQ(h.host->callFunction(h.session.id,h.frame->id,bytes("x"),nullptr,0,&result,&error),9);
}
TEST(NativeHostCallbackTests, CallbackCanWaitForThreadWhoseHostOperationIsRejected) {
  Harness h;
  ast::Function function("target",{},{});
  h.context.functions.insert("target",&function);
  FluoraNativeStatus status = 0;
  h.context.executeFunction = [&](const ast::Function&,const Array<Value>&) -> Optional<Value> {
    std::thread worker([&] {
      FluoraValueId result{}; FluoraNativeError error{};
      status = h.host->makeNumber(h.session.id,h.frame->id,1,&result,&error);
    });
    worker.join(); return Optional<Value>(Value{2.0});
  };
  FluoraValueId result{}; FluoraNativeError error{};
  EXPECT_EQ(h.host->callFunction(h.session.id,h.frame->id,bytes("target"),nullptr,0,&result,&error),0);
  EXPECT_EQ(status,9);
}
