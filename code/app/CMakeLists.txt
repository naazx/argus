find_package(Qt6 REQUIRED COMPONENTS Widgets Charts)
qt_standard_project_setup()

qt_add_executable(argus
    main.cpp
    MainWindow.h
    MainWindow.cpp
)

target_link_libraries(argus PRIVATE
    argus_core
    Qt6::Widgets
    Qt6::Charts
)
target_compile_options(argus PRIVATE -Wall -Wextra -Wpedantic)
