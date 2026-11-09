# Генератор даних зі сценаріями шахрайства; лише ядро, без Qt.
add_executable(argus_fraudgen fraudgen/main.cpp)
target_link_libraries(argus_fraudgen PRIVATE argus_core)
target_compile_options(argus_fraudgen PRIVATE -Wall -Wextra -Wpedantic)
