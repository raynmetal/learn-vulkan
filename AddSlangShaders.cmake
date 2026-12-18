function(add_slang_shaders TARGET_NAME SUBDIR)
    # The actual shader files are specified after the subdirectory
    set(SHADER_SOURCE_FILES ${ARGN})

    # Validate that source files argument is present
    list(LENGTH SHADER_SOURCE_FILES FILE_COUNT)
    if(FILE_COUNT EQUAL 0)
        message(FATAL_ERROR
            "Cannot create a shaders target without any source files"
        )
    endif()

    # Check whether this is a target that already exists
    if(TARGET ${TARGET_NAME})
        message(FATAL_ERROR "This target already exists")
    endif()

    # Ensure that the slang package has been included
    if(NOT DEFINED SLANGC_EXECUTABLE)
        message(FATAL_ERROR
            "Ensure that the slang project is installed and has been found"
        )
    endif()
    message("${SLANGC_EXECUTABLE} is present")

    set(SHADER_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/${SUBDIR}"
    )
    set(SHADER_PRODUCT_FILE
        "${SHADER_DIR}/${TARGET_NAME}.spv"
    )

    list(APPEND SHADER_COMMAND "${SLANGC_EXECUTABLE}")
    list(APPEND SHADER_COMMAND
        $<PATH:ABSOLUTE_PATH,${SHADER_SOURCE_FILES},${CMAKE_CURRENT_LIST_DIR}>
    )
    list(APPEND SHADER_COMMAND -target spirv)
    list(APPEND SHADER_COMMAND -profile spirv_1_4)
    list(APPEND SHADER_COMMAND -emit-spirv-directly)
    list(APPEND SHADER_COMMAND -fvk-use-entrypoint-name)
    list(APPEND SHADER_COMMAND -entry vertMain)
    list(APPEND SHADER_COMMAND -entry fragMain)
    list(APPEND SHADER_COMMAND -o "${SHADER_PRODUCT_FILE}")

    add_custom_command(
        OUTPUT ${SHADER_DIR}
        COMMAND ${CMAKE_COMMAND} -E make_directory
            ${SHADER_DIR}
    )
    add_custom_command(
        OUTPUT ${SHADER_PRODUCT_FILE}
        COMMAND ${SHADER_COMMAND}
        DEPENDS ${SHADER_SOURCE_FILES} ${SHADER_DIR}
        COMMENT "Compiling Shaders [${TARGET_NAME}]"
        VERBATIM
    )
    add_custom_target(${TARGET_NAME} DEPENDS ${SHADER_PRODUCT_FILE})

endfunction()

