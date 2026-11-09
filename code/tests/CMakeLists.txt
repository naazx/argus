include(FetchContent)

# doctest — бібліотека тестів з одного заголовка. Його власний CMakeLists не потрібен,
# тому SOURCE_SUBDIR вказує на неіснуючу папку: CMake лише завантажить файли.
FetchContent_Declare(doctest
    URL https://github.com/doctest/doctest/archive/refs/tags/v2.4.12.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    SOURCE_SUBDIR do-not-add
)
FetchContent_MakeAvailable(doctest)

add_executable(argus_tests
    main.cpp
    test_analyzer.cpp
    test_composite_rule.cpp
    test_csv_reader.cpp
    test_cycle_rule.cpp
    test_dataset_loader.cpp
    test_dataset_writer.cpp
    test_datetime.cpp
    test_evaluator.cpp
    test_files.cpp
    test_frequency_benchmark.cpp
    test_generator.cpp
    test_json.cpp
    test_labels.cpp
    test_money.cpp
    test_rules.cpp
    test_scenarios.cpp
    test_transaction.cpp
    test_transaction_set.cpp
)

target_include_directories(argus_tests PRIVATE ${doctest_SOURCE_DIR})
target_compile_definitions(argus_tests PRIVATE ARGUS_DATA_DIR="${PROJECT_SOURCE_DIR}/data")
target_link_libraries(argus_tests PRIVATE argus_core)
target_compile_options(argus_tests PRIVATE -Wall -Wextra)

add_test(NAME argus_tests COMMAND argus_tests)
