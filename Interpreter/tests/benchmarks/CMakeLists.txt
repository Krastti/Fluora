# Бенчмарки запускаются вручную, чтобы замеры не входили в обычный CTest
add_executable(InterpreterBenchmarks EXCLUDE_FROM_ALL
    BenchmarkSupport.cpp
    LexerBenchmarks.cpp
    ParserBenchmarks.cpp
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
target_link_libraries(InterpreterBenchmarks PRIVATE MiniLangCore GTest::gtest_main)
