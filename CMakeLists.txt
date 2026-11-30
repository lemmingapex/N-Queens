cmake_minimum_required(VERSION 3.16)

project(NQueens
    DESCRIPTION "N-Queens solvers: backtracking, genetic algorithm, min-conflicts, direct construction"
    LANGUAGES CXX)

option(NQUEENS_BUILD_TESTS "Build the unit and command-line tests" ON)
option(NQUEENS_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)
option(NQUEENS_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)

# Default to an optimized build for single-config generators (Make, Ninja).
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# For clangd and other editor tooling.
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Plain -std=c++17, not gnu++17. This has to be the global default: setting
# CXX_EXTENSIONS on an INTERFACE target does not reach the targets linking it.
set(CMAKE_CXX_EXTENSIONS OFF)

# --- Shared compile settings -------------------------------------------------

add_library(nqueens_options INTERFACE)
target_compile_features(nqueens_options INTERFACE cxx_std_17)

if(MSVC)
    target_compile_options(nqueens_options INTERFACE /W4 /permissive-)
    if(NQUEENS_WARNINGS_AS_ERRORS)
        target_compile_options(nqueens_options INTERFACE /WX)
    endif()
else()
    target_compile_options(nqueens_options INTERFACE -Wall -Wextra -Wpedantic)
    if(NQUEENS_WARNINGS_AS_ERRORS)
        target_compile_options(nqueens_options INTERFACE -Werror)
    endif()
endif()

if(NQUEENS_SANITIZE)
    if(MSVC)
        message(FATAL_ERROR "NQUEENS_SANITIZE is only supported with GCC and Clang")
    endif()
    set(_sanitize_flags -fsanitize=address,undefined -fno-omit-frame-pointer
                        -fno-sanitize-recover=all)
    target_compile_options(nqueens_options INTERFACE ${_sanitize_flags})
    target_link_options(nqueens_options INTERFACE ${_sanitize_flags})
endif()

# --- Library -----------------------------------------------------------------

add_library(nqueens_lib STATIC
    src/board.cpp
    src/backtrack.cpp
    src/genetic.cpp
    src/min_conflicts.cpp
    src/construct.cpp
    src/cli.cpp)
target_include_directories(nqueens_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_link_libraries(nqueens_lib PUBLIC nqueens_options)

# --- Program -----------------------------------------------------------------

add_executable(nqueens apps/nqueens.cpp)
target_link_libraries(nqueens PRIVATE nqueens_lib)

include(GNUInstallDirs)
install(TARGETS nqueens RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})

# --- Tests -------------------------------------------------------------------

if(NQUEENS_BUILD_TESTS)
    enable_testing()

    # Not "run_tests": Visual Studio and Xcode reserve RUN_TESTS for the
    # built-in target that runs ctest, and Windows file names ignore case.
    add_executable(nqueens_tests tests/tests.cpp)
    target_link_libraries(nqueens_tests PRIVATE nqueens_lib)
    add_test(NAME unit COMMAND nqueens_tests)

    # The CLI tests are a bash script. On Windows, `bash` may resolve to WSL,
    # which can't run the native .exe files, so they only run elsewhere.
    if(NOT WIN32)
        find_program(BASH_PROGRAM bash)
        if(BASH_PROGRAM)
            add_test(NAME cli
                COMMAND ${BASH_PROGRAM} ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_test.sh
                        $<TARGET_FILE_DIR:nqueens>)
        endif()
    endif()
endif()
