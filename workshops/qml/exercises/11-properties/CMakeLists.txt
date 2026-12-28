qt_add_qml_module(lesson_11 SHARED
    URI Lab.Properties
    SOURCES exposure.hpp
)
target_include_directories(lesson_11 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lesson_11 PRIVATE Qt6::Qml)
