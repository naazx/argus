cmake_minimum_required(VERSION 3.21)

project(Argus VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
# compile_commands.json потрібен редактору для автодоповнення
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_subdirectory(core)   # логіка, без Qt
add_subdirectory(app)    # Qt-інтерфейс
