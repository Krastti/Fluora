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

# MiniLangCore используется CLI, GUI и тестами интерпретатора.
add_library(MiniLangCore STATIC
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.h"
    "${PROJECT_SOURCE_DIR}/Labs/FirstLab/headers/BinaryTreeBase.tpp"
    sources/lexer/lexer.cpp
    sources/parser/parser.cpp
    ${statementModuleSources}
    ${statementHandlerSources}
    ${runtimeModuleSources}
    ${runtimeSources}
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
    add_subdirectory(tests)
endif()

if(BUILD_GUI)
    find_package(Qt6 6.2 REQUIRED COMPONENTS Widgets)
    add_executable(MiniLangGui "${PROJECT_SOURCE_DIR}/GUI/source/MiniLangGui.cpp")
    target_link_libraries(MiniLangGui PRIVATE MiniLangCore Qt6::Widgets)
endif()
