add_subdirectory(benchmarks)

add_executable(InterpreterBasicTests
    basic/AutomataTests.cpp
    basic/LexerTests.cpp
    basic/ParserTests.cpp
    basic/InterpreterTests.cpp
    basic/ComponentTests.cpp
    basic/LoaderTests.cpp
    basic/ArrayTests.cpp
    basic/AstTests.cpp
)
target_link_libraries(InterpreterBasicTests PRIVATE MiniLangCore GTest::gtest_main)

add_executable(InterpreterTests
    advanced/AutomataContextTests.cpp
    advanced/CallFramePoolTests.cpp
    advanced/ArrayFailureTests.cpp
    advanced/LexerTests.cpp
    advanced/ExpressionTreeTests.cpp
    advanced/ExpressionTreeAllocationTests.cpp
    advanced/ParserTests.cpp
    advanced/ProgramLoaderTests.cpp
    advanced/InterpreterTests.cpp
    "${PROJECT_SOURCE_DIR}/DataStructures/tests/AllocationFailure.cpp"
)
target_link_libraries(InterpreterTests PRIVATE MiniLangCore GTest::gtest_main)
add_dependencies(InterpreterTests MiniLangCpp InterpreterBasicTests)
include(GoogleTest)
gtest_discover_tests(InterpreterBasicTests TEST_LIST basicTests)
gtest_discover_tests(InterpreterTests TEST_LIST advancedTests)
set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/TestLabels.cmake")

add_test(NAME MiniLangCliTests
    COMMAND "${CMAKE_COMMAND}"
        "-DMINILANG_EXECUTABLE=$<TARGET_FILE:MiniLangCpp>"
        "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/minilang-cli-tests"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/advanced/CliTests.cmake"
)
set_tests_properties(MiniLangCliTests PROPERTIES LABELS "Interpreter;InterpreterAdvanced")
