function(add_slang_shaders TARGET_NAME)
    # the actual shader files are specified after the target name
    set(SHADER_SOURCE_FILES ${ARGN})

    # Validate that source files argument is present
    list(LENGTH SHADER_SOURCE_FILES FILE_COUNT)
    if(FILE_COUNT EQUAL 0)
        message(FATAL_ERROR
            "Cannot create a shaders target without any source files"
        )
    endif()

    # Check whether this is a valid target to add a dependency to
    if(NOT TARGET ${TARGET_NAME})
        message(FATAL_ERROR "This target does not exist.")
    endif()

    # Ensure that the slang package has been included
    if(NOT DEFINED SLANGC_EXECUTABLE)
        message(FATAL_ERROR
            "Ensure that the slang project is installed and has been found"
        )
    endif()
    message("${SLANGC_EXECUTABLE} is present")

    set(SHADER_COMMANDS)
    set(SHADER_PRODUCTS)

    foreach(SHADER_SOURCE IN LISTS SHADER_SOURCE_FILES)
        cmake_path(ABSOLUTE_PATH SHADER_SOURCE NORMALIZE)
        cmake_path(GET SHADER_SOURCE FILENAME SHADER_NAME)
        set(SHADER_PRODUCT_NAME
            "${CMAKE_CURRENT_BINARY_DIR}/${SHADER_NAME}.spv"
        )

        # Build the shader compilation command
        list(APPEND SHADER_COMMANDS COMMAND)
        list(APPEND SHADER_COMMANDS "${SLANGC_EXECUTABLE}")
        list(APPEND SHADER_COMMANDS "${SHADER_SOURCE}")
        list(APPEND SHADER_COMMANDS -target spirv)
        list(APPEND SHADER_COMMANDS -profile spirv_1_4)
        list(APPEND SHADER_COMMANDS -emit-spirv-directly)
        list(APPEND SHADER_COMMANDS -fvk-use-entrypoint-name)
        list(APPEND SHADER_COMMANDS -entry vertMain)
        list(APPEND SHADER_COMMANDS -entry fragMain)
        list(APPEND SHADER_COMMANDS -o "${SHADER_PRODUCT_NAME}")
        list(APPEND SHADER_PRODUCTS "${SHADER_PRODUCT_NAME}")
    endforeach()

    add_custom_target(${TARGET_NAME}-shaders ALL
        ${SHADER_COMMANDS}
        DEPENDS ${SHADER_SOURCE_FILES}
        BYPRODUCTS ${SHADER_PRODUCTS}
        COMMENT "Compiling Shaders [${TARGET_NAME}]"
        VERBATIM
    )

endfunction()

