cmake_minimum_required(VERSION 3.27)
project(Lab3 LANGUAGES CXX)

add_library(lab3_core
    src/algorithms/DisjointSet.cpp
    src/app/NetworkData.cpp
    src/app/NetworkGenerator.cpp
    src/app/NetworkPlanner.cpp
    benchmarks/Benchmark.cpp
)
target_compile_features(lab3_core PUBLIC cxx_std_17)
target_include_directories(lab3_core PUBLIC include benchmarks)

option(LAB3_BUILD_GUI "Build the wxWidgets application" ON)
if(LAB3_BUILD_GUI)
    find_package(wxWidgets REQUIRED COMPONENTS core base)
    find_package(Threads REQUIRED)
    find_program(LAB3_PYTHON_EXECUTABLE NAMES python3 python
        HINTS "${CMAKE_CURRENT_SOURCE_DIR}/.venv/bin"
              "${CMAKE_CURRENT_SOURCE_DIR}/.venv/Scripts"
              /opt/homebrew/bin /usr/local/bin)
    if(NOT LAB3_PYTHON_EXECUTABLE)
        set(LAB3_PYTHON_EXECUTABLE python3)
    endif()
    add_executable(lab3 MACOSX_BUNDLE
        src/main.cpp
        src/ui/MainFrame.cpp
        src/ui/GraphPanel.cpp
        src/ui/BenchmarkPage.cpp
    )
    target_link_libraries(lab3 PRIVATE lab3_core wxWidgets::wxWidgets Threads::Threads)
    target_compile_definitions(lab3 PRIVATE
        LAB3_BENCHMARK_DIR="${CMAKE_CURRENT_SOURCE_DIR}/benchmarks"
        LAB3_PYTHON_EXECUTABLE="${LAB3_PYTHON_EXECUTABLE}")
endif()

include(CTest)
if(BUILD_TESTING)
    find_package(GTest 1.17 CONFIG QUIET)
    if(NOT TARGET GTest::gtest_main)
        include(FetchContent)
        set(BUILD_GMOCK OFF CACHE BOOL "Build GoogleMock")
        set(INSTALL_GTEST OFF CACHE BOOL "Install GoogleTest")
        if(MSVC)
            set(gtest_force_shared_crt ON CACHE BOOL "Use the shared MSVC runtime")
        endif()
        FetchContent_Declare(
            googletest
            URL https://github.com/google/googletest/archive/refs/tags/v1.17.0.tar.gz
            URL_HASH SHA256=65fab701d9829d38cb77c14acdc431d2108bfdbf8979e40eb8ae567edf10b27c
            SYSTEM
        )
        FetchContent_MakeAvailable(googletest)
    endif()

    add_executable(lab3_tests
        tests/GraphTests.cpp
        tests/GraphAlgorithmTests.cpp
        tests/NetworkTests.cpp
        tests/BenchmarkTests.cpp
    )
    target_link_libraries(lab3_tests PRIVATE lab3_core GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(lab3_tests DISCOVERY_MODE PRE_TEST)
endif()
