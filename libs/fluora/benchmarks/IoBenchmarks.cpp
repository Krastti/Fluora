#include "RuntimeSupport.h"

namespace minilang::bench {
namespace {
TEST(ExpressionIoBenchmarks, ReadLineAndReadNumberWithStreamRewind) {
  for (const auto& item : {ScriptCase{"ReadLine", "readLine()", "hello", "hello\n"},
                           ScriptCase{"ReadNumber", "readNumber()", "12.5", " 12.5 \n"}}) {
    Runtime runtime(item.input);
    const auto tree = expression(item.source);
    Value result;
    measure([&] {
      runtime.input.clear(); runtime.input.seekg(0);
      result = runtime.expressions.evaluate(*tree.getRoot());
    }, [&] { ASSERT_EQ(ExpressionEvaluator::formatValue(result), item.expected); }, std::string("rewindAnd") + item.name);
  }
}

TEST(ExpressionIoBenchmarks, ReadAndWriteText) {
  TemporaryDirectory files;
  const auto path = files.write("data.txt", std::string(4096, 'x'));
  Runtime runtime;
  const auto read = expression("readText(\"" + path.generic_string() + "\")");
  const auto write = expression("writeText(\"" + path.generic_string() + "\", \"new text\")");
  Value result;
  measure([&] { result = runtime.expressions.evaluate(*read.getRoot()); }, [&] {
    ASSERT_EQ(std::get<std::string>(result), std::string(4096, 'x'));
  }, "readText4096Bytes");
  measure([&] { runtime.expressions.evaluateDiscarded(*write.getRoot()); }, [&] {
    std::ifstream input(path, std::ios::binary);
    const std::string contents((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    ASSERT_EQ(contents, "new text");
  }, "writeText");
}

TEST(ExpressionIoBenchmarks, MissingFileAndInvalidWriteTarget) {
  TemporaryDirectory files;
  Runtime runtime;
  const auto read = expression("readText(\"" + (files.path / "missing").generic_string() + "\")");
  const auto write = expression("writeText(\"" + files.path.generic_string() + "\", \"x\")");
  measureError<std::runtime_error>([&] { runtime.expressions.evaluate(*read.getRoot()); }, "readText", "rejectMissingReadFile");
  measureError<std::runtime_error>([&] { runtime.expressions.evaluateDiscarded(*write.getRoot()); }, "writeText", "rejectDirectoryWrite");
}

TEST(ExpressionIoBenchmarks, WriteHasNoValueAndEmbeddedNulPath) {
  TemporaryDirectory files;
  Runtime runtime;
  const auto write = expression("writeText(\"" + (files.path / "out").generic_string() + "\", \"x\")");
  measureError<std::logic_error>([&] { runtime.expressions.evaluate(*write.getRoot()); }, "не вернуло значение", "rejectWriteAsValue");
  std::string source = "readText(\"a";
  source.push_back('\0'); source += "b\")";
  const auto read = expression(source);
  measureError<std::runtime_error>([&] { runtime.expressions.evaluate(*read.getRoot()); }, "readText", "rejectNulReadPath");
}
}
}

namespace minilang::bench {
TEST(ExpressionIoBenchmarks, BinaryAndEmptyPayloads) {
  TemporaryDirectory files;
  Runtime runtime;
  const auto path = files.path / "bytes.txt";
  const auto write = expression("writeText(\"" + path.generic_string() + "\", payload)");
  const auto read = expression("readText(\"" + path.generic_string() + "\")");
  for (const auto& payload : {std::string("a\0b\n\r", 6), std::string()}) {
    runtime.context.environment.assign("payload", payload);
    measure([&] { runtime.expressions.evaluateDiscarded(*write.getRoot()); }, [&] {
      const auto result = runtime.expressions.evaluate(*read.getRoot());
      ASSERT_EQ(std::get<std::string>(result), payload);
    }, payload.empty() ? "writeEmptyText" : "writeBinaryText");
    Value result;
    measure([&] { result = runtime.expressions.evaluate(*read.getRoot()); }, [&] {
      ASSERT_EQ(std::get<std::string>(result), payload);
    }, payload.empty() ? "readEmptyText" : "readBinaryText");
  }
}

TEST(ExpressionIoBenchmarks, CrLfAndFinalLineWithoutNewline) {
  for (const auto& item : {ScriptCase{"ReadLineCrLf", "readLine()", "hello", "hello\r\n"},
                           ScriptCase{"ReadLineEof", "readLine()", "last", "last"},
                           ScriptCase{"ReadNumberCrLf", "readNumber()", "2.5", "2.5\r\n"}}) {
    Runtime runtime(item.input);
    const auto tree = expression(item.source);
    Value result;
    measure([&] {
      runtime.input.clear(); runtime.input.seekg(0);
      result = runtime.expressions.evaluate(*tree.getRoot());
    }, [&] { ASSERT_EQ(ExpressionEvaluator::formatValue(result), item.expected); }, item.name);
  }
}
}
