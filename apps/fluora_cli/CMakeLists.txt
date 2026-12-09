add_executable(FluoraCpp main.cpp)
target_link_libraries(FluoraCpp PRIVATE FluoraCore)
set_target_properties(FluoraCpp PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${PROJECT_BINARY_DIR}/Interpreter")
install(PROGRAMS "$<TARGET_FILE:FluoraCpp>"
    DESTINATION bin
    RENAME "fluora${CMAKE_EXECUTABLE_SUFFIX}"
)

if(FLUORA_AUTO_INSTALL)
  add_custom_command(TARGET FluoraCpp POST_BUILD
    COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}"
      --prefix "$ENV{HOME}/.local"
      --config "$<CONFIG>"
    VERBATIM
  )
endif()
