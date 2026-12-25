cmake_minimum_required(VERSION 3.20)
project(Fracturing VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(FRACTURING_BUILD_TESTS "Build unit and integration tests" ON)

add_library(fracturing_lib STATIC
    src/geometry.cpp
    src/gds_reader.cpp
    src/gds_flattener.cpp
    src/fracturer.cpp
    src/stripe_slicer.cpp
    src/mebes_writer.cpp
    src/mebes_reader.cpp
    src/pipeline.cpp
    src/batch_runner.cpp
    src/job_deck.cpp
    src/oasis_io.cpp
    src/density.cpp
    src/gui_server.cpp
)

find_package(Threads REQUIRED)
target_link_libraries(fracturing_lib PUBLIC Threads::Threads)

if(WIN32)
    target_link_libraries(fracturing_lib PUBLIC ws2_32)
endif()

target_include_directories(fracturing_lib
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)

target_compile_options(fracturing_lib PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
)

add_executable(mask_fracture src/main.cpp)
target_link_libraries(mask_fracture PRIVATE fracturing_lib)
target_compile_options(mask_fracture PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
)

add_executable(mask_viewer src/viewer_main.cpp)
target_link_libraries(mask_viewer PRIVATE fracturing_lib)
target_compile_options(mask_viewer PRIVATE
    $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
    $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
)

if(FRACTURING_BUILD_TESTS)
    enable_testing()
    add_executable(fracturing_tests tests/test_main.cpp)
    target_link_libraries(fracturing_tests PRIVATE fracturing_lib)
    target_compile_options(fracturing_tests PRIVATE
        $<$<CXX_COMPILER_ID:GNU,Clang,AppleClang>:-Wall -Wextra -Wpedantic>
        $<$<CXX_COMPILER_ID:MSVC>:/W4 /utf-8>
    )
    add_test(NAME fracturing_tests COMMAND fracturing_tests)
endif()
