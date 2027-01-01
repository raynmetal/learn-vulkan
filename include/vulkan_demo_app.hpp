#ifndef MYVULKANDEMOAPP_H
#define MYVULKANDEMOAPP_H

#include <functional>

#include <SDL3/SDL.h>
#include <vulkan/vulkan_raii.hpp>

#include "vertex.hpp"

/**
 * @brief The number of frames that can be processed concurrently.
 *
 */
constexpr int kMaxFramesInFlight { 2 };
constexpr uint32_t kWindowWidth { 800 };
constexpr uint32_t kWindowHeight { 600 };
const std::string kModelDirectory { "resources/models/cardboard_box" };
const std::string kModelFile { "cardboard_box.obj" };

class VulkanDemoApp {
public:

    /**
     * @brief Function that initializes SDL and this application's Window, and manages
     * the application loop.
     *
     */
    void run();

private:
    /**
     * @brief Reads a whole file and returns a vector of chars, i.e., bytes.
     *
     */
    static std::vector<char> ReadFile(const std::string& filename);

    /**
     * @brief Select the surface format that best suits our needs.
     *
     * Here, we want 32 bit BGRA in standard, non-linear space
     *
     */
    static vk::SurfaceFormatKHR ChooseSwapSurfaceFormat(
        const std::vector<vk::SurfaceFormatKHR>& availableFormats
    );

    static bool UsesStencil(vk::Format);

