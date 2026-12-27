# Reference builds use the same checks with each solution layered over
# the read-only scaffolding. Never copy into the student's working tree.
function(stage_solution name)
    set(source "${PROJECT_SOURCE_DIR}/exercises/${name}")
    file(GLOB files CONFIGURE_DEPENDS RELATIVE "${source}"
        "${source}/*.txt" "${source}/*.hpp" "${source}/*.cpp" "${source}/*.qml")
    foreach(file IN LISTS files)
        if(EXISTS "${source}/solution/${file}")
            set(input "${source}/solution/${file}")
        else()
            set(input "${source}/${file}")
        endif()
        configure_file("${input}" "${CMAKE_BINARY_DIR}/answers/${name}/${file}" COPYONLY)
    endforeach()
endfunction()

function(add_lesson name)
    string(SUBSTRING "${name}" 0 2 id)
    set(target "lesson_${id}")
    set(checks "${name}")
    set(dir "${PROJECT_SOURCE_DIR}/exercises/${name}")
    if(WORKSHOP_SOLUTIONS)
        stage_solution("${name}")
        set(dir "${CMAKE_BINARY_DIR}/answers/${name}")
    endif()

    if(EXISTS "${dir}/CMakeLists.txt")
        add_subdirectory("${dir}" "lessons/${name}")
    endif()

    if(id LESS 4)
        add_custom_target(prepare_${id} DEPENDS ${target})
        add_custom_target(run_${id} COMMAND ${target} USES_TERMINAL)
        if(id EQUAL 3)
            add_test(NAME ${name} COMMAND Qt6::qmllint -W 0 "${dir}/Main.qml")
            add_test(NAME ${name}-launch COMMAND ${target} --check)
            list(APPEND checks "${name}-launch")
        else()
            add_test(NAME ${name} COMMAND ${target})
        endif()
    else()
        set(dependencies preview quick_checks)
        if(TARGET ${target}plugin)
            list(APPEND dependencies ${target}plugin)
        endif()
        add_custom_target(prepare_${id} DEPENDS ${dependencies})
        add_custom_target(run_${id}
            COMMAND preview "${dir}/Main.qml" "${QT_QML_OUTPUT_DIRECTORY}"
            DEPENDS prepare_${id} USES_TERMINAL)
        add_test(NAME ${name} COMMAND quick_checks -silent
            -import "${QT_QML_OUTPUT_DIRECTORY}" -input "${dir}/tst_lesson.qml")
    endif()

    if(id GREATER_EQUAL 3)
        file(GLOB views CONFIGURE_DEPENDS "${dir}/*.qml")
        list(FILTER views EXCLUDE REGEX "/tst_")
        add_custom_target(lint_${id}
            COMMAND Qt6::qmllint -W 0 -I "${QT_QML_OUTPUT_DIRECTORY}" ${views}
            DEPENDS prepare_${id} USES_TERMINAL VERBATIM)
    endif()
    set_tests_properties(${checks} PROPERTIES TIMEOUT 15 ENVIRONMENT
        "QT_QPA_PLATFORM=offscreen;QT_QUICK_BACKEND=software;QML_DISABLE_DISK_CACHE=1;QT_LOGGING_RULES=qt.qpa.fonts.warning=false")
endfunction()
