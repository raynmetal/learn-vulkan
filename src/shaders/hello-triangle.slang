static float2 positions[3] = float2[](
    float2(0.0, -0.5),
    float2(0.5, 0.5),
    float2(-0.5, 0.5),
);

static float3 colors[3] = float3[](
    float3(1.0, 0.0, 0.0),
    float3(0.0, 1.0, 0.0),
    float3(0.0, 0.0, 1.0),
);

/**
 * @brief Struct for vertex shader output or fragment shader input data.
 *
 */
struct VertexOutput {
    /**
     * @brief The color of each individual vertex, interpolated with connected
     * vertices for color of intermediate vertices.
     *
     */
    float3 color;

    /**
     * @brief Transformed vertex output, received as input by the fragment
     * shader.
     *
     * The `SV_Position` annotation indicates that this is an attribute that
     * should be used to derive the interpolated position for each fragment that
     * makes it to the fragment shader.
     *
     */
    float4 sv_position: SV_Position;
};

/**
 * @brief Basic vertex shader that transforms a single triangle whose
 * vertices are stored in the static "positions" array.
 *
 * The `SV_VertexID` annotation makes it so that the shader's input is
 * filled with what Vulkan considers the id of the vertex being processed.
 *
 */
[shader("vertex")]
VertexOutput vertMain(uint vid: SV_VertexID) {
    VertexOutput output;

    output.sv_position = float4(positions[vid], 0.0, 1.0);
    output.color = colors[vid];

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

