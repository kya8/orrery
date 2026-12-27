qt_add_executable(lesson_01 main.cpp)
target_link_libraries(lesson_01 PRIVATE Qt6::Core)

qt_add_resources(lesson_01 station_data
    PREFIX "/station"
    FILES call-sign.txt
)
