# MiniLangCore используется CLI, GUI и тестами интерпретатора.
add_library(MiniLangCore STATIC
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.h"
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.tpp"
    sources/lexer/lexer.cpp
    sources/parser/parser.cpp
    sources/parser/modules/parseContext.cpp
    sources/parser/modules/expressionParser.cpp
    sources/parser/modules/statementParser.cpp
    sources/parser/modules/statementHandlers/parseGlobal.cpp
    sources/parser/modules/statementHandlers/parseDeclaration.cpp
    sources/parser/modules/statementHandlers/parseUpdate.cpp
    sources/parser/modules/statementHandlers/parsePrint.cpp
    sources/parser/modules/statementHandlers/parseWhen.cpp
    sources/parser/modules/statementHandlers/parseRepeatWhile.cpp
    sources/parser/modules/statementHandlers/parseFor.cpp
    sources/parser/modules/statementHandlers/parseReturn.cpp
    sources/parser/modules/statementHandlers/parseLoopControl.cpp
    sources/parser/modules/statementHandlers/parseStruct.cpp
    sources/parser/modules/statementHandlers/parseFunction.cpp
    headers/parser/modules/parseContextMachine.h
    headers/loader/loadState.h
    headers/loader/fileLoadMachine.h
    headers/loader/programLoader.h
    sources/loader/programLoader.cpp
    enums/tokenType.h
    headers/ast/expressionTree.h
    sources/ast/expressionTree.cpp
    sources/ast/ast.cpp
    headers/runtime/value.h
    sources/runtime/value.cpp
    headers/runtime/callFramePool.h
    sources/runtime/callFramePool.cpp
    sources/runtime/environment.cpp
    sources/runtime/interpreter.cpp
    headers/runtime/modules/observer.h
    headers/runtime/modules/executionControl.h
    headers/runtime/modules/executionContext.h
    sources/runtime/modules/executionContext.cpp
    headers/runtime/modules/expressionEvaluator.h
    sources/runtime/modules/expressionEvaluator.cpp
    headers/runtime/modules/statementExecutor.h
    sources/runtime/modules/statementExecutor.cpp
)
target_include_directories(MiniLangCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/headers"
        "${CMAKE_CURRENT_SOURCE_DIR}/enums"
)
target_link_libraries(MiniLangCore
    PUBLIC Array BinaryTree Optional SmartPointer
    PRIVATE ThirdLabStateMachine
)

add_executable(MiniLangCpp main.cpp)
target_link_libraries(MiniLangCpp PRIVATE MiniLangCore)
install(PROGRAMS "$<TARGET_FILE:MiniLangCpp>"
    DESTINATION bin
    RENAME "mini${CMAKE_EXECUTABLE_SUFFIX}"
)

option(MINILANG_AUTO_INSTALL "Обновлять mini после сборки" OFF)
if(MINILANG_AUTO_INSTALL)
  add_custom_command(TARGET MiniLangCpp POST_BUILD
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}"
      --prefix "$ENV{HOME}/.local"
      --config "$<CONFIG>"
    VERBATIM
  )
endif()

if(BUILD_TESTING)
    # Бенчмарки запускаются вручную, чтобы замеры не входили в обычный CTest
    add_executable(InterpreterBenchmarks EXCLUDE_FROM_ALL
        tests/benchmarks/BenchmarkSupport.cpp
        tests/benchmarks/LexerBenchmarks.cpp
        tests/benchmarks/ParserBenchmarks.cpp
        tests/benchmarks/AstBenchmarks.cpp
        tests/benchmarks/ValueBenchmarks.cpp
        tests/benchmarks/EnvironmentBenchmarks.cpp
        tests/benchmarks/CallFramePoolBenchmarks.cpp
        tests/benchmarks/ExpressionEvaluatorBenchmarks.cpp
        tests/benchmarks/StatementExecutorBenchmarks.cpp
        tests/benchmarks/LoaderBenchmarks.cpp
        tests/benchmarks/ScalingBenchmarks.cpp
        tests/benchmarks/InvalidAstBenchmarks.cpp
        tests/benchmarks/IoBenchmarks.cpp
        tests/benchmarks/InterpreterBenchmarks.cpp
    )
    target_link_libraries(InterpreterBenchmarks PRIVATE MiniLangCore GTest::gtest_main)
    add_executable(InterpreterBasicTests
        tests/basic/AutomataTests.cpp
        tests/basic/LexerTests.cpp
        tests/basic/ParserTests.cpp
        tests/basic/InterpreterTests.cpp
        tests/basic/ComponentTests.cpp
        tests/basic/LoaderTests.cpp
        tests/basic/ArrayTests.cpp
        tests/basic/AstTests.cpp
    )
    target_link_libraries(InterpreterBasicTests PRIVATE MiniLangCore GTest::gtest_main)

    add_executable(InterpreterTests
        tests/advanced/AutomataContextTests.cpp
        tests/advanced/CallFramePoolTests.cpp
        tests/advanced/ArrayFailureTests.cpp
        tests/advanced/LexerTests.cpp
        tests/advanced/ExpressionTreeTests.cpp
        tests/advanced/ExpressionTreeAllocationTests.cpp
        tests/advanced/ParserTests.cpp
        tests/advanced/ProgramLoaderTests.cpp
        tests/advanced/InterpreterTests.cpp
        "${PROJECT_SOURCE_DIR}/DataStructures/tests/AllocationFailure.cpp"
    )
    target_link_libraries(InterpreterTests PRIVATE MiniLangCore GTest::gtest_main)
    add_dependencies(InterpreterTests MiniLangCpp InterpreterBasicTests)
    include(GoogleTest)
    gtest_discover_tests(InterpreterBasicTests TEST_LIST basicTests)
    gtest_discover_tests(InterpreterTests TEST_LIST advancedTests)
    set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/tests/TestLabels.cmake")

    add_test(NAME MiniLangCliTests
        COMMAND "${CMAKE_COMMAND}"
            "-DMINILANG_EXECUTABLE=$<TARGET_FILE:MiniLangCpp>"
            "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/minilang-cli-tests"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/advanced/CliTests.cmake"
    )
    set_tests_properties(MiniLangCliTests PROPERTIES LABELS "Interpreter;InterpreterAdvanced")
endif()

if(BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
    add_executable(MiniLangGui "${PROJECT_SOURCE_DIR}/GUI/source/MiniLangGui.cpp")
    target_link_libraries(MiniLangGui PRIVATE MiniLangCore Qt6::Widgets)
endif()
