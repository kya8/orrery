qt_add_qml_module(lesson_15 SHARED
    URI Lab.Capstone
    SOURCES capture_queue.hpp capture_queue.cpp
)
target_include_directories(lesson_15 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lesson_15 PRIVATE Qt6::Qml)
