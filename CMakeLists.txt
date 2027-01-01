cmake_minimum_required(VERSION 3.23)

project(learn-vulkan VERSION 0.4)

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
add_resources(cardboard-box-model
    # resource files base dir
    resources/models/cardboard_box
    # model
    resources/models/cardboard_box/cardboard_box.obj
    resources/models/cardboard_box/cardboard_box.mtl
    resources/models/cardboard_box/defaultMat_baseColor.png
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
    cardboard-box-model
)

set(CPACK_RESOURCE_FILE_README ${CMAKE_CURRENT_SOURCE_DIR}/README.md)

