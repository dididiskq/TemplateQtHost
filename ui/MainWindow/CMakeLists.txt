add_library(MainWindow STATIC
    MainWindow.h
    MainWindow.cpp
    MainWindow.ui
)

target_link_libraries(MainWindow PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    logger
    config
    core
)

target_include_directories(MainWindow PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
