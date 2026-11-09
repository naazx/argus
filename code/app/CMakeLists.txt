find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)
qt_standard_project_setup()

qt_add_executable(argus
    main.cpp
    ChartStyle.h
    ChartStyle.cpp
    DisplayText.h
    DisplayText.cpp
    LivePage.h
    LivePage.cpp
    MainWindow.h
    MainWindow.cpp
    PerformancePage.h
    PerformancePage.cpp
    QualityPage.h
    QualityPage.cpp
    RulesPage.h
    RulesPage.cpp
    TransactionTableModel.h
    TransactionTableModel.cpp
    TransactionsPage.h
    TransactionsPage.cpp
)

target_link_libraries(argus PRIVATE
    argus_core
    Qt6::Widgets
    Qt6::Charts
)
# Шлях до прикладу даних для «Відкрити приклад».
target_compile_definitions(argus PRIVATE ARGUS_SAMPLE_DIR="${PROJECT_SOURCE_DIR}/data")
target_compile_options(argus PRIVATE -Wall -Wextra -Wpedantic)
