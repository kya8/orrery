qt_add_qml_module(lesson_13 SHARED
    URI Lab.Connections
    SOURCES shutter.hpp
)
target_include_directories(lesson_13 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lesson_13 PRIVATE Qt6::Qml)
