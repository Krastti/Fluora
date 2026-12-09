# Бенчмарки запускаются вручную, чтобы замеры не входили в обычный CTest
add_executable(InterpreterBenchmarks EXCLUDE_FROM_ALL
    BenchmarkSupport.cpp
    LexerBenchmarks.cpp
    ParserBenchmarks.cpp
    StatementMachineBenchmarks.cpp
    AstBenchmarks.cpp
    ValueBenchmarks.cpp
    EnvironmentBenchmarks.cpp
    CallFramePoolBenchmarks.cpp
    ExpressionEvaluatorBenchmarks.cpp
    StatementExecutorBenchmarks.cpp
    LoaderBenchmarks.cpp
    ScalingBenchmarks.cpp
    InvalidAstBenchmarks.cpp
    IoBenchmarks.cpp
    InterpreterBenchmarks.cpp
)
target_link_libraries(InterpreterBenchmarks PRIVATE FluoraCore GTest::gtest_main)
target_include_directories(InterpreterBenchmarks PRIVATE "${PROJECT_SOURCE_DIR}/libs/fluora/src")
set_target_properties(InterpreterBenchmarks PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/Interpreter/tests/benchmarks")
