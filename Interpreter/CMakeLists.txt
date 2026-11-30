# MiniLangCore используется CLI, GUI и тестами интерпретатора.
add_library(MiniLangCore STATIC
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.h"
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.tpp"
    sources/lexer/lexer.cpp
    sources/parser/parser.cpp
    sources/parser/modules/parseContext.cpp
    sources/parser/modules/expressionParser.cpp
    sources/parser/modules/statementParser.cpp
    headers/loader/loadState.h
    headers/loader/programLoader.h
    sources/loader/programLoader.cpp
    enums/tokenType.h
    headers/ast/expressionTree.h
    sources/ast/expressionTree.cpp
    sources/ast/ast.cpp
    headers/runtime/value.h
    sources/runtime/value.cpp
    sources/runtime/environment.cpp
    sources/runtime/interpreter.cpp
    headers/runtime/modules/observer.h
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

if(BUILD_TESTING)
    add_executable(InterpreterTests
        tests/LexerTests.cpp
        tests/ExpressionTreeTests.cpp
        tests/ExpressionTreeAllocationTests.cpp
        tests/ParserTests.cpp
        tests/ProgramLoaderTests.cpp
        tests/InterpreterTests.cpp
        "${PROJECT_SOURCE_DIR}/DataStructures/tests/AllocationFailure.cpp"
    )
    target_link_libraries(InterpreterTests PRIVATE MiniLangCore GTest::gtest_main)
    add_dependencies(InterpreterTests MiniLangCpp)
    include(GoogleTest)
    gtest_discover_tests(InterpreterTests PROPERTIES LABELS Interpreter)

    add_test(NAME MiniLangCliTests
        COMMAND "${CMAKE_COMMAND}"
            "-DMINILANG_EXECUTABLE=$<TARGET_FILE:MiniLangCpp>"
            "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/minilang-cli-tests"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/CliTests.cmake"
    )
    set_tests_properties(MiniLangCliTests PROPERTIES LABELS Interpreter)
endif()

if(BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
    add_executable(MiniLangGui "${PROJECT_SOURCE_DIR}/GUI/source/MiniLangGui.cpp")
    target_link_libraries(MiniLangGui PRIVATE MiniLangCore Qt6::Widgets)
endif()
