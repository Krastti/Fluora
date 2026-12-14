#ifndef DATASTRUCTURES_INTERPRETER_BENCHMARK_SUPPORT_H
#define DATASTRUCTURES_INTERPRETER_BENCHMARK_SUPPORT_H

#include "ds/array/Array.h"
#include "fluora/lexer/lexer.h"
#include "fluora/parser/parser.h"
#include "fluora/parser/modules/ExpressionParser.h"
#include "fluora/runtime/interpreter.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>

namespace minilang::bench {

struct Statistics {
  double median;
  double lowerQuartile;
  double upperQuartile;
};

Statistics summarize(Array<double> samples);
void recordMeasurement(const std::string& operation, const Statistics& statistics);
std::size_t setting(const char* name, std::size_t fallback, std::size_t maximum);
ast::ExpressionTree expression(const std::string& source);

// Автоматическая калибровка стремится к 5 мс на серию; проверки и статистика вне таймера
// MINILANG_BENCHMARK_ITERATIONS задаёт фиксированный пакет, MINILANG_BENCHMARK_SAMPLES — число серий
// Время включает уничтожение временных результатов и явный сброс внутри action
// Сырые серии включаются через MINILANG_BENCHMARK_RAW=1; XML — через --gtest_output=xml:<путь>
template<typename Action, typename Check>
void measure(Action&& action, Check&& check, const std::string& operation) {
  const auto& name = operation;
  const char* rawSetting = std::getenv("MINILANG_BENCHMARK_RAW");
  const bool rawOutput = rawSetting && std::string(rawSetting) == "1";
  const auto samples = setting("MINILANG_BENCHMARK_SAMPLES", 9, 1000);
  std::size_t iterations = setting("MINILANG_BENCHMARK_ITERATIONS", 0, 10000000);
  const auto batch = [&](const std::size_t count) {
    const auto start = std::chrono::steady_clock::now();
    for (std::size_t i = 0; i < count; ++i) {
      action();
      std::atomic_signal_fence(std::memory_order_seq_cst);
    }
    return std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - start).count();
  };
  action();
  check();
  if (testing::Test::HasFatalFailure()) return;
  if (iterations == 0) {
    iterations = 1;
    while (batch(iterations) < 5000000.0 && iterations < 65536) iterations *= 2;
    check();
    if (testing::Test::HasFatalFailure()) return;
  }
  Array<double> times;
  const auto* info = testing::UnitTest::GetInstance()->current_test_info();
  for (std::size_t sample = 0; sample < samples; ++sample) {
    const double ns = batch(iterations) / static_cast<double>(iterations);
    check();
    if (testing::Test::HasFatalFailure()) return;
    times.push_back(ns);
    if (rawOutput) std::cout << "BENCH_SAMPLE," << info->test_suite_name() << '.' << info->name() << '.' << name
              << ',' << sample << ',' << iterations << ',' << ns / 1000000.0 << '\n';
  }
  const auto stats = summarize(std::move(times));
  if (!testing::Test::HasFailure()) recordMeasurement(name, stats);
  testing::Test::RecordProperty(name + "_median_ms", std::to_string(stats.median / 1000000.0));
  testing::Test::RecordProperty(name + "_q1_ms", std::to_string(stats.lowerQuartile / 1000000.0));
  testing::Test::RecordProperty(name + "_q3_ms", std::to_string(stats.upperQuartile / 1000000.0));
  testing::Test::RecordProperty(name + "_iterations", std::to_string(iterations));
  testing::Test::RecordProperty(name + "_samples", std::to_string(samples));
  if (rawOutput) std::cout << "BENCH_RESULT," << info->test_suite_name() << '.' << info->name() << '.' << name
            << ',' << stats.median / 1000000.0 << ',' << stats.lowerQuartile / 1000000.0 << ',' << stats.upperQuartile / 1000000.0 << '\n';
}

// Ошибочный путь измеряется вместе с созданием и раскруткой исключения нужного типа
// Проверяем последнее сообщение после каждого пакета, неожиданное исключение не перехватываем
template<typename Exception = std::invalid_argument, typename Action>
void measureError(Action&& action, const std::string& fragment, const std::string& operation) {
  bool caught = false;
  std::string message;
  measure([&] {
    caught = false;
    try { action(); }
    catch (const Exception& error) { caught = true; message = error.what(); }
  }, [&] {
    ASSERT_TRUE(caught);
    ASSERT_NE(message.find(fragment), std::string::npos) << message;
  }, operation);
}

// Каталог каждого теста уникален; удаляются только созданные им файлы
class TemporaryDirectory {
public:
  TemporaryDirectory();
  ~TemporaryDirectory();
  TemporaryDirectory(const TemporaryDirectory&) = delete;
  TemporaryDirectory& operator=(const TemporaryDirectory&) = delete;
  std::filesystem::path path;
  std::filesystem::path write(const std::string& name, const std::string& contents) const;
};

struct ScriptCase {
  const char* name;
  const char* source;
  const char* expected;
  const char* input = "";
};

struct ErrorCase {
  const char* name;
  const char* source;
  const char* message;
  const char* input = "";
};

std::string caseName(const testing::TestParamInfo<ScriptCase>& info);
std::string errorName(const testing::TestParamInfo<ErrorCase>& info);

}

#endif
