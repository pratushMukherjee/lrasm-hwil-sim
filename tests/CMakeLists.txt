include(GoogleTest)

set(TEST_SOURCES
    test_clock.cpp
    test_scheduler.cpp
    test_message_bus.cpp
    test_frame.cpp
    test_udp_loopback.cpp
    test_rf_seeker.cpp
    test_ir_seeker.cpp
    test_gps.cpp
    test_imu.cpp
    test_chaff.cpp
    test_flare.cpp
    test_jammer.cpp
    test_scenario_loader.cpp
    test_end_to_end.cpp
    test_vec3.cpp
    test_rng.cpp
    test_rigid_body.cpp
    test_logger.cpp
    test_sim_driver.cpp
)

add_executable(lrasm_tests ${TEST_SOURCES})
target_link_libraries(lrasm_tests
    PRIVATE
        lrasm_core
        lrasm_warnings
        GTest::gtest
        GTest::gtest_main
)
target_include_directories(lrasm_tests PRIVATE ${CMAKE_SOURCE_DIR}/include)
target_compile_definitions(lrasm_tests PRIVATE
    LRASM_SCENARIOS_DIR="${CMAKE_SOURCE_DIR}/scenarios"
)

gtest_discover_tests(lrasm_tests
    DISCOVERY_MODE PRE_TEST
)

# Also register a coarse-grained net-labeled test so ctest -L net finds at
# least one entry (gtest_discover_tests expands to many unnamed-label entries).
add_test(NAME net.udp_loopback
         COMMAND lrasm_tests --gtest_filter=UdpLoopback.*)
set_tests_properties(net.udp_loopback PROPERTIES LABELS "net")
