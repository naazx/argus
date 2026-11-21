cmake_minimum_required(VERSION 3.21)

project(Argus VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# для автодоповнення в редакторі
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# без Qt збираються лише логіка й тести (CI)
option(ARGUS_BUILD_APP "Збирати Qt-застосунок" ON)
option(ARGUS_BUILD_TESTS "Збирати тести" ON)

add_subdirectory(core)   # логіка, без Qt
add_subdirectory(tools)  # консольні утиліти, без Qt

if(ARGUS_BUILD_APP)
    add_subdirectory(app)    # Qt-інтерфейс
endif()

if(ARGUS_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
