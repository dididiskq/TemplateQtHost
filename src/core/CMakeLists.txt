add_library(core STATIC
    Singleton.h
    ThreadManager/ThreadManager.h
    ThreadManager/ThreadManager.cpp
    ThreadManager/WorkerThread.h
    ThreadManager/WorkerThread.cpp
    EventBus/EventBus.h
    EventBus/EventBus.cpp
)

target_link_libraries(core PRIVATE
    Qt6::Core
)

target_include_directories(core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
