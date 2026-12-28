qt_add_executable(lesson_03 main.cpp)
qt_add_qml_module(lesson_03
    URI Lab.Console
    QML_FILES Main.qml
)
target_link_libraries(lesson_03 PRIVATE Qt6::Quick)
