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
    include/native/loading/nativeLibrary.h
    include/native/abi/plugin.h
    src/native/functions/nativeFunctionRegistry.cpp
    include/native/functions/nativeFunction.h
    include/native/functions/nativeFunctionRegistry.h
    src/lexer/lexer.cpp
    src/parser/parser.cpp
    ${statementModuleSources}
    ${statementHandlerSources}
    ${runtimeModuleSources}
    ${runtimeSources}
    include/parser/statementState.h
    include/parser/modules/parseContextMachine.h
    include/loader/loadState.h
    include/loader/fileLoadMachine.h
    include/loader/programLoader.h
    src/loader/programLoader.cpp
    include/lexer/sourcePosition.h
    include/lexer/tokenType.h
    include/ast/expressionTree.h
    src/ast/expressionTree.cpp
    src/ast/ast.cpp
    include/runtime/runtimeDiagnostic.h
    include/runtime/runtimeError.h
    include/environment/environment.h
    include/environment/environment.tpp
    include/environment/value.h
    include/runtime/callFrame.h
    include/runtime/callFramePool.h
    include/runtime/callFramePool.tpp
    include/runtime/modules/observer.h
    include/runtime/modules/executionControl.h
    include/runtime/modules/executionContext.h
    include/runtime/modules/expressionEvaluator.h
    include/runtime/modules/statementExecutor.h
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
