add_library(ThirdLabPaths INTERFACE
    "${CMAKE_CURRENT_SOURCE_DIR}/include/graph_algorithms/ShortestPath.h"
    "${CMAKE_CURRENT_SOURCE_DIR}/include/graph_algorithms/ShortestPath.tpp"
)

target_include_directories(ThirdLabPaths INTERFACE "${CMAKE_CURRENT_SOURCE_DIR}/include")

target_link_libraries(ThirdLabPaths INTERFACE Graph Optional)
