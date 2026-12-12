#include <gtest/gtest.h>
#include "NativeSupport.h"
#include "fluora/loader/programLoader.h"
using namespace nativeTest;
namespace {
FluoraNativeStatus FLUORA_NATIVE_CALL callback(void*,const FluoraNativeHost* h,FluoraSessionId s,FluoraCallId c,const FluoraValueId* args,uint32_t count,FluoraValueId* result,FluoraNativeError* e) {
  return h->callFunction(s,c,bytes("target"),args,count,result,e);
}
FluoraNativeStatus FLUORA_NATIVE_CALL destroy(void* state,const FluoraNativeHost*,FluoraSessionId,FluoraCallId,FluoraNativeError*) { ++*static_cast<int*>(state); return 0; }
int closed;
FluoraNativeStatus FLUORA_NATIVE_CALL resource(void*,const FluoraNativeHost* h,FluoraSessionId s,FluoraCallId c,const FluoraValueId*,uint32_t,FluoraValueId* result,FluoraNativeError* e) { return h->resourceCreate(s,c,bytes("Handle"),&closed,destroy,result,e); }
struct Trace : RuntimeObserver {
  int depth = 0;
  int expressions = 0;
  void enterStatement(const ast::Statement&) override { ++depth; }
  void enterExpression(const ast::Expr&) override { ++depth; ++expressions; }
  void leaveCall(const Value*) override { --depth; EXPECT_GE(depth,0); }
};
}
TEST(NativeRuntimeContractTests, NativeArraysPreserveLanguageRestrictionsAndArgumentOrder) {
  FluoraNativeFunction f{sizeof(f),1,bytes("echo"),echo};
  auto p = plugin(); p.functionCount = 1; p.functions = &f; NativePluginDescriptor module(&p,"module"); NativeFunctionRegistry registry; add(registry,module);
  EXPECT_EQ(run("remember a[2] = {3, 4}\nremember b = echo(a)\na[0] = 9\nprint b",registry),"{3.0, 4.0}\n");
  EXPECT_THROW(run("remember a[1] = {3}\nfunction f(x) ->\nreturn x\nend\nprint f(echo(a))",registry),std::invalid_argument);
  EXPECT_THROW(run("print echo(unknown, unknown)",registry),std::invalid_argument);
  EXPECT_EQ(run("remember x = 1\nprint echo(x++)\nprint x",registry),"1.0\n2.0\n");
  EXPECT_THROW(run("remember a[1] = {3}\nprint echo(a) + 1",registry),std::invalid_argument);
}
TEST(NativeRuntimeContractTests, CallbackReentersNativeAndBalancesObserverOnSuccessAndError) {
  FluoraNativeFunction f[] = {{sizeof(FluoraNativeFunction),1,bytes("bridge"),callback}, {sizeof(FluoraNativeFunction),1,bytes("echo"),echo}};
  auto p = plugin(); p.functionCount = 2; p.functions = f; NativePluginDescriptor module(&p,"module"); NativeFunctionRegistry registry; add(registry,module);
  Trace trace;
  EXPECT_EQ(run("function target(x) ->\nreturn echo(x) + 1\nend\nprint bridge(3)",registry,&trace),"4.0\n");
  EXPECT_EQ(trace.depth,0); EXPECT_GT(trace.expressions,4);
  EXPECT_THROW(run("function target(x) ->\nreturn missing\nend\nprint bridge(3)",registry,&trace),NativeError);
  EXPECT_EQ(trace.depth,0);
}
TEST(NativeRuntimeContractTests, ResourceTravelsThroughFunctionAndFieldAndRejectsOperators) {
  FluoraNativeFunction f{sizeof(f),0,bytes("handle"),resource};
  auto p = plugin(); p.functionCount = 1; p.functions = &f; NativePluginDescriptor module(&p,"module"); NativeFunctionRegistry registry; add(registry,module);
  closed = 0;
  EXPECT_EQ(run("struct Box\nx\nend\nfunction same(x) ->\nreturn x\nend\nremember b = Box(same(handle()))\nprint 1",registry),"1.0\n");
  EXPECT_EQ(closed,1);
  for (const auto* source : {"print handle()", "print handle() + 1", "print handle() == handle()", "print \"x\" + handle()", "remember a[1] = {handle()}"}) {
    EXPECT_THROW(run(source,registry),std::invalid_argument);
  }
}
TEST(NativeRuntimeContractTests, PreparedProgramCarriesSourceIntoNestedNativeError) {
  FluoraNativeFunction f{sizeof(f),1,bytes("bridge"),callback};
  auto p = plugin(); p.functionCount = 1; p.functions = &f; NativePluginDescriptor module(&p,"module");
  auto program = ProgramLoader::load("function target(x) ->\nreturn missing\nend\nprint bridge(3)");
  add(program.nativeFunctions,module);
  std::ostringstream output;
  try { Interpreter::execute(program,output); FAIL(); }
  catch (const NativeError& error) {
    const std::string message = error.what();
    EXPECT_NE(message.find("<редактор>"),std::string::npos);
    EXPECT_NE(message.find("module"),std::string::npos);
    EXPECT_NE(message.find("target"),std::string::npos);
  }
}
