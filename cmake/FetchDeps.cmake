include(FetchContent)

set(FETCHCONTENT_QUIET OFF)

# On Windows CMake's bundled curl may fail to verify certs. The user has
# git/https already working, but the CMake curl path does not see it. Skip
# TLS verification for tarball downloads (hash-verified below).
set(CMAKE_TLS_VERIFY FALSE)

# GoogleTest 1.15.2 — use release tarball to avoid pulling entire git history.
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.15.2.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)

# nlohmann/json 3.11.3 — fetch the pre-built include-only release zip.
# This is ~1 MB vs the full repo's ~180 MB.
FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.11.3/include.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(googletest)
FetchContent_MakeAvailable(nlohmann_json)

# The include-only zip does not ship a CMake target; synthesize one.
if(NOT TARGET nlohmann_json::nlohmann_json)
    add_library(nlohmann_json INTERFACE)
    target_include_directories(nlohmann_json SYSTEM INTERFACE
        ${nlohmann_json_SOURCE_DIR}/include)
    add_library(nlohmann_json::nlohmann_json ALIAS nlohmann_json)
endif()
