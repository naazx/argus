add_library(argus_core
    src/version.cpp
)

target_include_directories(argus_core PUBLIC include)
target_compile_definitions(argus_core PRIVATE ARGUS_VERSION="${PROJECT_VERSION}")
target_compile_options(argus_core PRIVATE -Wall -Wextra -Wpedantic)
