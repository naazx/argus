find_package(Qt6 REQUIRED COMPONENTS Widgets Charts Svg Concurrent LinguistTools)
qt_standard_project_setup()

qt_add_library(argus_ui STATIC
    AlertCard.h
    AlertCard.cpp
    ChartStyle.h
    ChartStyle.cpp
    CompareDialog.h
    CompareDialog.cpp
    DisplayText.h
    DisplayText.cpp
    GraphPage.h
    GraphPage.cpp
    Icons.h
    Icons.cpp
    KpiCard.h
    KpiCard.cpp
    Language.h
    Language.cpp
    LivePage.h
    LivePage.cpp
    MainWindow.h
    MainWindow.cpp
    PerformancePage.h
    PerformancePage.cpp
    QualityPage.h
    QualityPage.cpp
    RuleBuilder.h
    RuleBuilder.cpp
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
    TransferGraphView.h
    TransferGraphView.cpp
)

target_include_directories(argus_ui PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(argus_ui PUBLIC
    argus_core
    Qt6::Widgets
    Qt6::Charts
    Qt6::Svg
    Qt6::Concurrent
)

# icons built into the app
qt_add_resources(argus_ui "icons"
    PREFIX "/icons"
    BASE resources
    FILES resources/check.svg resources/chevron-up.svg resources/chevron-down.svg
)
# sample data built into the app
qt_add_resources(argus_ui "sample"
    PREFIX "/sample"
    BASE ../data
    FILES ../data/accounts.csv ../data/transactions.csv
)

# English is the source language; the Ukrainian translation is built into the app
qt_add_translations(TARGETS argus_ui
    TS_FILES translations/argus_uk.ts
    RESOURCE_PREFIX "/i18n"
)

target_compile_options(argus_ui PRIVATE ${ARGUS_WARNINGS})

# app icon: icon/argus.svg is the source, Argus.icns is built from it with iconutil
set(ARGUS_ICON ${CMAKE_CURRENT_SOURCE_DIR}/icon/Argus.icns)
set_source_files_properties(${ARGUS_ICON} PROPERTIES MACOSX_PACKAGE_LOCATION Resources)
qt_add_executable(argus main.cpp)
if(APPLE)
    target_sources(argus PRIVATE ${ARGUS_ICON})
elseif(WIN32)
    target_sources(argus PRIVATE icon/argus.rc)
endif()
target_link_libraries(argus PRIVATE argus_ui)
target_compile_options(argus PRIVATE ${ARGUS_WARNINGS})

set_target_properties(argus PROPERTIES
    OUTPUT_NAME "Argus"
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_BUNDLE_NAME "Argus"
    MACOSX_BUNDLE_ICON_FILE "Argus.icns"
    MACOSX_BUNDLE_GUI_IDENTIFIER "io.github.naazx.argus"
    MACOSX_BUNDLE_BUNDLE_VERSION "${PROJECT_VERSION}"
    MACOSX_BUNDLE_SHORT_VERSION_STRING "${PROJECT_VERSION}"
)

# renders every tab to PNG for the README: argus_screenshots <folder> [en|uk]
qt_add_executable(argus_screenshots screenshots.cpp)
target_link_libraries(argus_screenshots PRIVATE argus_ui)
set_target_properties(argus_screenshots PROPERTIES MACOSX_BUNDLE FALSE WIN32_EXECUTABLE FALSE)
target_compile_options(argus_screenshots PRIVATE ${ARGUS_WARNINGS})
