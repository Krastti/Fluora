#include "BenchmarkSupport.h"

#include <charconv>
#include <cstdlib>
#include <iomanip>
#include <locale>
#include <system_error>

namespace minilang::bench {

namespace {

struct Measurement {
  std::string suite;
  std::string scenario;
  std::string operation;
  Statistics statistics;
};

// Миллисекунды с шестью знаками сохраняют видимыми замеры порядка наносекунд
std::string summary(const Array<Measurement>& measurements) {
  if (measurements.size() == 0) return "";
  std::size_t scenarioWidth = 8;
  std::size_t operationWidth = 9;
  for (const auto& item : measurements) {
    scenarioWidth = std::max(scenarioWidth, item.scenario.size());
    operationWidth = std::max(operationWidth, item.operation.size());
  }
  std::ostringstream output;
  output.imbue(std::locale::classic());
  output << "\nСводка бенчмарков · измерений: " << measurements.size() << '\n'
         << "Время на операцию в ms; Q1–Q3 — средние 50% серий.\n";
  std::string suite;
  for (const auto& item : measurements) {
    if (item.suite != suite) {
      suite = item.suite;
      output << '\n' << suite << '\n'
             << std::left << std::setw(scenarioWidth) << "Scenario" << "  "
             << std::setw(operationWidth) << "Operation" << "  "
             << std::right << std::setw(12) << "Median" << "  "
             << std::setw(12) << "Q1" << "  " << std::setw(12) << "Q3" << "  Unit\n"
             << std::string(scenarioWidth + operationWidth + 50, '-') << '\n';
    }
    const auto& stats = item.statistics;
    output << std::left << std::setw(scenarioWidth) << item.scenario << "  "
           << std::setw(operationWidth) << item.operation << "  "
           << std::right << std::fixed << std::setprecision(6)
           << std::setw(12) << stats.median / 1000000.0 << "  "
           << std::setw(12) << stats.lowerQuartile / 1000000.0 << "  "
           << std::setw(12) << stats.upperQuartile / 1000000.0 << "  " << "ms" << '\n';
  }
  return output.str();
}

class SummaryListener : public testing::EmptyTestEventListener {
public:
  Array<Measurement> measurements;

  void OnTestIterationStart(const testing::UnitTest&, int) override {
    measurements = Array<Measurement>{};
  }

  void OnTestIterationEnd(const testing::UnitTest&, int) override {
    std::cout << summary(measurements);
  }
};

}

void recordMeasurement(const std::string& operation, const Statistics& statistics) {
  static auto* listener = [] {
    auto* result = new SummaryListener;
    testing::UnitTest::GetInstance()->listeners().Append(result);
    return result;
  }();
  const auto* info = testing::UnitTest::GetInstance()->current_test_info();
  listener->measurements.push_back({info->test_suite_name(), info->name(), operation, statistics});
}

Statistics summarize(Array<double> samples) {
  if (samples.size() == 0) throw std::invalid_argument("Пустая серия измерений");
  std::sort(samples.begin(), samples.end());
  const auto median = [&](std::size_t first, std::size_t count) {
    const auto middle = first + count / 2;
    return count % 2 ? samples[middle] : (samples[middle - 1] + samples[middle]) / 2;
  };
  const auto count = samples.size();
  if (count == 1) return {samples[0], samples[0], samples[0]};
  return {median(0, count), median(0, count / 2), median((count + 1) / 2, count / 2)};
}

std::size_t setting(const char* name, const std::size_t fallback, const std::size_t maximum) {
  const char* text = std::getenv(name);
  if (!text) return fallback;
  const std::string value(text);
  std::size_t result = 0;
  const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
  if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || result == 0 || result > maximum) {
    throw std::invalid_argument(std::string("Некорректный параметр бенчмарка: ") + name);
  }
  return result;
}

ast::ExpressionTree expression(const std::string& source) {
  const auto tokens = Lexer::tokenize(source);
  ParseContext context(tokens);
  ExpressionParser parser(context);
  auto tree = parser.parseEquality();
  if (context.at(context.position()).type != TokenType::EndOfFile) {
    throw std::invalid_argument("Лишние токены в выражении бенчмарка");
  }
  return tree;
}

TemporaryDirectory::TemporaryDirectory() {
  static std::atomic<std::size_t> sequence{0};
  const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
  for (std::size_t attempt = 0; attempt < 100; ++attempt) {
    path = std::filesystem::temp_directory_path() /
      ("minilang-benchmark-" + std::to_string(stamp) + '-' + std::to_string(sequence++));
    if (std::filesystem::create_directory(path)) return;
  }
  throw std::runtime_error("Не удалось создать каталог бенчмарка");
}

TemporaryDirectory::~TemporaryDirectory() {
  std::error_code error;
  std::filesystem::remove_all(path, error);
}

std::filesystem::path TemporaryDirectory::write(const std::string& name, const std::string& contents) const {
  const auto target = path / name;
  std::filesystem::create_directories(target.parent_path());
  std::ofstream output(target, std::ios::binary);
  output.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  output.close();
  if (!output) throw std::runtime_error("Не удалось записать данные бенчмарка");
  return target;
}

std::string caseName(const testing::TestParamInfo<ScriptCase>& info) { return info.param.name; }
std::string errorName(const testing::TestParamInfo<ErrorCase>& info) { return info.param.name; }

TEST(BenchmarkSupport, FormatsCompactSummary) {
  EXPECT_TRUE(summary({}).empty());
  Array<Measurement> measurements;
  measurements.push_back({"Lexer", "Small", "tokenize", {1250, 1000, 1500}});
  measurements.push_back({"Lexer", "Large", "tokenize", {2000000, 1000000, 3000000}});
  measurements.push_back({"Parser", "Small", "parse", {50, 40, 60}});
  const auto text = summary(measurements);
  EXPECT_NE(text.find("0.001250"), std::string::npos);
  EXPECT_NE(text.find("2.000000"), std::string::npos);
  EXPECT_NE(text.find("0.000050"), std::string::npos);
  EXPECT_EQ(text.find("us\n"), std::string::npos);
  EXPECT_NE(text.find("ms\n"), std::string::npos);
  EXPECT_EQ(text.find("ns\n"), std::string::npos);
  const auto lexer = text.find("\nLexer\n");
  EXPECT_NE(lexer, std::string::npos);
  EXPECT_EQ(text.find("\nLexer\n", lexer + 1), std::string::npos);
  EXPECT_NE(text.find("\nParser\n"), std::string::npos);
}

TEST(BenchmarkSupport, CalculatesMedianAndQuartiles) {
  Array<double> values;
  for (const double value : {4., 1., 3., 2.}) values.push_back(value);
  const auto stats = summarize(std::move(values));
  EXPECT_DOUBLE_EQ(stats.median, 2.5);
  EXPECT_DOUBLE_EQ(stats.lowerQuartile, 1.5);
  EXPECT_DOUBLE_EQ(stats.upperQuartile, 3.5);
  Array<double> singleton;
  singleton.push_back(7.);
  EXPECT_DOUBLE_EQ(summarize(std::move(singleton)).median, 7.);
  EXPECT_THROW(summarize({}), std::invalid_argument);
}

}
