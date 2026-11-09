find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Svg)
qt_standard_project_setup()

qt_add_executable(argus
    main.cpp
    AlertCard.h
    AlertCard.cpp
    ChartStyle.h
    ChartStyle.cpp
    DisplayText.h
    DisplayText.cpp
    Icons.h
    Icons.cpp
    KpiCard.h
    KpiCard.cpp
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
    Theme.h
    Theme.cpp
    Themeable.h
    TransactionFilterModel.h
    TransactionFilterModel.cpp
    TransactionTableModel.h
    TransactionTableModel.cpp
    TransactionsPage.h
    TransactionsPage.cpp
)

target_link_libraries(argus PRIVATE
    argus_core
    Qt6::Widgets
    Qt6::Charts
    Qt6::Svg
)

# Ресурси, вбудовані в програму: доступні в коді як «:/icons/check.svg» тощо (картинки для таблиці стилів).
qt_add_resources(argus "icons"
    PREFIX "/icons"
    BASE resources
    FILES resources/check.svg resources/chevron-up.svg resources/chevron-down.svg
)
# Шлях до прикладу даних для «Відкрити приклад».
target_compile_definitions(argus PRIVATE ARGUS_SAMPLE_DIR="${PROJECT_SOURCE_DIR}/data")
target_compile_options(argus PRIVATE -Wall -Wextra -Wpedantic)
