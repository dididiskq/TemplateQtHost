add_library(alarm STATIC
    AlarmManager.h
    AlarmItem.h
)

target_link_libraries(alarm PRIVATE
    Qt6::Core
)

target_include_directories(alarm PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
