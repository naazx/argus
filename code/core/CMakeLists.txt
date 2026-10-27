add_library(argus_core
    src/account.cpp
    src/csv_reader.cpp
    src/dataset_loader.cpp
    src/datetime.cpp
    src/errors.cpp
    src/money.cpp
    src/transaction.cpp
    src/transaction_set.cpp
    src/version.cpp
)

target_include_directories(argus_core PUBLIC include)
target_compile_definitions(argus_core PRIVATE ARGUS_VERSION="${PROJECT_VERSION}")
target_compile_options(argus_core PRIVATE -Wall -Wextra -Wpedantic)
