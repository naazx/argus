cmake_minimum_required(VERSION 3.21)

project(Argus VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# compile_commands.json потрібен редактору для автодоповнення
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Без Qt можна зібрати логіку й тести, наприклад на CI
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
