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

    /**
     * @brief Coordinates at which to sample the texture to color this vertex, or
     * intermediate points between vertices.
     *
     * @NOTE: We can use `[[vk::location(2)]]` to explicitly set this attribute's
     * location
     */
    float2 inTexCoord;
};

/**
 * @brief Struct representing global model-view-projection matrices.
 *
 */
struct UModelViewProjection {
    /**
     * @brief Operation transforming vertex model-local coordinates -> world-space
     * coordinates.
     *
     */
    float4x4 model;

    /**
     * @brief Operation transforming vertex world-space coordinates -> camera-relative
     * coordinates.
     *
     */
    float4x4 view;

    /**
     * @brief Operation transforming camera-relative coordinates to camera's clip-space
     * coordinates.
     *
     */
    float4x4 projection;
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

    /**
     * @brief The point on the texture to sample when colouring this fragment.
     *
     */
    float2 fragTexCoord;
};

/**
 * @brief Global containing model, view, and projection matrices.
 *
 */
ConstantBuffer<UModelViewProjection> uModelViewProjection;

/**
 * @brief The combined image-sampler that we'll sample from in the fragment shader.
 *
 */
Sampler2D uTexture;

/**
 * @brief Simple vertex shader that passes on input positions and colors as-is to
 * the rasterizer.
 *
 */
[shader("vertex")]
VertexOutput vertMain(VSInput input) {
    VertexOutput output;

    output.position = mul(
        uModelViewProjection.projection, mul(
            uModelViewProjection.view, mul(
                uModelViewProjection.model, float4(input.inPosition, 0.0, 1.0)
            )
        )
    );
    output.color = input.inColor;
    output.fragTexCoord = input.inTexCoord;

    return output;
}

/**
 * @brief Basic fragment shader that outputs the interpolated color it's
 * given.
 *
 */
[shader("fragment")]
float4 fragMain(VertexOutput inVert): SV_Target {
    const float4 sampled = uTexture.Sample(inVert.fragTexCoord);
    // const float4 rChannel = float4(sampled.r, 0.0, 0.0, 1.0);
    // const float4 gChannel = float4(sampled.g, 0.0, 0.0, 1.0);
    // const float4 bChannel = float4(sampled.b, 0.0, 0.0, 1.0);
    // const float4 aChannel = float4(sampled.a, 0.0, 0.0, 1.0);
    return sampled;
}

