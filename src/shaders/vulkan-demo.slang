/**
 * @brief Structure of vertex data being fed to the VertexOutput class.
 *
 */
struct VSInput {
    /**
     * @brief 2D position associated with this vertex.
     *
     * @NOTE: We can use `[[vk::location(0)]]` to explicitly set this attribute's
     * location.
     */
    float2 inPosition;

    /**
     * @brief The color of this vertex, to be interpolated with colors of other
     * vertices that share the same face for intermediate fragments.
     *
     * @NOTE: We can use `[[vk::location(1)]]` to explicitly set this attribute's
     * location.
     */
    float3 inColor;
};

/**
 * @brief Struct for vertex shader output or fragment shader input data.
 *
 */
struct VertexOutput {

    /**
     * @brief Transformed vertex output, received as input by the fragment
     * shader.
     *
     * The `SV_Position` annotation indicates that this is an attribute that
     * should be used to derive the interpolated position for each fragment that
     * makes it to the fragment shader.
     *
     */
    float4 position: SV_Position;

    /**
     * @brief The color of each individual vertex, interpolated with connected
     * vertices for color of intermediate fragments.
     *
     */
    float3 color;
};

/**
 * @brief Simple vertex shader that passes on input positions and colors as-is to
 * the rasterizer.
 *
 */
[shader("vertex")]
VertexOutput vertMain(VSInput input) {
    VertexOutput output;

    output.position = float4(input.inPosition, 0.0, 1.0);
    output.color = input.inColor;

    return output;
}

/**
 * @brief Basic fragment shader that outputs the interpolated color it's
 * given.
 *
 */
[shader("fragment")]
float4 fragMain(VertexOutput inVert): SV_Target {
    return float4(inVert.color, 1.0);
}

