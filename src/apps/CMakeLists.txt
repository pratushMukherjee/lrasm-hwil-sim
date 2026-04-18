add_executable(lrasm_sim lrasm_sim.cpp)
target_link_libraries(lrasm_sim PRIVATE lrasm_core lrasm_warnings)
set_target_properties(lrasm_sim PROPERTIES RUNTIME_OUTPUT_DIRECTORY
                                           ${CMAKE_BINARY_DIR}/apps)

add_executable(hwil_bridge hwil_bridge.cpp)
target_link_libraries(hwil_bridge PRIVATE lrasm_core lrasm_warnings)
set_target_properties(hwil_bridge PROPERTIES RUNTIME_OUTPUT_DIRECTORY
                                             ${CMAKE_BINARY_DIR}/apps)

add_executable(replay replay.cpp)
target_link_libraries(replay PRIVATE lrasm_core lrasm_warnings)
set_target_properties(replay PROPERTIES RUNTIME_OUTPUT_DIRECTORY
                                        ${CMAKE_BINARY_DIR}/apps)
