#ifndef MYVERTEX_HPP
#define MYVERTEX_HPP

#include <array>

#include <vulkan/vulkan_raii.hpp>

#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>

/**
 * @brief Data representing a single 2D colored vertex.
 *
 * Explicit `alignas` specifiers help avoid mismatch between GPU-side and CPU-side
 * versions of the same structure.
 *
 */
struct Vertex {
    /**
     * @brief The position of the vertex.
     *
     */
    alignas(16) glm::vec3 mPosition {};

    /**
     * @brief The color of the vertex.
     *
     */
    alignas(16) glm::vec3 mColor {};

    /**
     * @brief The normalized point at which to sample associated textures.
     *
     */
    alignas(8) glm::vec2 mTexCoord {};

    /**
     * @brief Returns a description of the array(s) on which vertex data will be
     * bound, as well as the size of each entry in each array.
     *
     */
    static constexpr vk::VertexInputBindingDescription GetBindingDescription() {
        vk::VertexInputBindingDescription description {};

        description.binding = 0;
        description.stride = sizeof(Vertex);
        description.inputRate = vk::VertexInputRate::eVertex;

        return description;
    };

    /**
     * @brief Describes the layout of each attribute making up a single vertex.
     *
     */
    static constexpr std::array<vk::VertexInputAttributeDescription, 3> GetAttributeDescriptions() {
        vk::VertexInputAttributeDescription position {};
        // index of the corresponding variable in vertex shader
        position.location = 0;
        // the array in which this attribute is available
        position.binding = 0;
        // the format of the data.  Here we have 2 signed floats
        position.format = vk::Format::eR32G32B32Sfloat;
        // relative to the start address of a vertex's data in an array, the
        // offset of this attribute in bytes
        position.offset = offsetof(Vertex, mPosition);

        vk::VertexInputAttributeDescription color {};
        color.location = 1;
        color.binding = 0;
        color.format = vk::Format::eR32G32B32Sfloat;
        color.offset = offsetof(Vertex, mColor);

        vk::VertexInputAttributeDescription texCoord {};
        texCoord.location = 2;
        texCoord.binding = 0;
        texCoord.format = vk::Format::eR32G32Sfloat;
        texCoord.offset = offsetof(Vertex, mTexCoord);

        return { position, color, texCoord };
    }
};

/**
 * @brief 3 vertices representing a single triangle in clockwise winding.
 *
 */
constexpr std::array<Vertex, 3> kVerticesTriangle {{
    { // top
        .mPosition { 0.f, -.5f, 0.f },
        .mColor { 1.f, 0.f, 0.f },
        .mTexCoord { .5f, 1.f },
    },
    { // bottom-right
        .mPosition { .5f, .5f, 0.f },
        .mColor { 0.f, 1.f, 0.f },
        .mTexCoord { 0.f, 0.f },
    },
    { // bottom-left
        .mPosition { -.5f, .5f, 0.f },
        .mColor { 0.f, 0.f, 1.f },
        .mTexCoord { 1.f, 0.f },
    },
}};

/**
 * @brief 4 vertices representing the corners of a rectangle
 *
 */
constexpr std::array<Vertex, 8> kVerticesRectangle {{
    { // top-left
        .mPosition { -.5f, -.5f, 0.f },
        .mColor { 1.f, 0.f, 0.f },
        .mTexCoord { 1.f, 1.f },
    },
    { // top-right
        .mPosition { .5f, -.5f, 0.f },
        .mColor { 0.f, 1.f, 0.f },
        .mTexCoord { 0.f, 1.f }
    },
    { // bottom-right
        .mPosition { .5f, .5f, 0.f },
        .mColor { 0.f, 0.f, 1.f },
        .mTexCoord { 0.f, 0.f },
    },
    { // bottom-left
        .mPosition { -.5f, .5f, 0.f },
        .mColor { 1.f, 1.f, 1.f },
        .mTexCoord { 1.f, 0.f },
    },

    // TEMP
    { // top-left
        .mPosition { -.5f, -.5f, .5f },
        .mColor { 1.f, 0.f, 0.f },
        .mTexCoord { 1.f, 1.f },
    },
    { // top-right
        .mPosition { .5f, -.5f, .5f },
        .mColor { 0.f, 1.f, 0.f },
        .mTexCoord { 0.f, 1.f }
    },
    { // bottom-right
        .mPosition { .5f, .5f, .5f },
        .mColor { 0.f, 0.f, 1.f },
        .mTexCoord { 0.f, 0.f },
    },
    { // bottom-left
        .mPosition { -.5f, .5f, .5f },
        .mColor { 1.f, 1.f, 1.f },
        .mTexCoord { 1.f, 0.f },
    },
}};

constexpr std::array<uint16_t, 12> kIndicesRectangle {
    0, 2, 1, // face - 1
    0, 3, 2, // face - 2

    // TEMP
    4, 6, 5, // face - 3
    4, 7, 6, // face - 4
};

#endif
