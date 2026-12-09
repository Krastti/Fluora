file(GLOB statementHandlerSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/sources/parser/modules/statementHandlers/*.cpp"
)

file (GLOB statementModuleSources CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/sources/parser/modules/*.cpp"
)

file (GLOB runtimeModuleSources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/sources/runtime/modules/*.cpp"
)

file (GLOB runtimeSources CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/sources/runtime/*.cpp"
)

# FluoraCore используется CLI, GUI и тестами интерпретатора.
add_library(FluoraCore STATIC
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.h"
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.tpp"
    sources/lexer/lexer.cpp
    sources/parser/parser.cpp
    ${statementModuleSources}
    ${statementHandlerSources}
    ${runtimeModuleSources}
    ${runtimeSources}
    enums/statementState.h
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
    headers/runtime/callFramePool.h
    headers/runtime/modules/observer.h
    headers/runtime/modules/executionControl.h
    headers/runtime/modules/executionContext.h
    headers/runtime/modules/expressionEvaluator.h
    headers/runtime/modules/statementExecutor.h
)
target_include_directories(FluoraCore
    PUBLIC
        "${CMAKE_CURRENT_SOURCE_DIR}/headers"
        "${CMAKE_CURRENT_SOURCE_DIR}/enums"
)
target_link_libraries(FluoraCore
    PUBLIC Array BinaryTree Optional SmartPointer ThirdLabStateMachine
)

add_executable(FluoraCpp main.cpp)
target_link_libraries(FluoraCpp PRIVATE FluoraCore)
install(PROGRAMS "$<TARGET_FILE:FluoraCpp>"
    DESTINATION bin
    RENAME "fluora${CMAKE_EXECUTABLE_SUFFIX}"
)

option(FLUORA_AUTO_INSTALL "Обновлять fluora после сборки" OFF)
if(FLUORA_AUTO_INSTALL)
  add_custom_command(TARGET FluoraCpp POST_BUILD
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}"
      --prefix "$ENV{HOME}/.local"
      --config "$<CONFIG>"
    VERBATIM
  )
endif()

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()

if(BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
    add_executable(FluoraGui "${PROJECT_SOURCE_DIR}/GUI/source/MiniLangGui.cpp")
    target_link_libraries(FluoraGui PRIVATE FluoraCore Qt6::Widgets)
endif()
