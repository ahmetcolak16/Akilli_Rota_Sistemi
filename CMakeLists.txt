cmake_minimum_required(VERSION 3.16)
project(AkilliRotaSistemi VERSION 2.0.0 LANGUAGES C)

set(CMAKE_C_STANDARD 99)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

option(AKILLI_ROTA_BUILD_TESTS "Build automated test targets" ON)
option(AKILLI_ROTA_BUILD_BENCHMARKS "Build benchmark targets" OFF)
option(AKILLI_ROTA_ENABLE_SANITIZERS "Enable ASan and UBSan (GCC/Clang)" OFF)

set(CORE_SOURCES
    graph.c
    data.c
    cost.c
    heap.c
    indexed_heap.c
    result.c
    dijkstra_array.c
    dijkstra_heap.c
    dijkstra_indexed.c
    dijkstra_bidirectional.c
    csr_graph.c
    route_workspace.c
    dijkstra_csr.c
)

add_library(akilli_rota_core STATIC ${CORE_SOURCES})
target_include_directories(akilli_rota_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(MSVC)
    target_compile_options(akilli_rota_core PUBLIC /W4)
else()
    target_compile_options(akilli_rota_core PUBLIC -Wall -Wextra -Wpedantic)
    find_library(MATH_LIB m)
    if(MATH_LIB)
        target_link_libraries(akilli_rota_core PUBLIC ${MATH_LIB})
    endif()
endif()

if(AKILLI_ROTA_ENABLE_SANITIZERS AND NOT MSVC)
    target_compile_options(akilli_rota_core PUBLIC -fsanitize=address,undefined -fno-omit-frame-pointer -g)
    target_link_options(akilli_rota_core PUBLIC -fsanitize=address,undefined)
endif()

add_executable(akilli_rota main.c performance_test.c)
target_link_libraries(akilli_rota PRIVATE akilli_rota_core)

if(AKILLI_ROTA_BUILD_TESTS)
    enable_testing()

    add_executable(test_suite tests/test_suite.c tests/reference_oracle.c)
    target_include_directories(test_suite PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_link_libraries(test_suite PRIVATE akilli_rota_core)
    add_test(NAME test_suite COMMAND test_suite)

    add_executable(test_csr_oracle tests/test_csr_oracle.c tests/reference_oracle.c)
    target_include_directories(test_csr_oracle PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/tests)
    target_link_libraries(test_csr_oracle PRIVATE akilli_rota_core)
    add_test(NAME test_csr_oracle COMMAND test_csr_oracle)

    add_executable(export_c_reference scripts/export_c_reference.c)
    target_link_libraries(export_c_reference PRIVATE akilli_rota_core)
endif()

if(AKILLI_ROTA_BUILD_BENCHMARKS)
    add_executable(phase6_benchmark scripts/phase6_benchmark.c)
    target_link_libraries(phase6_benchmark PRIVATE akilli_rota_core)
endif()
