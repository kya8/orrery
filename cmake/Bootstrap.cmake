cmake_minimum_required(VERSION 3.25)

# Keep build chatter out of piped lesson text. Show diagnostics on failure.
function(bootstrap)
    execute_process(COMMAND "${CMAKE_COMMAND}" ${ARGV}
        RESULT_VARIABLE status OUTPUT_VARIABLE log ERROR_VARIABLE log)
    if(NOT status EQUAL 0)
        message(FATAL_ERROR "${log}")
    endif()
endfunction()

if(NOT EXISTS "build/tui/build.ninja")
    message("Building the workshop launcher...")
    bootstrap(--preset tui)
endif()
bootstrap(--build --preset tui --target workshop)
