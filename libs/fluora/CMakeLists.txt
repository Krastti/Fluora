file(GLOB statementHandlerSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/parser/modules/statementHandlers/*.cpp"
)

file (GLOB statementModuleSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/parser/modules/*.cpp"
)

file (GLOB runtimeModuleSources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/runtime/modules/*.cpp"
)

file (GLOB runtimeSources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/src/runtime/*.cpp"
)

# FluoraCore используется CLI, GUI и тестами интерпретатора.
add_library(FluoraCore STATIC
    src/native/errors/nativeError.cpp
    src/native/execution/nativeCallContext.cpp
    src/native/storage/nativeValueStore.cpp
    src/native/storage/nativeResourceStore.cpp
    src/native/execution/nativeRunSession.cpp
    src/native/execution/nativeHostServices.cpp
    src/native/loading/nativePluginDescriptor.cpp
    src/native/functions/pluginFunction.cpp
    src/native/loading/nativeLibrary.cpp
    include/fluora/native/loading/nativeLibrary.h
    include/fluora/native/abi/plugin.h
    src/native/functions/nativeFunctionRegistry.cpp
    include/fluora/native/functions/nativeFunction.h
    include/fluora/native/functions/nativeFunctionRegistry.h
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    ${statementModuleSources}
    ${statementHandlerSources}
    ${runtimeModuleSources}
    ${runtimeSources}
    include/fluora/parser/statementState.h
    include/fluora/parser/modules/parseContextMachine.h
    include/fluora/loader/loadState.h
    include/fluora/loader/fileLoadMachine.h
    include/fluora/loader/programLoader.h
    src/loader/programLoader.cpp
    include/fluora/lexer/sourcePosition.h
    include/fluora/lexer/tokenType.h
    include/fluora/ast/expressionTree.h
    src/ast/expressionTree.cpp
    src/ast/ast.cpp
    include/fluora/runtime/runtimeDiagnostic.h
    include/fluora/runtime/runtimeError.h
    include/fluora/runtime/value.h
    include/fluora/runtime/callFramePool.h
    include/fluora/runtime/modules/observer.h
    include/fluora/runtime/modules/executionControl.h
    include/fluora/runtime/modules/executionContext.h
    include/fluora/runtime/modules/expressionEvaluator.h
    include/fluora/runtime/modules/statementExecutor.h
)
target_include_directories(FluoraCore
    PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/include"
    PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/src"
)
set_target_properties(FluoraCore PROPERTIES
    ARCHIVE_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/Interpreter")
target_link_libraries(FluoraCore
    PUBLIC Array BinaryTree Optional SmartPointer ThirdLabStateMachine
    PRIVATE ${CMAKE_DL_LIBS}
)

if(BUILD_TESTING)
  add_subdirectory(tests)
  add_subdirectory(benchmarks)
endif()
