qt_add_qml_module(lesson_14 SHARED
    URI Lab.Model
    SOURCES target_model.hpp target_model.cpp
)
target_include_directories(lesson_14 PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(lesson_14 PRIVATE Qt6::Qml)
