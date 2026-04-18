cmake_minimum_required(VERSION 3.20)
project(lrasm_hwil_sim
    VERSION 0.1.0
    DESCRIPTION "LRASM Hardware-in-the-Loop Simulator"
    LANGUAGES C CXX
)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

# Reduce binary bloat in Release on MinGW.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU" AND CMAKE_BUILD_TYPE STREQUAL "Release")
    set(CMAKE_CXX_FLAGS_RELEASE "-O2 -DNDEBUG")
endif()

# On MinGW, link the runtime statically so the produced exe does not depend on
# whichever libstdc++-6.dll is first in PATH (Git Bash ships an older one).
if(MINGW)
    add_link_options(-static -static-libgcc -static-libstdc++)
endif()

list(APPEND CMAKE_MODULE_PATH ${CMAKE_CURRENT_SOURCE_DIR}/cmake)

include(CompilerWarnings)
include(FetchDeps)

enable_testing()

# Core library — collects all modules.
add_library(lrasm_core STATIC
    src/clock.cpp
    src/scheduler.cpp
    src/message_bus.cpp
    src/sim_driver.cpp
    src/hwil/udp_transport.cpp
    src/hwil/tcp_transport.cpp
    src/hwil/frame.cpp
    src/sensors/rf_seeker.cpp
    src/sensors/ir_seeker.cpp
    src/sensors/gps.cpp
    src/sensors/imu.cpp
    src/countermeasures/chaff_cloud.cpp
    src/countermeasures/flare.cpp
    src/countermeasures/jammer.cpp
    src/truth/rigid_body.cpp
    src/truth/scenario.cpp
    src/util/rng.cpp
    src/util/logger.cpp
)

target_include_directories(lrasm_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(lrasm_core
    PUBLIC  nlohmann_json::nlohmann_json
    PRIVATE lrasm_warnings
)

# Windows socket library.
if(WIN32)
    target_link_libraries(lrasm_core PUBLIC ws2_32)
endif()

# Threading.
find_package(Threads REQUIRED)
target_link_libraries(lrasm_core PUBLIC Threads::Threads)

add_subdirectory(src/apps)
add_subdirectory(tests)
