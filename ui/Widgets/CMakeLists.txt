add_library(Widgets STATIC
)

target_link_libraries(Widgets PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Charts
)

target_include_directories(Widgets PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
