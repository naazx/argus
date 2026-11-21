cmake_minimum_required(VERSION 3.21)

project(Argus VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# for editor code completion
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# without Qt only the core and the tests are built (CI)
option(ARGUS_BUILD_APP "Build the Qt app" ON)
option(ARGUS_BUILD_TESTS "Build the tests" ON)

add_subdirectory(core)   # logic, no Qt
add_subdirectory(tools)  # command-line tools, no Qt

if(ARGUS_BUILD_APP)
    add_subdirectory(app)    # Qt UI
endif()

if(ARGUS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
