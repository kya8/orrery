qt_add_qml_module(lesson_12 SHARED
    URI Lab.Methods
    SOURCES planner.hpp
)
target_include_directories(lesson_12 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lesson_12 PRIVATE Qt6::Qml)
