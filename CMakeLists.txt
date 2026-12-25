cmake_minimum_required(VERSION 3.20)
project(Fracturing VERSION 1.2.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Statically link MSVC C/C++ runtime (/MT) on Windows so binaries run with zero external DLLs
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

option(FRACTURING_BUILD_TESTS "Build unit and integration tests" ON)
option(FRACTURING_STATIC_STDLIB "Statically link libstdc++ and libgcc on GNU/Linux for RHEL 8+ portability" ON)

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
    src/gds_writer.cpp
    src/boolean_ops.cpp
    src/density.cpp
    src/pg_project.cpp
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

if(WIN32)
    target_sources(mask_fracture PRIVATE resources/mask_fracture.rc)
    target_sources(mask_viewer PRIVATE resources/mask_viewer.rc)
endif()

if(FRACTURING_STATIC_STDLIB AND UNIX AND NOT APPLE AND CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    target_link_options(mask_fracture PRIVATE -static-libstdc++ -static-libgcc)
    target_link_options(mask_viewer PRIVATE -static-libstdc++ -static-libgcc)
endif()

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
