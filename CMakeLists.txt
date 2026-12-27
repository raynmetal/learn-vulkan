cmake_minimum_required(VERSION 3.23)

project(learn-vulkan VERSION 0.3)

add_executable(vulkan-demo WIN32)

target_sources(
    vulkan-demo

    # Ur application sources
    PRIVATE
        src/vulkan_demo_app.cpp
        src/main.cpp

    PRIVATE
    FILE_SET HEADERS
    BASE_DIRS include
    FILES
        include/vulkan_demo_app.hpp
        include/vertex.hpp
        include/model_view_projection.hpp
)

find_package(SDL3 REQUIRED CONFIG REQUIRED COMPONENTS SDL3)
find_package(SDL3_image REQUIRED)
find_package(glm 1.0 REQUIRED)
find_package(Vulkan)
find_package(assimp 6.0 REQUIRED)
find_package(slang REQUIRED)

include(AddSlangShaders.cmake)
add_slang_shaders(vulkan-demo-shader
    resources/shaders
    resources/shaders/vulkan-demo.slang
)

include(CopyResources.cmake)
add_resources(vulkan-demo-textures
    resources/textures # base dir
    resources/textures/statue.jpg # resource
)
add_resources(the-mill-textures
    # target base dir
    resources/models/the_mill/textures

    # textures
    resources/models/the_mill/textures/Material_101_baseColor.png
    resources/models/the_mill/textures/Material_102_baseColor.png
    resources/models/the_mill/textures/Material_103_baseColor.png
    resources/models/the_mill/textures/Material_106_baseColor.png
    resources/models/the_mill/textures/Material_109_baseColor.png
    resources/models/the_mill/textures/Material_152_baseColor.png
    resources/models/the_mill/textures/Material_155_baseColor.png
    resources/models/the_mill/textures/Material_158_baseColor.png
    resources/models/the_mill/textures/Material_166_baseColor.png
    resources/models/the_mill/textures/Material_1_baseColor.png
    resources/models/the_mill/textures/Material_25_baseColor.png
    resources/models/the_mill/textures/Material_26_baseColor.png
    resources/models/the_mill/textures/Material_27_baseColor.png
    resources/models/the_mill/textures/Material_28_baseColor.png
    resources/models/the_mill/textures/Material_29_baseColor.png
    resources/models/the_mill/textures/Material_2_baseColor.png
    resources/models/the_mill/textures/Material_30_baseColor.png
    resources/models/the_mill/textures/Material_31_baseColor.png
    resources/models/the_mill/textures/Material_32_baseColor.png
    resources/models/the_mill/textures/Material_33_baseColor.png
    resources/models/the_mill/textures/Material_58_baseColor.png
    resources/models/the_mill/textures/Material_59_baseColor.png
    resources/models/the_mill/textures/Material_81_baseColor.png
)
add_resources(the-mill-model
    resources/models/the_mill
    # model and license
    resources/models/the_mill/scene.bin
    resources/models/the_mill/scene.gltf
    resources/models/the_mill/license.txt
)

target_link_libraries(vulkan-demo PRIVATE
    Vulkan::Vulkan
    SDL3::SDL3
    glm::glm
    SDL3_image::SDL3_image
    assimp::assimp
)
add_dependencies(vulkan-demo
    vulkan-demo-shader
    vulkan-demo-textures
    the-mill-model
    the-mill-textures
)

set(CPACK_RESOURCE_FILE_README ${CMAKE_CURRENT_SOURCE_DIR}/README.md)

