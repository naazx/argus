add_library(argus_core
    src/account.cpp
    src/account_takeover_scenario.cpp
    src/analyzer.cpp
    src/card_testing_scenario.cpp
    src/composite_rule.cpp
    src/cycle_laundering_scenario.cpp
    src/cycle_rule.cpp
    src/csv_reader.cpp
    src/dataset_loader.cpp
    src/dataset_writer.cpp
    src/data_generator.cpp
    src/datetime.cpp
    src/default_generator.cpp
    src/deviation_rule.cpp
    src/errors.cpp
    src/finding.cpp
    src/evaluator.cpp
    src/fraud_scenario.cpp
    src/frequency_benchmark.cpp
    src/frequency_rule.cpp
    src/generator_context.cpp
    src/json_parser.cpp
    src/json_value.cpp
    src/labels.cpp
    src/money.cpp
    src/money_mule_scenario.cpp
    src/naive_frequency_rule.cpp
    src/report.cpp
    src/report_writer.cpp
    src/rule.cpp
    src/rule_factory.cpp
    src/rule_set_comparison.cpp
    src/rule_settings_file.cpp
    src/threshold_rule.cpp
    src/transaction.cpp
    src/transaction_set.cpp
    src/transfer_graph.cpp
    src/version.cpp
)

target_include_directories(argus_core PUBLIC include)
target_compile_definitions(argus_core PRIVATE ARGUS_VERSION="${PROJECT_VERSION}")
target_compile_options(argus_core PRIVATE ${ARGUS_WARNINGS})
