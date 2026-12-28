# The launcher can prepare a lesson before there's a configured build.
# A dev configure also prepares every lesson for CMake and IDE users.
get_filename_component(workshop_root "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
if(WORKSHOP_SOLUTIONS)
    set(lesson_root "${CMAKE_BINARY_DIR}/answers")
else()
    set(lesson_root "${workshop_root}/local/exercises")
endif()

function(stage_lesson name overwrite)
    set(source "${workshop_root}/exercises/${name}")
    set(destination "${lesson_root}/${name}")
    # Script mode doesn't have a build system to watch for new files.
    if(NOT CMAKE_SCRIPT_MODE_FILE)
        set(watch CONFIGURE_DEPENDS)
    endif()
    file(GLOB files ${watch} RELATIVE "${source}"
        "${source}/*.txt" "${source}/*.hpp" "${source}/*.cpp" "${source}/*.qml")
    foreach(file IN LISTS files)
        if(NOT overwrite AND EXISTS "${destination}/${file}")
            continue()
        endif()
        if(WORKSHOP_SOLUTIONS AND EXISTS "${source}/solution/${file}")
            set(input "${source}/solution/${file}")
        else()
            set(input "${source}/${file}")
        endif()
        configure_file("${input}" "${destination}/${file}" COPYONLY)
    endforeach()
endfunction()

if(CMAKE_SCRIPT_MODE_FILE)
    stage_lesson("${LESSON}" "${RESET_LESSON}")
    return()
endif()

function(add_lesson name)
    string(SUBSTRING "${name}" 0 2 id)
    set(target "lesson_${id}")
    set(checks "${name}")
    stage_lesson("${name}" "${WORKSHOP_SOLUTIONS}")
    set(dir "${lesson_root}/${name}")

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
    if(WIN32)
        set_tests_properties(${checks} PROPERTIES ENVIRONMENT_MODIFICATION
            "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
    endif()
endfunction()
