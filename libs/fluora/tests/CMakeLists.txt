add_library(NativeTestPlugin MODULE advanced/NativeTestPlugin.cpp)
target_include_directories(NativeTestPlugin PRIVATE "${PROJECT_SOURCE_DIR}/libs/fluora/include")
target_compile_definitions(NativeTestPlugin PRIVATE NATIVE_PLUGIN_VERSION=2)
foreach(plugin IN ITEMS NativeBadVersionPlugin NativeNoEntryPlugin)
  add_library(${plugin} MODULE advanced/NativeTestPlugin.cpp)
  target_include_directories(${plugin} PRIVATE "${PROJECT_SOURCE_DIR}/libs/fluora/include")
endforeach()
target_compile_definitions(NativeBadVersionPlugin PRIVATE NATIVE_PLUGIN_VERSION=99)
target_compile_definitions(NativeNoEntryPlugin PRIVATE NATIVE_PLUGIN_VERSION=2 NATIVE_PLUGIN_NO_ENTRY)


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
target_link_libraries(InterpreterBasicTests PRIVATE FluoraCore GTest::gtest_main)

add_executable(InterpreterTests
    advanced/AutomataContextTests.cpp
    advanced/StatementMachineTests.cpp
    advanced/NativeDescriptorTests.cpp
    advanced/NativeValueStoreTests.cpp
    advanced/NativeResourceTests.cpp
    advanced/NativeSessionTests.cpp
    advanced/NativeHostCallbackTests.cpp
    advanced/NativeHostIoTests.cpp
    advanced/NativeRuntimeContractTests.cpp
    advanced/NativeFunctionTests.cpp
    advanced/NativeLibraryTests.cpp
    advanced/CallFramePoolTests.cpp
    advanced/LocalSlotTests.cpp
    advanced/ArrayFailureTests.cpp
    advanced/LexerTests.cpp
    advanced/ExpressionTreeTests.cpp
    advanced/ExpressionTreeAllocationTests.cpp
    advanced/ParserTests.cpp
    advanced/ProgramLoaderTests.cpp
    advanced/InterpreterTests.cpp
    "${PROJECT_SOURCE_DIR}/tests/support/AllocationFailure.cpp"
)
target_link_libraries(InterpreterTests PRIVATE TestSupport FluoraCore GTest::gtest_main)
add_dependencies(InterpreterTests FluoraCpp InterpreterBasicTests NativeTestPlugin NativeBadVersionPlugin NativeNoEntryPlugin)
target_compile_definitions(InterpreterTests PRIVATE NATIVE_TEST_PLUGIN="$<TARGET_FILE:NativeTestPlugin>"
    NATIVE_BAD_VERSION_PLUGIN="$<TARGET_FILE:NativeBadVersionPlugin>"
    NATIVE_NO_ENTRY_PLUGIN="$<TARGET_FILE:NativeNoEntryPlugin>")
set_target_properties(InterpreterBasicTests InterpreterTests PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/Interpreter/tests")
target_include_directories(InterpreterBasicTests PRIVATE "${PROJECT_SOURCE_DIR}/libs/fluora/src")
target_include_directories(InterpreterTests PRIVATE "${PROJECT_SOURCE_DIR}/libs/fluora/src")
include(GoogleTest)
gtest_discover_tests(InterpreterBasicTests TEST_LIST basicTests)
gtest_discover_tests(InterpreterTests TEST_LIST advancedTests)
set_property(DIRECTORY APPEND PROPERTY TEST_INCLUDE_FILES
    "${CMAKE_CURRENT_SOURCE_DIR}/TestLabels.cmake")

add_test(NAME FluoraCliTests
    COMMAND "${CMAKE_COMMAND}"
        "-DFLUORA_EXECUTABLE=$<TARGET_FILE:FluoraCpp>"
        "-DTEST_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/fluora-cli-tests"
        -P "${CMAKE_CURRENT_SOURCE_DIR}/advanced/CliTests.cmake"
)
set_tests_properties(FluoraCliTests PROPERTIES LABELS "Interpreter;InterpreterAdvanced")
