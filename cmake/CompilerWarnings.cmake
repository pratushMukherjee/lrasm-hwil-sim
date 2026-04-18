# Project-only strict warnings. Apply via target_link_libraries(<tgt> PRIVATE lrasm_warnings).
# Do NOT use add_compile_options at directory level — it would poison FetchContent targets.

add_library(lrasm_warnings INTERFACE)

set(LRASM_CXX_FLAGS
    -Wall
    -Wextra
    -Wpedantic
    -Werror
    -Wshadow
    -Wnon-virtual-dtor
    -Wold-style-cast
    -Wcast-align
    -Wunused
    -Woverloaded-virtual
    -Wconversion
    -Wsign-conversion
    -Wnull-dereference
    -Wdouble-promotion
    -Wformat=2
)

target_compile_options(lrasm_warnings INTERFACE ${LRASM_CXX_FLAGS})
target_compile_features(lrasm_warnings INTERFACE cxx_std_17)