    /**
     * @brief Select the presentation mode best suited for the application.
     *
     * - *eImmediate:* present as soon as result is available, resulting in screen tearing.
     * - *eFifo:* to avoid screen tearing, where presentation happens strictly at "vertical
     *   blanks," similar to vSync; better for mobile devices.
     * - *eFifoRelaxed:* present as soon as possible if last vertical blank had no images
     *   queued.
     * - *eMailbox:* present at blanks, but allow oldest images on queue to be replaced if
     *   newer results are available, known as "triple buffering."
     *
     *
     */
    static vk::PresentModeKHR ChooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availablePresentModes);

    /**
     * @brief Select the number of images required to be available in the swap chain at minimum.
     *
     */
    static uint32_t ChooseSwapMinImageCount(const vk::SurfaceCapabilitiesKHR& capabilities);

    /**
     * @brief Discovers index of memory suitable for use by our application as specified
     * by the typeFilter.
     *
     */
    uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags memoryPropertyFlags);

    /**
     * @brief Finds, amongst pixel formats we want, which pixel format is supported by
     * the backing GPU hardware.
     *
     * @returns First pixel format in the list supported by the underlying hardware.
     */
    vk::Format findSupportedFormat(
        const std::vector<vk::Format>& candidates,
        vk::ImageTiling tiling,
        vk::FormatFeatureFlags features
    );

    /**
     * @brief Finds pixel format supported by hardware suitable for rendering, ideally
     * with stencil support, with optimal tiling.
     *
     */
    vk::Format findDepthFormat();

    /**
     * @brief Select the resolution of the swap chain images, usually the resolution of the
     * allocated window in pixels.
     *
     * @warning Requires SDL to have allocated a window on our behalf, or this will fail
     *
     */
    vk::Extent2D chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities);

    /**
     * @brief Makes SDL create a Vulkan-compatible window on our behalf
     *
     */
    void initWindow();

    /**
     * @brief Sets up a Vulkan instance, enabling Vulkan extensions necessary for SDL
     *
     */
    void initVulkan();

    /**
     * @brief Creates a Vulkan render target whose resources are actually managed by the
     * underlying operating system, where the target is the surface of our application's
     * window.
     *
     */
    void createVulkanSurface();

    /**
     * @brief Loop scheduling rendering calls and application udpates as fast as possible
     * on the current platform.
     *
     */
    void mainLoop();

    /**
     * @brief Safe destruction of resources allocated through C-based APIs, such as
     * those provided by SDL
     *
     */
    void cleanup();

    /**
     * @brief Clears swapchain related objects when the active swap chain is discarded.
     *
     */
    void cleanupSwapChain();

    /**
     * @brief Clears allocated depth resources (images, memory, views).
     *
     */
    void cleanupDepthResources();

    /**
     * @brief Perform rendering commands as necessary per our rendering pipeline.
     *
     * Drawing a frame is comprised of the following steps:
     *
     * 1. Wait for the end of the previous frame.
     * 2. Acquire an image from the swap chain.
     * 3. Record a command buffer which draws the scene onto the image.
     * 4. Submit the recorded command buffer.
     * 5. Present the swap chain image.
     *
     */
    void drawFrame();

    /**
     * @brief As part of initVulkan, creates a Vulkan "instance," analogous to OpenGL
     * state context.
     *
     */
    void createVulkanInstance();

    /**
     * @brief Creates an array of images/render targets, of which at any given time at
     * most one is being presented to the screen.
     *
     * The manner of acquiring images to render to, and the order of their presentation,
     * depends on the configuration of our swap chain.
     *
     */
    void createSwapChain();

    /**
     * @brief Creates an array of depth-stencil images to be used along with the
     * swapchain images being rendered to.
     *
     */
    void createDepthResources();

    /**
     * @brief Recreates swap chain, necessary for e.g., when the size of the window or
     * the application's display mode changes.
     *
     */
    void recreateSwapChain();

    /**
     * @brief Retrieves and stores about the best GPU hardware available on this
     * platform.
     *
     */
    void pickPhysicalDevice();

    /**
     * @brief Creates a logical device exposing the capabilities of the selected
     * physical GPU device.
     *
     * Also sets mVulkanDeviceGraphicsQueueIndex.
     *
     */
    void createLogicalDevice();

    /**
     * @brief Creates actual render targets as a subregion of a swap chain image.
     *
     * @sa createImageView
     * @sa createTextureImageView
     */
    void createImageViews();

    /**
     * @brief Creates a descriptor set layout, which describes the kind of descriptors that
     * can be bound.
     *
     * @NOTE: A descriptor is something like an index.  It tells you that some data
     * representing something accessible by something else is found at such and such
     * binding point.  It does *not* hold the data itself.
     *
     */
    void createDescriptorSetLayout();

    /**
     * @brief Creates the configuration of state required to perform a particular
     * rendering/compute operation, including shader programs, blend rules, activation
     * or deactivation of different GPU pipeline stages, and so on.
     *
     */
    void createGraphicsPipeline();

    /**
     * @brief Create storage for GPU commands sent from the CPU, from which
     * we can create command buffers.
     *
     */
    void createCommandPool();

    /**
     * @brief Loads model (vertices, textures) from path specified at kModelPath
     *
     */
    void loadModel();

    /**
     * @brief Loads a texture from an image file, pushes it to a buffer on the GPU.
     *
     */
    void createTextureImage(const std::string& imagePath);

    /**
     * @brief As with the framebuffer textures, creates an image view specifying which
     * portion of the image will be written to or read from.
     *
     * @sa createImageViews
     * @sa createImageView
     */
    void createTextureImageView();

    /**
     * @brief Create a texture sampler which specifies the manner of access for some image
     * view resource, reusable across image views.
     *
     */
    void createTextureSampler();


    /**
     * @brief Creates a buffer in GPU memory for holding vertex data.
     *
     */
    void createVertexBuffer();

    /**
     * @brief Creates a buffer in GPU memory for holding vertex index data.
     *
     */
    void createIndexBuffer();

    /**
     * @brief Creates a Vulkan handle to our uniform buffers, allocates memory to them,
     * and describes their in-memory layout.
     *
     */
    void createUniformBuffers();

    /**
     * @brief Creates a descriptor pool, from which a descriptor set may be allocated.
     *
     */
    void createDescriptorPool();

    /**
     * @brief Allocates a descriptor set using a descriptor pool.
     *
     */
    void createDescriptorSets();

    /**
     * @brief Create the actual buffer on which we'll record the commands we want
     * to send to the GPU.
     *
     */
    void createCommandBuffers();

    /**
     * @brief Creates a simple wrapper around shader bytecode, to be held onto until
     * the shader is used to create a graphics pipeline.
     *
     */
    [[nodiscard]]
    vk::raii::ShaderModule createShaderModule(const std::vector<char>& code) const;

    /**
     * @brief Fill the allocated command buffer with the set of commands we'd
     * like the application to send to the GPU for this frame.
     *
     * @param imageIndex The index of the swapchain image we'd like to write to.
     *
     */
    void recordCommandBuffer(uint32_t imageIndex);

    /**
     * @brief Push command to the command buffer to transition image layout before
     * and after rendering, per specified parameters.
     *
     * @param commandBuffer The command buffer onto which the layout transition is
     * to be recorded.
     * @param imageIndex The swap chain image being transitioned
     * @param oldLayout The expected layout of the attachment, before we start rendering
     * @param newLayout The layout to be transitioned to, optimized for some purpose
     * @param srcAccessMask  TODO: research
     * @param dstAccessMask  TODO: research
     * @param srcStageMask  TODO: research
     * @param dstStageMask  TODO: research
     */
    void recordImageLayoutTransition(
        const vk::raii::CommandBuffer& commandBuffer,
        const vk::Image& image,
        vk::ImageLayout oldLayout,
        vk::ImageLayout newLayout,
        vk::AccessFlags2 srcAccessMask,
        vk::AccessFlags2 dstAccessMask,
        vk::PipelineStageFlags2 srcStageMask,
        vk::PipelineStageFlags2 dstStageMask,
        vk::ImageAspectFlags imageAspectFlags
    );

    /**
     * @brief Creates a temporary command buffer, records a set of commands to it,
     * executes it immediately, returns once execution completes.
     *
     * @param commands Function which queues commands to the command buffer received as
     * argument
     */
    void executeOneTimeCommands(
        std::function<void(const vk::raii::CommandBuffer&)> commands
    );

    /**
     * @brief Updates the uniform data held by a particular command queue, whose
     * index is the same as the index of this frame.
     *
     */
    void updateUniformBuffer(uint32_t frameIndex);

    /**
     * @brief Creates semaphores and fences used to sync GPU-GPU and GPU-CPU
     * tasks.
     *
     */
    void createSyncObjects();

    /**
     * @brief General purpose function for allocating a GPU local or accessible
     * buffer.
     *
     * @param size Size of the buffer in bytes
     * @param usage Usage of the buffer (e.g., storing vertex data, index data,
     * uniforms, etc.,)
     * @param properties Among other things, memory-related features/behaviors this
     * buffer is expected to use
     * @param sharingMode Whether this resource is to be shared across queue families
     */
    std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(
        vk::DeviceSize size,
        vk::BufferUsageFlags usage,
        vk::MemoryPropertyFlags properties,
        vk::SharingMode sharingMode=vk::SharingMode::eExclusive
    );

    /**
     * @brief General purpose function for allocating a GPU-local or GPU accessible
     * buffer representing a 2D image/texture.
     *
     * @return Pair whose first value is the image handle, and second is the memory
     * backing the image.
     *
     * @param width The width of the image in pixels
     * @param height The height of the image in pixels
     * @param format The arrangement of color components for each pixel in the image
     * @param tiling The arrangement of "Texels" in memory, where `eOptimal` depends on
     * implementation and `eLinear` forces row-major order.
     * @param usage How the image is intended to be used (destination buffer for transfer,
     * sampling source, etc.)
     * @param properties Among other things, memory-related features the underlying buffer
     * is expected to use
     */
    std::pair<vk::raii::Image, vk::raii::DeviceMemory> createImage(
        uint32_t width,
        uint32_t height,
        vk::Format format,
        vk::ImageTiling tiling,
        vk::ImageUsageFlags usage,
        vk::MemoryPropertyFlags properties
    );

    /**
     * @brief Creates a view into an image that requires few customizations.
     *
     */
    vk::raii::ImageView createImageView(
        const vk::Image& image,
        vk::Format format,
        vk::ImageAspectFlags aspectFlags
    );

    /**
     * @brief Copies the contents of one buffer to another
     *
     */
    void copyBuffer(
        vk::raii::Buffer& srcBuffer,
        vk::raii::Buffer& dstBuffer,
        vk::DeviceSize size
    );

    /**
     * @brief Moves image data from a generic buffer to a specialized image buffer.
     *
     */
    void copyBufferToImage(
        const vk::raii::CommandBuffer& commandBuffer,
        const vk::raii::Buffer& buffer,
        const vk::raii::Image& image,
        uint32_t width,
        uint32_t height
    );

    /**
     * @brief A pointer to some kind of state struct, with wrappers over C-like Vulkan
     * functions describing the current platform.
     *
     */
    vk::raii::Context mContext {};

    /**
     * @brief Vulkan instance, analogous to OpenGL state context, or the stuff actually
     * keeping track of this application's GPU resources and tags.
     *
     */
    vk::raii::Instance mInstance { nullptr };

    /**
     * @brief The "surface" of the window allocated to our application by the platform's
     * operating system, a render target for our Vulkan rendering pipeline.
     *
     */
    vk::raii::SurfaceKHR mSurface { nullptr };

    /**
     * @brief Information about (w.r.t. this application) best GPU hardware available on
     * this platform, to be utilized for rendering.
     *
     */
    vk::raii::PhysicalDevice mDevicePhysical { nullptr };

    /**
     * @brief Software representation of live GPU being utilized for rendering, with
     * required features explicitly enabled.
     *
     * This is the interface through which GPU resources are allocated and tagged, e.g.,
     * shaders, textures, geometry, etc.
     *
     */
    vk::raii::Device mDeviceLogical { nullptr };

    /**
     * @brief The index of the graphics queue on the GPU selected for rendering.
     *
     */
    uint32_t mDevicePhysicalGraphicsQueueIndex { ~0u };

    /**
     * @brief Command queue on which all graphics related rendering commands will be
     * sent, such as (smaller) buffer updates, depth test versions, fragment or vertex
     * parameter settings, etc.
     *
     */
    vk::raii::Queue mGraphicsQueue { nullptr };

    /**
     * @brief The shader-program color-attachment vertex-layout uniform-layout
     * combo that defines the state we want the GPU to be in when we perform
     * this particular rendering pass.
     *
     */
    vk::raii::Pipeline mGraphicsPipeline { nullptr };

    /**
     * @brief SDL wrapper over OS specific Window, allowing us to query information about
     * it, receive events related to it, or to draw on it.
     *
     */
    SDL_Window* mpSDLWindow { nullptr };

    /**
     * @brief Handle to the swap chain we created for this application.
     *
     */
    vk::raii::SwapchainKHR mSwapChain { nullptr };

    /**
     * @brief The actual 2D images used as render targets by our application
     *
     */
    std::vector<vk::Image> mSwapChainImages {};

    /**
     * @brief Views into swap chain images defining the render target, i.e.,
     * which subset of the swap chain image should be written to, and how.
     *
     */
    std::vector<vk::raii::ImageView> mSwapChainImageViews {};

    /**
     * @brief List of 2D textures representing depth buffers, each associated with the
     * swap chain image at the same index.
     *
     */
    std::vector<vk::raii::Image> mDepthImages {};

    /**
     * @brief Memory allocated to each of our depth images.
     *
     */
    std::vector<vk::raii::DeviceMemory> mDepthImageMemory {};

    /**
     * @brief Image views used to access each of the allocated depth buffers.
     *
     */
    std::vector<vk::raii::ImageView> mDepthImageViews {};

    /**
     * @brief The chosen format for our surface, usually 8 bits per color channel
     * in non-linear space.
     *
     */
    vk::SurfaceFormatKHR mSwapChainSurfaceFormat {};

    /**
     * @brief The depth image format being used with the current framebuffer.
     *
     */
    vk::Format mDepthImageFormat {};

    /**
     * @brief The dimensions of the texture being used as a render target, in pixels.
     *
     */
    vk::Extent2D mSwapChainExtent {};

    /**
     * @brief Contains a description of the kinds of descriptors that will be bound to
     * some shader.
     *
     * A "descriptor" here maps to something like a global variable in the shader.  The
     * layout provides the binding for a descriptor, similar to how attribute locations
     * for vertex shader input is specified.
     *
     */
    vk::raii::DescriptorSetLayout mDescriptorSetLayout { nullptr };

    /**
     * @brief Holds layout for uniform data, set by the application for the graphics
     * pipeline at the time of rendering.
     *
     */
    vk::raii::PipelineLayout mPipelineLayout { nullptr };

    /**
     * @brief Storage allocated for queued GPU commands, from which we can create
     * and use command buffers.
     *
     */
    vk::raii::CommandPool mCommandPool { nullptr };

    /**
     * @brief The overall memory reserved on the GPU, from which individual
     * descriptor sets, descriptors, may be allocated.
     *
     */
    vk::raii::DescriptorPool mDescriptorPool { nullptr };

    /**
     * @brief Holds handles to any descriptor sets allocated by the application.
     *
     */
    std::vector<vk::raii::DescriptorSet> mDescriptorSets {};

    /**
     * @brief Command buffers on which we'll record our CPU-side GPU commands.
     *
     */
    std::vector<vk::raii::CommandBuffer> mCommandBuffers {};

    /**
     * @brief Semaphores signaled when presentation command has been executed.
     *
     */
    std::vector<vk::raii::Semaphore> mSemaphoresPresentComplete {};

    /**
     * @brief Semaphore signaled when rendering has been completed (before
     * presentation).
     *
     */
    std::vector<vk::raii::Semaphore> mSemaphoresRenderFinish {};

    /**
     * @brief Fences to allow host CPU to be suspended until GPU operations
     * for a single frame are completed.
     *
     */
    std::vector<vk::raii::Fence> mFencesFrameInFlight {};

    /**
     * @brief A handle to a specialized buffer designed to be sampled with multi-dimension
     * coordinates and other image-specific configurations.
     *
     */
    vk::raii::Image mTextureImage { nullptr };

    /**
     * @brief The underlying memory on the GPU backing a texture image resource.
     *
     */
    vk::raii::DeviceMemory mTextureImageMemory { nullptr };

    /**
     * @brief A particular view overlayed on top of a to-be sampled or written-to texture,
     * which specifies which portion of the texture will be read from or written to.
     *
     */
    vk::raii::ImageView mTextureImageView { nullptr };

    /**
     * @brief The configuration to use when sampling image data from an image view,
     * across views.
     *
     * @NOTE: Differs from older APIs like OpenGL in that the sampler is not bound
     * to any particular texture image.
     */
    vk::raii::Sampler mTextureSampler { nullptr };

    /**
     * @brief CPU side storage and representation for the vertices of the loaded model.
     *
     */
    std::vector<Vertex> mVertices {};

    /**
     * @brief Indices into the vertex list, where every group of 3 describes a single
     * face of the model.
     *
     */
    std::vector<uint32_t> mIndices {};

    /**
     * @brief Handle of the buffer allocated in GPU memory for storing vertex data.
     *
     */
    vk::raii::Buffer mVertexBuffer { nullptr };

    /**
     * @brief The actually allocated video memory associated with the vertex buffer.
     *
     */
    vk::raii::DeviceMemory mVertexBufferMemory { nullptr };

    /**
     * @brief Handle of the buffer allocated in GPU memory for storing indices to
     * vertices, where (usually) every 3 indices define a triangle.
     *
     */
    vk::raii::Buffer mIndexBuffer { nullptr };

    /**
     * @brief Memory allocated to the index buffer for this application.
     *
     */
    vk::raii::DeviceMemory mIndexBufferMemory { nullptr };

    /**
     * @brief Handles to uniform buffers, one per possible frame-in-flight.
     *
     */
    std::vector<vk::raii::Buffer> mUniformBuffers {};

    /**
     * @brief Memory allocated to our uniform buffers, one per frame-in-flight, with
     * coherence between CPU and GPU memory.
     *
     */
    std::vector<vk::raii::DeviceMemory> mUniformBuffersMemory {};

    /**
     * @brief List of raw pointers, each corresponding to the CPU-side mapped memory
     * for a single uniform buffer.
     *
     */
    std::vector<void *> mUniformBuffersMapped {};

    /**
     * @brief Index of the frame whose commands should be queued.
     *
     */
    uint32_t mCurrentFrameIndex { 0 };

    /**
     * @brief Flag set when the window was recently resized.
     *
     */
    bool mFramebufferResized { false };
};

#endif
