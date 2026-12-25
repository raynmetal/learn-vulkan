function(add_resources TARGET_NAME SUBDIR)

    # The actual shader files are specified after the sub directory
    set(RESOURCE_FILES ${ARGN})
    list(LENGTH RESOURCE_FILES FILE_COUNT)

    # validate basic resource target requirements
    if(FILE_COUNT EQUAL 0)
        message(FATAL_ERROR
            "Command requires at least one resource to be specified"
        )
    endif()
    if(TARGET ${TARGET_NAME})
        mesage(FATAL_ERROR "This target already exists")
    endif()

    # ensure resource subdirectory is created
    # in the build tree
    set(RESOURCE_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/${SUBDIR}"
    )
    add_custom_command(
        OUTPUT ${RESOURCE_DIR}
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${RESOURCE_DIR}
    )

    # ensure each resource specified is covered by a resource copy
    # command
    set(RESOURCE_COPY_COMMANDS "")
    set(RESOURCE_OUTPUT_FILES "")
    set(RESOURCE_INPUT_FILES "")
    foreach(RESOURCE_FILE ${RESOURCE_FILES})
        # retrieve original resource file and its build/install equivalent
        cmake_path(ABSOLUTE_PATH RESOURCE_FILE
            BASE_DIRECTORY "${CMAKE_CURRENT_LIST_DIR}"
            NORMALIZE
            OUTPUT_VARIABLE RESOURCE_INPUT_FILE
        )
        cmake_path(GET RESOURCE_FILE FILENAME RESOURCE_FILENAME)
        message("Resource filename: ${RESOURCE_FILENAME}")
        cmake_path(ABSOLUTE_PATH RESOURCE_FILENAME
            BASE_DIRECTORY "${RESOURCE_DIR}"
            NORMALIZE
            OUTPUT_VARIABLE RESOURCE_OUTPUT_FILE
        )

        # build copy command
        list(APPEND RESOURCE_COPY_COMMANDS COMMAND)
        list(APPEND RESOURCE_COPY_COMMANDS ${CMAKE_COMMAND})
        list(APPEND RESOURCE_COPY_COMMANDS -E)
        list(APPEND RESOURCE_COPY_COMMANDS copy)
        list(APPEND RESOURCE_COPY_COMMANDS
            "${RESOURCE_INPUT_FILE}"
        )
        list(APPEND RESOURCE_COPY_COMMANDS "${RESOURCE_OUTPUT_FILE}")

        # store input/output file paths
        list(APPEND RESOURCE_OUTPUT_FILES ${RESOURCE_OUTPUT_FILE})
        list(APPEND RESOURCE_INPUT_FILES ${RESOURCE_INPUT_FILE})
    endforeach()
    message("Output files: ${RESOURCE_OUTPUT_FILES}")
    message("Input files: ${RESOURCE_INPUT_FILES}")
    message("Commands: ${RESOURCE_COPY_COMMANDS}")

    add_custom_command(
        OUTPUT ${RESOURCE_OUTPUT_FILES}
        ${RESOURCE_COPY_COMMANDS}
        DEPENDS ${RESOURCE_INPUT_FILES} ${RESOURCE_DIR}
        COMMENT "Copying resources to ${RESOURCE_DIR}"
        VERBATIM
    )

    add_custom_target(${TARGET_NAME} DEPENDS ${RESOURCE_OUTPUT_FILES})
endfunction()

