#include <fstream>
#include <iostream>
#include <tuple>
#include <map>
#include <chrono>
#include <algorithm>

#include <SDL3/SDL.h>
#include <SDL3/SDL_vulkan.h>
#include <SDL3_image/SDL_image.h>

#define VULKAN_HPP_HANDLE_ERROR_OUT_OF_DATE_AS_SUCCESS
#include <vulkan/vulkan_raii.hpp>

// use Vulkan's [0, 1] range for depth instead of OpenGL's [-1, 1] range with GLM
#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

#include "vertex.hpp"
#include "model_view_projection.hpp"

#include "vulkan_demo_app.hpp"

void VulkanDemoApp::run() {
    initWindow();
    initVulkan();
    mainLoop();
    cleanup();
}

void VulkanDemoApp::initVulkan() {
    assert(mInstance == nullptr && "This application has already been initialized");
    createVulkanInstance();
    createVulkanSurface();
    pickPhysicalDevice();
    createLogicalDevice();
    createSwapChain();
    createImageViews();
    createDepthResources();
    createDescriptorSetLayout();
    createGraphicsPipeline();
    createCommandPool();
    loadModel();
    createTextureImageView();
    createTextureSampler();
    createVertexBuffer();
    createIndexBuffer();
    createUniformBuffers();
    createDescriptorPool();
    createDescriptorSets();
    createCommandBuffers();
    createSyncObjects();
}

void VulkanDemoApp::createVulkanInstance() {
    constexpr vk::ApplicationInfo appInfo {
        "Vertex Buffers", // application name
        VK_MAKE_VERSION(1, 0, 0), // application version
        "No Engine", // engine name
        VK_MAKE_VERSION(1, 0, 0), // engine version
        vk::ApiVersion14, // api version
    };

    // ====== SET UP VULKAN EXTENSIONS FOR SDL WINDOW RENDERING
    //
    // check which extensions SDL requires to interface with the window system
    uint32_t sdlExtensionCount;
    const auto sdlExtensions { SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount) };
    // check that all extensions needed by SDL are supported
    const auto supportedExtensions { mContext.enumerateInstanceExtensionProperties() };
    std::cout << "Required SDL Vulkan extensions:";
    for(uint32_t i { 0 }; i < sdlExtensionCount; ++i) {
        std::cout << "\t" << sdlExtensions[i];
        auto supportedIter { std::find_if(
            supportedExtensions.cbegin(), supportedExtensions.cend(),
            [=](const auto& candidate) {
                return std::string{ candidate.extensionName } == std::string{ sdlExtensions[i] };
            }
        ) };
        if(supportedIter == supportedExtensions.cend()) {
            throw std::runtime_error("\nRequired extension not supported: " + std::string{ sdlExtensions[i] });
        }
    }
    std::cout << "\n";

    // ====== SET UP DESIRED VALIDATION LAYERS (BASED ON BUILD CONFIG)
    // 
    //
#ifdef NDEBUG
    const std::vector<const char*> requiredValidation {};
#else
    const std::vector<const char*> requiredValidation {
        "VK_LAYER_KHRONOS_validation",
    };
#endif
    const auto supportedLayers { mContext.enumerateInstanceLayerProperties() };
    std::cout << "Required Vulkan validation layers:";
    for(const auto& layer: requiredValidation) {
        std::cout << "\t" << layer;
        auto supportedIter { std::find_if(
            supportedLayers.cbegin(), supportedLayers.cend(),
            [=](const auto& candidate) {
                return std::string { candidate.layerName } == std::string { layer };
            }
        ) };
        if(supportedIter == supportedLayers.cend()) {
            throw std::runtime_error("\nRequired validation layer not supported: " + std::string{ layer });
        }
    }
    std::cout << "\n";

    vk::InstanceCreateInfo createInfo {
        {},
        &appInfo,
        static_cast<uint32_t>(requiredValidation.size()),
        requiredValidation.data(),
        sdlExtensionCount,
        sdlExtensions
    };

    mInstance = vk::raii::Instance(mContext, createInfo);
}

void VulkanDemoApp::createVulkanSurface() {
    // SDL's Vulkan surface creation doesn't understand vk::raii, so we use
    // the C interface here.
    VkSurfaceKHR _surface;
    SDL_Vulkan_CreateSurface(mpSDLWindow, *mInstance, nullptr, &_surface);

    mSurface = vk::raii::SurfaceKHR(mInstance, _surface);
}

void VulkanDemoApp::createSwapChain() {
    // Get supported swap chain configuration taking into account device capabilities
    // and the Vulkan surface we've been provided.
    const auto surfaceCapabilities {
        mDevicePhysical.getSurfaceCapabilitiesKHR(*mSurface)
    };
    const auto availableFormats {
        mDevicePhysical.getSurfaceFormatsKHR(*mSurface)
    };
    const auto availablePresentModes {
        mDevicePhysical.getSurfacePresentModesKHR(*mSurface)
    };
    const uint32_t minImageCount {
        ChooseSwapMinImageCount(surfaceCapabilities)
    };
    const vk::PresentModeKHR presentMode {
        ChooseSwapPresentMode(availablePresentModes)
    };
    mSwapChainExtent = chooseSwapExtent(surfaceCapabilities);
    mSwapChainSurfaceFormat = ChooseSwapSurfaceFormat(availableFormats);

    // Configure swap chain construction parameter struct
    vk::SwapchainCreateInfoKHR swapChainCreateInfo { };
    swapChainCreateInfo.surface = *mSurface;
    swapChainCreateInfo.minImageCount = minImageCount;
    swapChainCreateInfo.imageFormat = mSwapChainSurfaceFormat.format;
    swapChainCreateInfo.imageColorSpace = mSwapChainSurfaceFormat.colorSpace;
    swapChainCreateInfo.imageExtent = mSwapChainExtent;
    // number of layers each image consists of, usually 1 unless application
    // uses stereoscopic 3D
    swapChainCreateInfo.imageArrayLayers = 1;
    // we render colors to the images, hence, they're color attachments
    swapChainCreateInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;
    // only one queue family at a time may possess and write to an image
    swapChainCreateInfo.imageSharingMode = vk::SharingMode::eExclusive;
    // transform applied to images in the swap chain, if supported
    swapChainCreateInfo.preTransform = surfaceCapabilities.currentTransform;
    // whether this window will need to be blended with other windows by the window
    // manager (in our case, it won't)
    swapChainCreateInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
    swapChainCreateInfo.presentMode = presentMode;
    // we don't care about accurately reading colors on pixels that are obscured
    // by other windows, or outside the boundaries of the desktop
    swapChainCreateInfo.clipped = true;
    // in case we're creating a new swap chain in response to a resize event,
    // a pointer to the old swap chain
    swapChainCreateInfo.oldSwapchain = nullptr;

    // actually create and store reference to the swap chain and its images
    mSwapChain = vk::raii::SwapchainKHR{ mDeviceLogical, swapChainCreateInfo };
    mSwapChainImages = mSwapChain.getImages();
}

bool VulkanDemoApp::UsesStencil(vk::Format depthStencilFormat) {
    return !(
        depthStencilFormat == vk::Format::eD32Sfloat
        || depthStencilFormat == vk::Format::eD16Unorm
    );
}

void VulkanDemoApp::createDepthResources() {
    const vk::Format depthFormat { findDepthFormat() };
    mDepthImageFormat = depthFormat;
    for(auto i { 0 }; i < mSwapChainImages.size(); ++i) {
        auto&& [depthImage, depthImageMemory] { createImage(
            mSwapChainExtent.width,
            mSwapChainExtent.height,
            depthFormat,
            vk::ImageTiling::eOptimal,
            vk::ImageUsageFlagBits::eDepthStencilAttachment,
            vk::MemoryPropertyFlagBits::eDeviceLocal
        ) };

        auto&& depthImageView { createImageView(
            depthImage,
            depthFormat,
            (
                vk::ImageAspectFlagBits::eDepth
                | ( UsesStencil(mDepthImageFormat)?
                    vk::ImageAspectFlagBits::eStencil
                    : vk::ImageAspectFlagBits::eNone
                )
            )
        ) };

        mDepthImages.push_back(std::move(depthImage));
        mDepthImageMemory.push_back(std::move(depthImageMemory));
        mDepthImageViews.push_back(std::move(depthImageView));
    }
}

void VulkanDemoApp::recreateSwapChain() {
    mDeviceLogical.waitIdle();

    cleanupSwapChain();
    cleanupDepthResources();

    createSwapChain();
    createImageViews();
    createDepthResources();
}

void VulkanDemoApp::createImageViews() {
    assert(mSwapChainImageViews.empty() && "Swap chain images have already been initialized");

    for(const auto& image: mSwapChainImages) {
        mSwapChainImageViews.push_back(createImageView(
            image, mSwapChainSurfaceFormat.format, vk::ImageAspectFlagBits::eColor
        ));
    }
}

vk::raii::ImageView VulkanDemoApp::createImageView(
    const vk::Image& image,
    vk::Format format,
    vk::ImageAspectFlags aspectFlags
) {
    vk::ImageViewCreateInfo viewInfo {};
    viewInfo.image = image;
    viewInfo.viewType = vk::ImageViewType::e2D;
    viewInfo.format = format;
    viewInfo.subresourceRange.aspectMask = aspectFlags;
    viewInfo.subresourceRange.baseMipLevel = 0;
    viewInfo.subresourceRange.levelCount = 1;
    viewInfo.subresourceRange.baseArrayLayer = 0;
    viewInfo.subresourceRange.layerCount = 1;

    return vk::raii::ImageView { mDeviceLogical, viewInfo };
}

void VulkanDemoApp::createDescriptorSetLayout() {
    std::array<vk::DescriptorSetLayoutBinding, 2> descriptorBindings {};

    // set up descriptor layout for the MVP uniform
    descriptorBindings[0].binding = 0;
    descriptorBindings[0].descriptorType = vk::DescriptorType::eUniformBuffer;
    descriptorBindings[0].descriptorCount = 1; // used in case array of uniforms is being
                                               // described
    descriptorBindings[0].stageFlags = vk::ShaderStageFlagBits::eVertex; // the stages
                                                                         // in which
                                                                         // this uniform
                                                                         // will be
                                                                         // referenced

    // set up descriptor layout for combined image sampler (image + sampler)
    descriptorBindings[1].binding = 1;
    descriptorBindings[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
    descriptorBindings[1].descriptorCount = 1;
    descriptorBindings[1].stageFlags = vk::ShaderStageFlagBits::eFragment;

    vk::DescriptorSetLayoutCreateInfo layoutInfo {};
    layoutInfo.bindingCount = 2;
    layoutInfo.pBindings = descriptorBindings.data();
    mDescriptorSetLayout = vk::raii::DescriptorSetLayout { mDeviceLogical, layoutInfo };
}

void VulkanDemoApp::createGraphicsPipeline()  {
    // create a wrapper over shader source code defined in spir-v, essentially
    // a library of shader functions and variables
    const vk::raii::ShaderModule shaderModule { createShaderModule(
       ReadFile("resources/shaders/vulkan-demo-shader.spv")
    ) };

    // define vertex shader stage properties
    vk::PipelineShaderStageCreateInfo vertShaderStageInfo {};
    vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
    vertShaderStageInfo.module = shaderModule;
    vertShaderStageInfo.pName = "vertMain";
    // `.pSpecializationInfo` allows us to set constants ahead of time, allowing
    // Vulkan to eliminate unnecessary branching depending on such a constant

    // define fragment shader stage properties
    vk::PipelineShaderStageCreateInfo fragShaderStageInfo {};
    fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
    fragShaderStageInfo.module = shaderModule;
    fragShaderStageInfo.pName = "fragMain";

    const std::array<vk::PipelineShaderStageCreateInfo, 2> shaderStages {
        vertShaderStageInfo,
        fragShaderStageInfo,
    };

    // exclude viewport and scissor properties from being baked into the
    // graphics pipeline
    const std::vector<vk::DynamicState> dynamicStates {
        vk::DynamicState::eViewport,
        vk::DynamicState::eScissor,
    };
    vk::PipelineDynamicStateCreateInfo dynamicStateCreateInfo {};
    dynamicStateCreateInfo.dynamicStateCount = dynamicStates.size();
    dynamicStateCreateInfo.pDynamicStates = dynamicStates.data();

    // define structure of vertex input
    constexpr auto bindingDescription { Vertex::GetBindingDescription() };
    constexpr auto attributeDescriptions { Vertex::GetAttributeDescriptions() };
    vk::PipelineVertexInputStateCreateInfo vertexInputInfo {};
    vertexInputInfo.vertexBindingDescriptionCount = 1;
    vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
    vertexInputInfo.vertexAttributeDescriptionCount = attributeDescriptions.size();
    vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

    // configure primitive assembly to group every 3 vertices into 1 triangle
    vk::PipelineInputAssemblyStateCreateInfo inputAssemblyState {};
    inputAssemblyState.topology = vk::PrimitiveTopology::eTriangleList;

    // create viewport and scissor state
    vk::PipelineViewportStateCreateInfo viewportState {};
    // use `.pViewports` if viewport size should be baked
    viewportState.viewportCount = 1;
    // use `.pScissors` if scissor state should be baked
    viewportState.scissorCount = 1;

    // configure rasterizer, including vertex winding, polygon mode, face culling
    // line width, clamping, etc.
    vk::PipelineRasterizationStateCreateInfo rasterizationState {};
    rasterizationState.depthClampEnable = vk::False;
    rasterizationState.rasterizerDiscardEnable = vk::False;
    rasterizationState.polygonMode = vk::PolygonMode::eFill;
    rasterizationState.cullMode = vk::CullModeFlagBits::eBack;
    rasterizationState.frontFace = vk::FrontFace::eCounterClockwise;
    rasterizationState.depthBiasEnable = vk::False;
    rasterizationState.lineWidth = 1.f;

    // disable multisampling for the time being
    vk::PipelineMultisampleStateCreateInfo multisamplingState {};
    multisamplingState.rasterizationSamples = vk::SampleCountFlagBits::e1;
    multisamplingState.sampleShadingEnable = vk::False;

    // color blending state, left disabled for the time being
    vk::PipelineColorBlendAttachmentState colorBlendAttachment {};
    colorBlendAttachment.blendEnable = vk::False;
    colorBlendAttachment.colorWriteMask = (
        vk::ColorComponentFlagBits::eR
        | vk::ColorComponentFlagBits::eG
        | vk::ColorComponentFlagBits::eB
        | vk::ColorComponentFlagBits::eA
    );
    vk::PipelineColorBlendStateCreateInfo colorBlendingState {};
    colorBlendingState.logicOpEnable = vk::False;
    colorBlendingState.logicOp = vk::LogicOp::eCopy;
    colorBlendingState.attachmentCount = 1;
    colorBlendingState.pAttachments = &colorBlendAttachment;

    // set up depth-stencil testing state
    vk::PipelineDepthStencilStateCreateInfo depthStencilConfig {};
    depthStencilConfig.depthTestEnable = vk::True;
    depthStencilConfig.depthWriteEnable = vk::True;
    depthStencilConfig.depthCompareOp = vk::CompareOp::eLess; // lower values -> closer
                                                              // to camera
    depthStencilConfig.depthBoundsTestEnable = vk::False; // customizable min-max depth
                                                          // bounds beyond which
                                                          // fragments are discarded
    depthStencilConfig.stencilTestEnable = vk::False;

    // set up storage for uniforms associated with this graphics pipeline
    vk::PipelineLayoutCreateInfo pipelineLayoutInfo {};
    pipelineLayoutInfo.setLayoutCount = 1;
    pipelineLayoutInfo.pSetLayouts = &*mDescriptorSetLayout;
    pipelineLayoutInfo.pushConstantRangeCount = 0;
    mPipelineLayout = vk::raii::PipelineLayout{
        mDeviceLogical, pipelineLayoutInfo
    };

    // fill graphics pipeline create info with whatever's been gathered thus
    // far
    vk::GraphicsPipelineCreateInfo graphicsPipelineCreateInfo {};
    graphicsPipelineCreateInfo.stageCount = 2;
    graphicsPipelineCreateInfo.pStages = shaderStages.data();
    graphicsPipelineCreateInfo.pVertexInputState = &vertexInputInfo;
    graphicsPipelineCreateInfo.pInputAssemblyState = &inputAssemblyState;
    graphicsPipelineCreateInfo.pViewportState = &viewportState;
    graphicsPipelineCreateInfo.pRasterizationState = &rasterizationState;
    graphicsPipelineCreateInfo.pMultisampleState = &multisamplingState;
    graphicsPipelineCreateInfo.pColorBlendState = &colorBlendingState;
    graphicsPipelineCreateInfo.pDepthStencilState = &depthStencilConfig;
    graphicsPipelineCreateInfo.pDynamicState = &dynamicStateCreateInfo;
    graphicsPipelineCreateInfo.layout = mPipelineLayout;
    graphicsPipelineCreateInfo.renderPass = nullptr; // set dynamically, hence empty
    // `.basePipelineHandle` for a base pipeline that's being overriden
    // and `.basePipelineIndex` to reference a base pipeline that will be
    // created later

    // specify the attachment formats used during (dynamic) rendering
    vk::PipelineRenderingCreateInfo pipelineRenderingCreateInfo {};
    pipelineRenderingCreateInfo.colorAttachmentCount = 1;
    pipelineRenderingCreateInfo.pColorAttachmentFormats = &mSwapChainSurfaceFormat.format;
    pipelineRenderingCreateInfo.depthAttachmentFormat = mDepthImageFormat;
    if(UsesStencil(mDepthImageFormat)) {
        pipelineRenderingCreateInfo.stencilAttachmentFormat = mDepthImageFormat;
    }

    const vk::StructureChain<
        vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo
    > pipelineCreateInfoChain {
        graphicsPipelineCreateInfo, pipelineRenderingCreateInfo
    };

    // finally create our triangle rendering graphics pipeline
    mGraphicsPipeline = vk::raii::Pipeline {
        mDeviceLogical,
        nullptr, // pipeline cache object, can be reused across multiple calls
                 // to vk::raii::Pipeline constructors
        pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>()
    };
}

void VulkanDemoApp::createCommandPool() {
    assert(
        mDevicePhysicalGraphicsQueueIndex != (~0u)
        && "Queue supporting required graphics features not found on selected GPU"
    );

    // specify that we want a graphics queue capable of resetting and rerecording
    // over command buffers every frame
    vk::CommandPoolCreateInfo poolInfo {};
    poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
    poolInfo.queueFamilyIndex = mDevicePhysicalGraphicsQueueIndex;

    mCommandPool = vk::raii::CommandPool { mDeviceLogical, poolInfo };
}

void VulkanDemoApp::createCommandBuffers() {
    // indicate that we want to allocate a couple of graphics command buffers
    // directly submitted by the application to the queue
    vk::CommandBufferAllocateInfo allocInfo {};
    allocInfo.commandPool = mCommandPool;
    allocInfo.level = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = kMaxFramesInFlight;

    mCommandBuffers = vk::raii::CommandBuffers { mDeviceLogical, allocInfo };
}

void VulkanDemoApp::createTextureImage(const std::string& imagePath) {
    // load texture to be mapped from its source file
    SDL_Surface* surface { IMG_Load(imagePath.c_str()) };

    // guard: ensure texture was loaded successfully
    if(!surface) {
        throw std::runtime_error("Failed to load texture image!");
    }

    // convert texture to expected format
    SDL_Surface* convertedSurface {
        SDL_ConvertSurface(surface,
            SDL_PIXELFORMAT_RGBA32 // NOTE: Do *not* use `_RGBA8888` or `_AGBR8888`
                                   // directly.  RGBA32 will correctly choose which
                                   // is appropriate depending on whether the system
                                   // is big-endian or little-endian
        )
    };

    // guard: ensure texture was converted successfully
    if(!convertedSurface) {
        throw std::runtime_error("Failed to convert texture image!");
    }
    if(!(convertedSurface->format == SDL_PIXELFORMAT_RGBA32)) {
        throw std::runtime_error("Failed to convert image to desired format");
    }

    // release memory allocated to the pre-conversion surface
    SDL_DestroySurface(surface);

    // prepare staging buffer into which we'll copy the texture in order to ultimately
    // move it into GPU memory
    const int imageWidth { convertedSurface->w };
    const int imageHeight { convertedSurface->h };
    const vk::DeviceSize imageSize { imageWidth * imageHeight * 4u };
    auto [stagingBuffer, stagingBufferMemory] = createBuffer(
        imageSize,
        vk::BufferUsageFlagBits::eTransferSrc,
        (
            vk::MemoryPropertyFlagBits::eHostVisible
            | vk::MemoryPropertyFlagBits::eHostCoherent
        )
    );
    void* data { stagingBufferMemory.mapMemory(0, imageSize) };
    memcpy(data, convertedSurface->pixels, imageSize);
    stagingBufferMemory.unmapMemory();

    // release memory allocated to the CPU-visible texture
    SDL_DestroySurface(convertedSurface);

    // allocate a buffer on the GPU for the image, in as optimal a format as we can
    // manage
    std::tie(mTextureImage, mTextureImageMemory) = createImage(
        imageWidth,
        imageHeight,
        vk::Format::eR8G8B8A8Srgb,
        vk::ImageTiling::eOptimal,
        (
            vk::ImageUsageFlagBits::eTransferDst
            | vk::ImageUsageFlagBits::eSampled
        ),
        vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    executeOneTimeCommands(
        [
            &,
            &stagingBuffer=stagingBuffer, // explicitly capture stagingBuffer structured
                                          // binding sub-object
            this
        ](const vk::raii::CommandBuffer& commandBuffer) {
            // optimize image layout for receiving pixel data from buffer
            this->recordImageLayoutTransition(
                commandBuffer,
                mTextureImage,
                vk::ImageLayout::eUndefined,
                vk::ImageLayout::eTransferDstOptimal,
                {},
                vk::AccessFlagBits2::eTransferWrite,
                vk::PipelineStageFlagBits2::eTopOfPipe,
                vk::PipelineStageFlagBits2::eTransfer,
                vk::ImageAspectFlagBits::eColor
            );

            // copy pixel data into image
            this->copyBufferToImage(
                commandBuffer,
                stagingBuffer,
                mTextureImage,
                imageWidth,
                imageHeight
            );

            // optimize image layout for shader reads
            this->recordImageLayoutTransition(
                commandBuffer,
                mTextureImage,
                vk::ImageLayout::eTransferDstOptimal,
                vk::ImageLayout::eShaderReadOnlyOptimal,
                vk::AccessFlagBits2::eTransferWrite,
                vk::AccessFlagBits2::eShaderRead,
                vk::PipelineStageFlagBits2::eTransfer,
                vk::PipelineStageFlagBits2::eFragmentShader,
                vk::ImageAspectFlagBits::eColor
            );
        }
    );
}

void VulkanDemoApp::createTextureImageView() {
    mTextureImageView = createImageView(
        mTextureImage, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor
    );
}

void VulkanDemoApp::createTextureSampler() {
    const vk::PhysicalDeviceProperties properties { mDevicePhysical.getProperties() };

    vk::SamplerCreateInfo samplerInfo {};
    samplerInfo.magFilter = vk::Filter::eLinear; // when ratio fragments:texels is high
    samplerInfo.minFilter = vk::Filter::eLinear; // when ratio fragments:texels is low
                                                 // (also resolved with anisotropic
                                                 // filtering)
    samplerInfo.mipmapMode = vk::SamplerMipmapMode::eLinear;
    samplerInfo.addressModeU = vk::SamplerAddressMode::eRepeat; // tile along X axis
    samplerInfo.addressModeV = vk::SamplerAddressMode::eRepeat; // tile along Y axis
    samplerInfo.addressModeW = vk::SamplerAddressMode::eRepeat; // tile along Z axis
    samplerInfo.anisotropyEnable = vk::True; // take extra samples according to projected
                                             // texture shape at pixel to reduce
                                             // undersampling
    samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy; // no. of samples
                                                                        // used for
                                                                        // anisotropy
                                                                        // filter
    samplerInfo.compareEnable = vk::False; // relevant for % closer filtering
    samplerInfo.compareOp = vk::CompareOp::eAlways; // relevant for % closer filtering
    samplerInfo.borderColor = vk::BorderColor::eIntOpaqueBlack; // beyond [0,1) in border-
                                                                // clamped address mode,
                                                                // return black
    samplerInfo.unnormalizedCoordinates = vk::False; // we want our texture addresses in
                                                     // [0, 1), not [0, texDimension)
    samplerInfo.mipmapMode = vk::SamplerMipmapMode::eLinear; // unused for time being
    samplerInfo.mipLodBias = 0.f; // unused for time being
    samplerInfo.minLod = 0.f; // unused for time being
    samplerInfo.maxLod = 0.f; // unused for time being

    // Actually create our texture sampler now
    mTextureSampler = vk::raii::Sampler { mDeviceLogical, samplerInfo };
}

void VulkanDemoApp::loadModel() {
    Assimp::Importer importer {};
    const aiScene* scene { importer.ReadFile(
        (kModelDirectory + "/" + kModelFile).c_str(),
        aiProcess_Triangulate
    ) };

    // guard: exit if we attempt to load an invalid scene
    if(!scene) {
        throw std::runtime_error("Failed to load model file!");
    }
    if(!scene->mRootNode) {
        throw std::runtime_error("Scene has no root node");
    }
    if(!scene->mNumMeshes) {
        throw std::runtime_error("Scene has no meshes");
    }
    if(!scene->mNumMaterials) {
        throw std::runtime_error("Scene has no materials");
    }
    std::cout << "Succeeded in loading model!\n";

    // assume simple model with one mesh
    const aiMesh* mesh { scene->mMeshes[0] };
    if(!mesh) {
        throw std::runtime_error("Scene has no meshes");
    }

    // ... and one texture
    aiString texturePath;
    scene->mMaterials[mesh->mMaterialIndex]->GetTexture(
        aiTextureType::aiTextureType_DIFFUSE,
        0,
        &texturePath
    );
    if(texturePath.Empty()) {
        throw std::runtime_error("Scene has no textures");
    }

    // store vertices and indices
    for(auto i { 0 }; i < mesh->mNumVertices; ++i) {
        const Vertex vertex {
            .mPosition {
                mesh->mVertices[i].x,
                mesh->mVertices[i].y,
                mesh->mVertices[i].z,
            },
            .mColor { 1.f, 1.f, 1.f },
            .mTexCoord {
                // '0' for the 0th UV channel
                mesh->mTextureCoords[0][i].x,
                mesh->mTextureCoords[0][i].y
            },
        };
        mVertices.push_back(vertex);
    }
    for(auto i { 0 }; i < mesh->mNumFaces; ++i) {
        mIndices.push_back(mesh->mFaces[i].mIndices[0]);
        mIndices.push_back(mesh->mFaces[i].mIndices[1]);
        mIndices.push_back(mesh->mFaces[i].mIndices[2]);
    }

    // explicitly create texture here
    std::cout << "Texture image specified: " << texturePath.C_Str() << "\n";
    createTextureImage(
        kModelDirectory + "/" + texturePath.C_Str()
    );
}

void VulkanDemoApp::createVertexBuffer() {
    // create buffer and buffer memory for transferring vertex data
    const vk::DeviceSize bufferSize {
        sizeof(mVertices[0]) * mVertices.size()
    };
    auto [stagingBuffer, stagingBufferMemory] = createBuffer(
        bufferSize,
        vk::BufferUsageFlagBits::eTransferSrc,
        (
            vk::MemoryPropertyFlagBits::eHostVisible
            | vk::MemoryPropertyFlagBits::eHostCoherent
        )
    );

    // associate some region of CPU memory with GPU memory which the GPU
    // can directly access
    //
    // any reads/writes to this region of memory are now visible to the GPU
    void* dataStaging = stagingBufferMemory.mapMemory(
        0 /* offset */, bufferSize /* size */
    );

    // copy over our triangle vertex data to this GPU accessible memory
    memcpy(dataStaging, mVertices.data(), bufferSize);

    // free this region of CPU memory
    //
    // (guarantee that host memory is written to before the unmap using
    // memory property `vk::MemoryPropertyFlagBits::eHostCoherent`, or by
    // calling `vk::raii::Device::flushMappedMemoryRanges` and then
    // `vk::raii::Device::invalidateMappedMemoryRanges`)
    stagingBufferMemory.unmapMemory();

    std::tie(mVertexBuffer, mVertexBufferMemory) = createBuffer(
        bufferSize,
        (
            vk::BufferUsageFlagBits::eVertexBuffer
            | vk::BufferUsageFlagBits::eTransferDst
        ),
        // memory inaccessible to the CPU, but allows for faster reads on
        // the GPU itself
        vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    copyBuffer(stagingBuffer, mVertexBuffer, bufferSize);
}

void VulkanDemoApp::createIndexBuffer() {
    const vk::DeviceSize bufferSize {
        sizeof(mIndices[0]) * mIndices.size()
    };
    auto [stagingBuffer, stagingBufferMemory] = createBuffer (
        bufferSize,
        vk::BufferUsageFlagBits::eTransferSrc,
        (
            vk::MemoryPropertyFlagBits::eHostVisible
            | vk::MemoryPropertyFlagBits::eHostCoherent
        )
    );

    void* data { stagingBufferMemory.mapMemory(0, bufferSize) };
    memcpy(data, mIndices.data(), static_cast<std::size_t>(bufferSize));
    stagingBufferMemory.unmapMemory();

    std::tie(mIndexBuffer, mIndexBufferMemory) = createBuffer(
        bufferSize,
        (
            vk::BufferUsageFlagBits::eIndexBuffer
            | vk::BufferUsageFlagBits::eTransferDst
        ),
        vk::MemoryPropertyFlagBits::eDeviceLocal
    );

    copyBuffer(stagingBuffer, mIndexBuffer, bufferSize);
}

void VulkanDemoApp::createUniformBuffers() {
    // create one uniform buffer per expected frame-in-flight
    for(std::size_t i { 0 }; i < kMaxFramesInFlight; ++i) {
        const vk::DeviceSize bufferSize { sizeof(ModelViewProjection) };
        auto [buffer, bufferMem] = createBuffer(
            bufferSize,
            vk::BufferUsageFlagBits::eUniformBuffer,
            (
                vk::MemoryPropertyFlagBits::eHostVisible
                | vk::MemoryPropertyFlagBits::eHostCoherent
            )
        );
        mUniformBuffers.emplace_back(std::move(buffer));
        mUniformBuffersMemory.emplace_back(std::move(bufferMem));
        mUniformBuffersMapped.emplace_back(
            mUniformBuffersMemory.back().mapMemory(0, bufferSize)
        );
    }
}

void VulkanDemoApp::createDescriptorPool() {
    // which descriptor types our sets will contain, and how many
    std::array<vk::DescriptorPoolSize, 2> poolSizes {};
    // space for uniform buffer
    poolSizes[0].type = vk::DescriptorType::eUniformBuffer;
    poolSizes[0].descriptorCount = kMaxFramesInFlight;
    // space for combined image sampler
    poolSizes[1].type = vk::DescriptorType::eCombinedImageSampler;
    poolSizes[1].descriptorCount = kMaxFramesInFlight;

    vk::DescriptorPoolCreateInfo poolInfo {};
    // whether  or not individual descriptor sets can be freed
    poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
    poolInfo.maxSets = kMaxFramesInFlight;
    poolInfo.poolSizeCount = poolSizes.size();
    poolInfo.pPoolSizes = poolSizes.data();

    mDescriptorPool = vk::raii::DescriptorPool { mDeviceLogical, poolInfo };
}

void VulkanDemoApp::createDescriptorSets() {
    // specify that we want to create one descriptor set per frame in flight
    const std::vector<vk::DescriptorSetLayout> layouts {
        kMaxFramesInFlight, *mDescriptorSetLayout
    };
    vk::DescriptorSetAllocateInfo allocateInfo {};
    allocateInfo.descriptorPool = mDescriptorPool;
    allocateInfo.descriptorSetCount = layouts.size();
    allocateInfo.pSetLayouts = layouts.data();

    // allocate sets, then configure each descriptor within each set
    mDescriptorSets = mDeviceLogical.allocateDescriptorSets(allocateInfo);
    for(std::size_t i { 0 }; i < kMaxFramesInFlight; ++i) {
        // descriptor for our MVP uniform
        vk::DescriptorBufferInfo bufferInfo {};
        bufferInfo.buffer = mUniformBuffers[i]; // which uniform buffer this descriptor
                                                // relates to
        bufferInfo.offset = 0;
        bufferInfo.range = sizeof(ModelViewProjection);

        // descriptor for combined image and sampler
        vk::DescriptorImageInfo imageInfo {};
        imageInfo.sampler = mTextureSampler;
        imageInfo.imageView = mTextureImageView;
        imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;

        // we configure the set by calling `vk::raii::Device::updateDescriptorSets`,
        // giving `vk::WriteDescriptorSet` as argument
        std::array<vk::WriteDescriptorSet, 2> descriptorWrites {};
        // MVP uniform
        descriptorWrites[0].dstSet = mDescriptorSets[i];
        descriptorWrites[0].dstBinding = 0;
        descriptorWrites[0].dstArrayElement = 0;
        descriptorWrites[0].descriptorCount = 1;
        descriptorWrites[0].descriptorType = vk::DescriptorType::eUniformBuffer;
        descriptorWrites[0].pBufferInfo = &bufferInfo;
        // combined image sampler
        descriptorWrites[1].dstSet = mDescriptorSets[i];
        descriptorWrites[1].dstBinding = 1;
        descriptorWrites[1].dstArrayElement = 0;
        descriptorWrites[1].descriptorCount = 1;
        descriptorWrites[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
        descriptorWrites[1].pImageInfo = &imageInfo;

        // make the device update our descriptor sets
        mDeviceLogical.updateDescriptorSets(descriptorWrites, {});
    }
}

void VulkanDemoApp::createSyncObjects() {
    assert(
        mSemaphoresPresentComplete.empty()
        && mSemaphoresRenderFinish.empty()
        && mFencesFrameInFlight.empty()
        && "Frame synchronization primitives have already been allocated"
    );

    // we need as many frame sync primitives as we have command buffers
    for(std::size_t i { 0 }; i < kMaxFramesInFlight; ++i) {
        mSemaphoresPresentComplete.push_back({
            mDeviceLogical, vk::SemaphoreCreateInfo {}
        });
        mFencesFrameInFlight.push_back({
            mDeviceLogical,
            vk::FenceCreateInfo { vk::FenceCreateFlagBits::eSignaled }
        });
    }

    // we need a semaphore to inform us when presentation swap has been finished
    // for each image in the swap chain
    for(std::size_t i { 0 }; i < mSwapChainImages.size(); ++i) {
        mSemaphoresRenderFinish.push_back({
            mDeviceLogical, vk::SemaphoreCreateInfo{}
        });
    }
}

void VulkanDemoApp::recordCommandBuffer(uint32_t imageIndex)  {
    auto& commandBuffer { mCommandBuffers[mCurrentFrameIndex] };
    auto& descriptorSet { mDescriptorSets[mCurrentFrameIndex] };
    // start recording commands
    commandBuffer.begin({});

    // tell vulkan what kind of image we'll want to allocate for this
    // rendering pass
    recordImageLayoutTransition(
        commandBuffer,
        mSwapChainImages[imageIndex],
        vk::ImageLayout::eUndefined,
        vk::ImageLayout::eColorAttachmentOptimal,
        {},
        vk::AccessFlagBits2::eColorAttachmentWrite,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::ImageAspectFlagBits::eColor
    );
    recordImageLayoutTransition(
        commandBuffer,
        mDepthImages[imageIndex],
        vk::ImageLayout::eUndefined,
        (UsesStencil(mDepthImageFormat)?
            vk::ImageLayout::eDepthStencilAttachmentOptimal
            :vk::ImageLayout::eDepthAttachmentOptimal
        ),
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
        (
            vk::PipelineStageFlagBits2::eEarlyFragmentTests
            | vk::PipelineStageFlagBits2::eLateFragmentTests
        ),
        (
            vk::PipelineStageFlagBits2::eEarlyFragmentTests
            | vk::PipelineStageFlagBits2::eLateFragmentTests
        ),
        (
            vk::ImageAspectFlagBits::eDepth
            | ((UsesStencil(mDepthImageFormat))?
                vk::ImageAspectFlagBits::eStencil
                : vk::ImageAspectFlagBits::eNone
            )
        )
    );

    // set up the color and depth attachments
    const vk::ClearValue clearColor { vk::ClearColorValue{
        0.f, 0.f, 0.f, 1.f
    } };
    const vk::ClearValue clearDepth { vk::ClearDepthStencilValue {
        1.f, // depth clear value
        0,   // stencil clear value
    } };
    vk::RenderingAttachmentInfo colorAttachmentInfo {};
    // which image view will be rendered to
    colorAttachmentInfo.imageView = mSwapChainImageViews[imageIndex];
    // the layout the attachment is expected to be in
    colorAttachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
    // clear the image before rendering
    colorAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
    // push new values to image after rendering
    colorAttachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
    // the color used to clear the image
    colorAttachmentInfo.clearValue = clearColor;
    vk::RenderingAttachmentInfo depthStencilAttachmentInfo {};
    depthStencilAttachmentInfo.imageView = mDepthImageViews[imageIndex];
    depthStencilAttachmentInfo.imageLayout = (UsesStencil(mDepthImageFormat)?
        vk::ImageLayout::eDepthStencilAttachmentOptimal
        : vk::ImageLayout::eDepthAttachmentOptimal
    );
    depthStencilAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
    depthStencilAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
    depthStencilAttachmentInfo.clearValue = clearDepth;

    // define rendering info, such as size of the render area
    vk::RenderingInfo renderingInfo {};
    renderingInfo.renderArea = vk::Rect2D {
        {0, 0}, // offset
        mSwapChainExtent // extent
    };
    renderingInfo.layerCount = 1;
    renderingInfo.colorAttachmentCount = 1;
    renderingInfo.pColorAttachments = &colorAttachmentInfo;
    renderingInfo.pDepthAttachment = &depthStencilAttachmentInfo;

    // *actually* do rendering
    commandBuffer.beginRendering(renderingInfo);
    commandBuffer.bindPipeline(
        vk::PipelineBindPoint::eGraphics,
        *mGraphicsPipeline
    );
    commandBuffer.bindVertexBuffers(
        0,// offset into the bindings
        *mVertexBuffer, // array of buffers to bind
        {0} // byte offset to start of vertex data
    );
    commandBuffer.bindIndexBuffer(
        *mIndexBuffer, // buffer
        0, // offset to face data for this mesh
        vk::IndexTypeValue<decltype(mIndices)::value_type>::value // 16 or 32 bits
    );
    commandBuffer.setViewport(0, vk::Viewport(
        0.f,                                          // start x
        static_cast<float>(mSwapChainExtent.height),  // start y
        static_cast<float>(mSwapChainExtent.width),   // width
        -static_cast<float>(mSwapChainExtent.height), // height
        0.f,                                          // min depth
        1.f                                           // max depth
    ));
    commandBuffer.setScissor(0, vk::Rect2D(
        vk::Offset2D(0, 0),
        mSwapChainExtent
    ));
    commandBuffer.bindDescriptorSets(
        vk::PipelineBindPoint::eGraphics, // descriptor sets are usable beyond graphics
                                          // pipelines.
                                          //
        mPipelineLayout,                  // layout that the descriptors are based on
                                          //
        0,                                // index of the first descriptor set
                                          //
        *descriptorSet,                   // array containing descriptor sets to bind
                                          //
        nullptr                           // array of offsets to dynamic descriptors(?)
    );
    commandBuffer.drawIndexed(
        static_cast<uint32_t>(mIndices.size()), // index count
        1, // no. of instances
        0, // offset of first index
        0, // offset of first vertex
        0  // offset of first instance
    );
    commandBuffer.endRendering();

    // optimize image layout for presentation to the screen
    recordImageLayoutTransition(
        commandBuffer,
        mSwapChainImages[imageIndex],
        vk::ImageLayout::eColorAttachmentOptimal, // src layout
        vk::ImageLayout::ePresentSrcKHR, // dst layout
        vk::AccessFlagBits2::eColorAttachmentWrite,
        {},
        vk::PipelineStageFlagBits2::eColorAttachmentOutput,
        vk::PipelineStageFlagBits2::eBottomOfPipe,
        vk::ImageAspectFlagBits::eColor
    );

    // end recording of GPU commands to buffer
    commandBuffer.end();
}

void VulkanDemoApp::recordImageLayoutTransition(
    const vk::raii::CommandBuffer& commandBuffer,
    const vk::Image& image,
    vk::ImageLayout oldLayout,
    vk::ImageLayout newLayout,
    vk::AccessFlags2 srcAccessMask,
    vk::AccessFlags2 dstAccessMask,
    vk::PipelineStageFlags2 srcStageMask,
    vk::PipelineStageFlags2 dstStageMask,
    vk::ImageAspectFlags imageAspectFlags
) {
    vk::ImageMemoryBarrier2 barrier {};
    barrier.srcStageMask = srcStageMask;
    barrier.srcAccessMask = srcAccessMask;
    barrier.dstStageMask = dstStageMask;
    barrier.dstAccessMask = dstAccessMask;
    barrier.oldLayout = oldLayout;
    barrier.newLayout = newLayout;
    barrier.srcQueueFamilyIndex = vk::QueueFamilyIgnored;
    barrier.dstQueueFamilyIndex = vk::QueueFamilyIgnored;
    barrier.image = image;
    barrier.subresourceRange.aspectMask = imageAspectFlags;
    barrier.subresourceRange.baseMipLevel = 0;
    barrier.subresourceRange.levelCount = 1;
    barrier.subresourceRange.baseArrayLayer = 0;
    barrier.subresourceRange.layerCount = 1;

    vk::DependencyInfo dependencyInfo {};
    dependencyInfo.dependencyFlags = {};
    dependencyInfo.imageMemoryBarrierCount = 1;
    dependencyInfo.pImageMemoryBarriers = &barrier;

    commandBuffer.pipelineBarrier2(dependencyInfo);
}

void VulkanDemoApp::executeOneTimeCommands(std::function<void (const vk::raii::CommandBuffer &)> commands) {
    // create command buffer
    vk::CommandBufferAllocateInfo allocInfo {};
    allocInfo.commandPool = mCommandPool;
    allocInfo.level = vk::CommandBufferLevel::ePrimary;
    allocInfo.commandBufferCount = 1;
    vk::raii::CommandBuffer commandBuffer { std::move(
        vk::raii::CommandBuffers(mDeviceLogical, allocInfo).front()
    ) };

    // begin recording of commands
    vk::CommandBufferBeginInfo beginInfo {};
    beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
    commandBuffer.begin(beginInfo);

    // call user command writer
    commands(commandBuffer);

    // end recording and submit queued commands
    commandBuffer.end();
    vk::SubmitInfo submitInfo {};
    submitInfo.commandBufferCount = 1;
    submitInfo.pCommandBuffers = &*commandBuffer;
    mGraphicsQueue.submit(submitInfo, nullptr);
    mGraphicsQueue.waitIdle();
}

void VulkanDemoApp::updateUniformBuffer(uint32_t currentFrame) {
    // measure how much time has elapsed since the start of the application
    static const auto startTime {
        std::chrono::high_resolution_clock::now()
    };
    const auto currentTime { std::chrono::high_resolution_clock::now() };
    const float elapsedTimeSecs {
        std::chrono::duration<float, std::chrono::seconds::period>(
            currentTime - startTime
        ).count()
    };

    // prepare a new MVP object for the current time
    const ModelViewProjection modelViewProjection {
        // rotate model by how much time has elapsed thus far
        .mModel { glm::rotate(
            glm::mat4 { 1.f },                    // base transform
            elapsedTimeSecs * glm::radians(90.f), // rotation (in radians)
            glm::vec3 { 0.f, 1.f, 0.f }           // rotation axis (Y)
        ) },

        // position camera diagonally above triangle, pointing at its center
        .mView { glm::lookAt(
            glm::vec3 { 2.f, 2.f, 2.f }, // camera position
            glm::vec3 { 0.f, 0.f, 0.f }, // target
            glm::vec3 { 0.f, 1.f, 0.f }  // up axis
        ) },

        // use rectilinear/frustum projection
        .mProjection { glm::perspective(
            glm::radians(45.f),                                 // FOV
            static_cast<float>(mSwapChainExtent.width)
                / static_cast<float>(mSwapChainExtent.height),  // aspect ratio
            0.1f,                                               // near plane
            10.f                                                // far plane
        ) },
    };

    // copy over our newly prepared MVP to this frame's uniform buffer
    memcpy(
        mUniformBuffersMapped[currentFrame],
        &modelViewProjection,
        sizeof(modelViewProjection)
    );
}

void VulkanDemoApp::pickPhysicalDevice() {
    const std::vector<const char*> requiredDeviceExtensions {
        vk::KHRSwapchainExtensionName, // ability to present images to the screen
    };
    const auto physicalDevices { mInstance.enumeratePhysicalDevices() };
    if(physicalDevices.empty()) {
        throw std::runtime_error("failed to find GPUs with Vulkan support!");
    }

    // use an ordered map to sort candidates by increasing score, then
    // pick the device with the highest score
    std::multimap<int, vk::raii::PhysicalDevice> candidates {};
    for(const auto& device: physicalDevices) {

        const auto deviceProperties { device.getProperties() };
        const auto deviceFeatures { device.getFeatures() };

        std::cout << "Checking device " << deviceProperties.deviceName << "\n";

        // guard: ensure our Vulkan API version is supported
        const bool supportsVulkan1_3 {
            deviceProperties.apiVersion >= vk::ApiVersion13
        };
        if(!supportsVulkan1_3) {
            std::cout << "\tDoes not support Vulkan 1.3 API\n";
            continue;
        }
        std::cout << "\tSupports Vulkan 1.3 API\n";

        // guard: ensure graphics work queues are supported
        const auto queueFamilies { device.getQueueFamilyProperties() };
        const bool supportsGraphics {
            std::find_if(
                queueFamilies.cbegin(), queueFamilies.cend(),
                [](const auto& queueFamily) {
                    return !!(queueFamily.queueFlags & vk::QueueFlagBits::eGraphics);
                }
            ) != queueFamilies.cend()
        };
        if(!supportsGraphics) {
            std::cout << "\tDoes not support graphics work\n";
            continue;
        }
        std::cout << "\tSupports graphics work\n";

        // guard: ensure required extensions are available
        const auto availableExtensions { device.enumerateDeviceExtensionProperties() };
        const bool supportsRequiredExtensions { [&](){
            for(const auto& extension: requiredDeviceExtensions) {
                const bool isUnsupported {
                    std::find_if(availableExtensions.cbegin(), availableExtensions.cend(),
                        [&](const auto& availableExtension) {
                            return std::string{ availableExtension.extensionName } == extension;
                        }
                    ) == availableExtensions.cend()
                };
                if(isUnsupported) { return false; }
            }
            return true;
        } () };
        if(!supportsRequiredExtensions) {
            std::cout << "\tDoes not support required extensions\n";
            continue;
        }
        std::cout << "\tSupports required extensions\n";

        // guard: ensure that sampler anisotropy is an available feature
        const bool supportsSamplerAnisotropy {
            static_cast<bool>(deviceFeatures.samplerAnisotropy)
        };
        if(!supportsSamplerAnisotropy) {
            std::cout << "\tDoes not support sampler anisotropy\n";
            continue;
        }
        std::cout << "\tSupports sampler anisotropy\n";

        // checkpoint: basic requirements met; score and add to candidate list

        // compute device score relative to other devices
        uint32_t score { 0 };
        // discrete GPUs are better
        if(deviceProperties.deviceType == vk::PhysicalDeviceType::eDiscreteGpu) {
            score += 1000;
        }
        // more texture memory is better
        score += deviceProperties.limits.maxImageDimension2D;

        candidates.insert(std::make_pair(score, device));
    }

    if(candidates.empty()) {
        throw std::runtime_error("failed to find a suitable GPU!");
    }

    std::cout << "Device "
        << candidates.rbegin()->second.getProperties().deviceName
        << " chosen.\n";
    mDevicePhysical = candidates.rbegin()->second;
}

void VulkanDemoApp::createLogicalDevice() {
    const std::vector<vk::QueueFamilyProperties> queueFamilyProperties {
        mDevicePhysical.getQueueFamilyProperties()
    };

    // specify that we want to create a graphics command queue
    uint32_t potentialGraphicsQueueIndex { static_cast<uint32_t>(~0) };
    for(auto i { 0 }; i < queueFamilyProperties.size(); ++i) {
        const auto& queue { queueFamilyProperties[i] };
        const bool supportsGraphics {
            !!(queue.queueFlags & vk::QueueFlagBits::eGraphics)
        };
        const bool supportsPresent { static_cast<bool>(
            mDevicePhysical.getSurfaceSupportKHR(i, *mSurface)
        ) };
        if(supportsGraphics && supportsPresent) {
            potentialGraphicsQueueIndex = i;
            break;
        }
    }

    // guard: We actually found a graphics queue that supports all the features we
    // need
    if(potentialGraphicsQueueIndex == ~0) {
        throw std::runtime_error(
            "Could not find a queue for graphics and present -> terminating"
        );
    }

    mDevicePhysicalGraphicsQueueIndex = potentialGraphicsQueueIndex;
    const std::array<float, 1> queuePriorities {
        1.f,
    };
    const vk::DeviceQueueCreateInfo deviceQueueCreateInfo {
        {}, // flags
        mDevicePhysicalGraphicsQueueIndex, // queue index
        1,
        queuePriorities.data()
    };

    // NOTE: In future -- just use default constructor, then modify whichever
    // fields I want *afterwards*.  Specifying which fields I'd like to customize
    // at construction appears to be unreasonable here.
    //
    // specify which vulkan features we'd like to use
    const vk::StructureChain<
        vk::PhysicalDeviceFeatures2,
        vk::PhysicalDeviceVulkan11Features,
        vk::PhysicalDeviceVulkan13Features,
        vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT
    > featureChain {
        {{
            {}, {}, {}, {}, {}, {}, {}, {},
            {}, {}, {}, {}, {}, {}, {}, {},
            {}, {}, {}, true, // sampler anisotropy
        }, nullptr},
        vk::PhysicalDeviceVulkan11Features {
            {}, {}, {}, {}, {}, {}, {}, {}, {}, {}, {},
            true, // shader draw parameters
            {}
        },
        vk::PhysicalDeviceVulkan13Features {
            {}, {}, {}, {}, {}, {}, {}, {}, {},
            true, // synchronization 2
            {}, {},
            true, // dynamic rendering
            {}, {}, {}
        },
        vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT {
            true // extended dynamic state
        },
    };

    // specify which hardware extensions that we'd like our device to use
    std::vector<const char*> requiredDeviceExtensions {
        vk::KHRSwapchainExtensionName,
    };

    vk::DeviceCreateInfo deviceCreateInfo {
        {},
        1,
        &deviceQueueCreateInfo,
        {},
        {},
        static_cast<uint32_t>(requiredDeviceExtensions.size()),
        requiredDeviceExtensions.data(),
        {},
        featureChain.get<vk::PhysicalDeviceFeatures2>(),
    };

    mDeviceLogical = vk::raii::Device{ mDevicePhysical, deviceCreateInfo };

    mGraphicsQueue = vk::raii::Queue {
        mDeviceLogical,
        mDevicePhysicalGraphicsQueueIndex,
        0, // The index of the only queue we've created for our logical device
    };
}

void VulkanDemoApp::initWindow() {
    const bool init { SDL_Init(SDL_INIT_VIDEO) };
    assert(init && "Could not initialize SDL3 library");
    mpSDLWindow = SDL_CreateWindow(
        "Texture Mapping",
        kWindowWidth, kWindowHeight,
        SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY
    );
}

void VulkanDemoApp::mainLoop() {
    bool shouldExit { false };
    while(true) {
        // check if we need to exit, then exit if necessary
        SDL_Event event {};
        while(SDL_PollEvent(&event)) {
            switch(event.type) {
                case SDL_EVENT_QUIT:
                    shouldExit = true;
                    break;

                // inform renderer when resize takes place
                case SDL_EVENT_DISPLAY_CONTENT_SCALE_CHANGED:
                case SDL_EVENT_WINDOW_RESIZED:
                    mFramebufferResized = true;
                    break;

                default:
                    break;
            }
        }
        if(shouldExit) {
            break;
        }

        drawFrame();
    }

    // wait for all device operations to finish before exiting
    mDeviceLogical.waitIdle();
}

void VulkanDemoApp::cleanup() {
    cleanupSwapChain();
    SDL_DestroyWindow(mpSDLWindow);
    SDL_Quit();
}

void VulkanDemoApp::cleanupSwapChain() {
    mSwapChainImageViews.clear();
    mSwapChain = nullptr;
}

void VulkanDemoApp::cleanupDepthResources() {
    mDepthImageViews.clear();
    mDepthImageMemory.clear();
    mDepthImages.clear();
}

void VulkanDemoApp::drawFrame() {
    // await the signaling of the fence, indicating that the command
    // commands from the last batch of work have been processed, and
    // the buffer can be safely overwritten.
    const auto fenceResult { mDeviceLogical.waitForFences(
        *mFencesFrameInFlight[mCurrentFrameIndex],
        vk::True,
        UINT64_MAX
    ) };
    if(fenceResult != vk::Result::eSuccess) {
        throw std::runtime_error("Failed to wait for fence!");
    }

    // acquire the next target image in the swap chain, recreating it if necessary
    const auto [result, imageIndex] = mSwapChain.acquireNextImage(
        UINT64_MAX,
        *mSemaphoresPresentComplete[mCurrentFrameIndex],
        nullptr
    );

    // recreate the swapchain only if rendering to the acquired image is simply
    // not possible
    if(result == vk::Result::eErrorOutOfDateKHR) {
        recreateSwapChain();
        return;
    }

    // throw an error if we haven't gotten an expected success state
    if(result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR) {
        assert(
            (result == vk::Result::eTimeout || result == vk::Result::eNotReady)
            && "vk::raii::SwapchainKHR::acquireNextImage() returned an unexpected value."
        );
        throw std::runtime_error("failed to acquire swap chain image!");
    }

    // reset fence to unsignaled, indicating that it is unsafe for any
    // thread to write to the command buffer for the time being.
    //
    // delayed until we know for certain we'll be writing to this command buffer,
    // otherwise we might lock off this command buffer permanently
    mDeviceLogical.resetFences(*mFencesFrameInFlight[mCurrentFrameIndex]);

    // update current frame info and queue rendering commands
    mCommandBuffers[mCurrentFrameIndex].reset();
    updateUniformBuffer(mCurrentFrameIndex);
    recordCommandBuffer(imageIndex);

    // customize queue synchronization and submission.
    const vk::PipelineStageFlags waitDestinationStageMask {
        vk::PipelineStageFlagBits::eColorAttachmentOutput
    };
    vk::SubmitInfo submitInfo {};
    submitInfo.waitSemaphoreCount = 1;
    // Get wrapped resource reference, then its address
    submitInfo.pWaitSemaphores = &*mSemaphoresPresentComplete[mCurrentFrameIndex];
    // Wait for writing colors to the image until last round is complete
    submitInfo.pWaitDstStageMask = &waitDestinationStageMask;
    submitInfo.commandBufferCount = 1;
    // Get wrapped resource reference, then its address
    submitInfo.pCommandBuffers = &*mCommandBuffers[mCurrentFrameIndex];
    submitInfo.signalSemaphoreCount = 1;
    submitInfo.pSignalSemaphores = &*mSemaphoresRenderFinish[imageIndex];

    // push work to the GPU, signaling the DrawComplete fence once the command
    // buffer becomes available again.
    mGraphicsQueue.submit(submitInfo, *mFencesFrameInFlight[mCurrentFrameIndex]);

    // set up presentation configuration, controlling how the image eventually
    // shows up on screen
    vk::PresentInfoKHR presentInfoKHR {};
    presentInfoKHR.waitSemaphoreCount = 1;
    // wait for this semaphore before attempting to present
    presentInfoKHR.pWaitSemaphores = &*mSemaphoresRenderFinish[imageIndex];
    presentInfoKHR.swapchainCount = 1;
    presentInfoKHR.pSwapchains = &*mSwapChain;
    presentInfoKHR.pImageIndices = &imageIndex;

    const auto presentationSucceeded { mGraphicsQueue.presentKHR(presentInfoKHR) };
    if(
        presentationSucceeded == vk::Result::eSuboptimalKHR
        || presentationSucceeded == vk::Result::eErrorOutOfDateKHR
        || mFramebufferResized
    ) {
        mFramebufferResized = false;
        recreateSwapChain();
    } else {

    }

    mCurrentFrameIndex = (1 + mCurrentFrameIndex) % kMaxFramesInFlight;
}

vk::SurfaceFormatKHR VulkanDemoApp::ChooseSwapSurfaceFormat(
    const std::vector<vk::SurfaceFormatKHR>& availableFormats
) {
    assert(!availableFormats.empty());

    constexpr vk::SurfaceFormatKHR desiredFormat {
        vk::Format::eB8G8R8A8Srgb,
        vk::ColorSpaceKHR::eSrgbNonlinear,
    };
    const auto selectedFormat { std::find(
        availableFormats.cbegin(), availableFormats.cend(),
        desiredFormat
    ) };

    // guard: our top choice isn't present, return whatever
    if(selectedFormat == availableFormats.cend()) {
        return availableFormats[0];
    }

    // return our top choice
    return desiredFormat;
}

vk::PresentModeKHR VulkanDemoApp::ChooseSwapPresentMode(const std::vector<vk::PresentModeKHR>& availableModes) {
    const auto supportsFIFO {
        std::find(availableModes.cbegin(), availableModes.cend(),
            vk::PresentModeKHR::eFifo
        ) != availableModes.cend()
    };
    assert(supportsFIFO && "This device doesn't support our baseline present mode FIFO");

    const auto supportsMailbox {
        std::find(availableModes.cbegin(), availableModes.cend(),
            vk::PresentModeKHR::eMailbox
        ) != availableModes.cend()
    };

    return supportsMailbox? vk::PresentModeKHR::eMailbox: vk::PresentModeKHR::eFifo;
}

vk::Format VulkanDemoApp::findSupportedFormat(
    const std::vector<vk::Format> &candidates,
    vk::ImageTiling tiling,
    vk::FormatFeatureFlags features
) {
    for(const auto format: candidates) {
        const vk::FormatProperties props { mDevicePhysical.getFormatProperties(format) };
        if(
            (
                tiling == vk::ImageTiling::eLinear
                && (props.linearTilingFeatures&features) == features
            ) || (
                tiling == vk::ImageTiling::eOptimal
                && (props.optimalTilingFeatures&features) == features
            )
        ) {
            return format;
        }
    }

    throw std::runtime_error("Failed to find supported format!");
}

vk::Format VulkanDemoApp::findDepthFormat() {
    return findSupportedFormat(
        {
            vk::Format::eD32SfloatS8Uint, // high resolution depth with stencil
            vk::Format::eD24UnormS8Uint,  // smaller depth, with stencil
            vk::Format::eD32Sfloat,       // high res depth but no stencil
        },
        vk::ImageTiling::eOptimal, // best for sampling, writing
        vk::FormatFeatureFlagBits::eDepthStencilAttachment // can be used as depth-
                                                           // stencil attachment
    );
}

vk::Extent2D VulkanDemoApp::chooseSwapExtent(const vk::SurfaceCapabilitiesKHR& capabilities) {
    // guard: allow the window manager to set our extent on our behalf, which is the
    // usual case and requires us to do nothing
    constexpr auto undefined { std::numeric_limits<uint32_t>::max() };
    if(capabilities.currentExtent.width != undefined) {
        return capabilities.currentExtent;
    }

    // window manager has told us to set our extent ourselves
    int width, height;
    SDL_GetWindowSizeInPixels(mpSDLWindow, &width, &height);

    return {
        std::clamp<uint32_t>(width, capabilities.minImageExtent.width, capabilities.maxImageExtent.width),
        std::clamp<uint32_t>(height, capabilities.minImageExtent.height, capabilities.maxImageExtent.height)
    };
}

uint32_t VulkanDemoApp::ChooseSwapMinImageCount(const vk::SurfaceCapabilitiesKHR& capabilities) {
    auto minImageCount { std::max(3u, capabilities.minImageCount) };
    if(
        (0 < capabilities.maxImageCount)
        && (capabilities.maxImageCount < minImageCount)
    ) {
        minImageCount = capabilities.maxImageCount;
    }
    return minImageCount;
}

std::vector<char> VulkanDemoApp::ReadFile(const std::string& filename) {
    std::ifstream file { filename, std::ios::ate | std::ios::binary };
    if(!file.is_open()) {
        throw std::runtime_error("failed to open file!");
    }

    // reserve capacity for as many bytes as present in the file
    std::vector<char> buffer(file.tellg());

    file.seekg(0, std::ios::beg);
    file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
    file.close();

    return buffer;
}

vk::raii::ShaderModule VulkanDemoApp::createShaderModule(const std::vector<char>& code) const {
    vk::ShaderModuleCreateInfo createInfo {};
    createInfo.codeSize = code.size();
    // vector's default allocator already makes sure that data satisfies
    // uint32_t alignment requirements, which makes this safe
    createInfo.pCode = reinterpret_cast<const uint32_t*>(code.data());

    return vk::raii::ShaderModule{ mDeviceLogical, createInfo};
}

uint32_t VulkanDemoApp::findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags memPropertyReqs) {
    const vk::PhysicalDeviceMemoryProperties memProperties {
        mDevicePhysical.getMemoryProperties()
    };
    for(uint32_t i { 0 }; i < memProperties.memoryTypeCount; ++i) {
        if(
            // not filtered out by the type filter
            typeFilter & (1<<i)
            // discovered properties match those required
            && (memProperties.memoryTypes[i].propertyFlags & memPropertyReqs)
        ) {
            return i;
        }
    }

    throw std::runtime_error("Failed to find a suitable memory type!");
}

std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> VulkanDemoApp::createBuffer(
    vk::DeviceSize size,
    vk::BufferUsageFlags usage,
    vk::MemoryPropertyFlags properties,
    vk::SharingMode sharingMode
) {
    // specify the allocated space, usage of the new buffer
    vk::BufferCreateInfo bufferInfo {};
    bufferInfo.size = size;
    bufferInfo.usage = usage;
    bufferInfo.sharingMode = sharingMode;

    // create a handle to the buffer
    vk::raii::Buffer buffer { mDeviceLogical, bufferInfo };

    // allocate memory to it
    const vk::MemoryRequirements memoryReqs {
        buffer.getMemoryRequirements()
    };
    vk::MemoryAllocateInfo memoryAllocateInfo {};
    memoryAllocateInfo.allocationSize = memoryReqs.size;
    memoryAllocateInfo.memoryTypeIndex = findMemoryType(
        memoryReqs.memoryTypeBits,
        properties
    );
    vk::raii::DeviceMemory bufferMemory { mDeviceLogical, memoryAllocateInfo };

    // associate the allocated memory with the buffer handle
    buffer.bindMemory(*bufferMemory, 0);

    // move and not copy, to avoid destruction of resources
    return { std::move(buffer), std::move(bufferMemory) };
}

std::pair<vk::raii::Image, vk::raii::DeviceMemory> VulkanDemoApp::createImage(
    uint32_t width,
    uint32_t height,
    vk::Format format,
    vk::ImageTiling tiling,
    vk::ImageUsageFlags usage,
    vk::MemoryPropertyFlags properties
) {
    // set up parameters for creating an image handle on the GPU device
    vk::ImageCreateInfo imageInfo {};
    imageInfo.imageType = vk::ImageType::e2D; // no. of dimensions sample coords take
    imageInfo.format = format;
    imageInfo.extent = vk::Extent3D { width, height, 1 };
    imageInfo.mipLevels = 1; 
    imageInfo.arrayLayers = 1;
    imageInfo.samples = vk::SampleCountFlagBits::e1;
    imageInfo.tiling = tiling;
    imageInfo.usage = usage;
    imageInfo.sharingMode = vk::SharingMode::eExclusive;

    // create handle to image buffer
    vk::raii::Image image { mDeviceLogical, imageInfo };

    // perform memory allocation backing the image
    const vk::MemoryRequirements memRequirements { image.getMemoryRequirements() };
    vk::MemoryAllocateInfo allocInfo {};
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = findMemoryType(
        memRequirements.memoryTypeBits, properties
    );
    vk::raii::DeviceMemory imageMemory {
        mDeviceLogical, allocInfo
    };

    // associate the image handle with the allocated memory
    image.bindMemory(imageMemory, 0);

    // return both the handle and its backing memory allocation
    return { std::move(image), std::move(imageMemory) };
}

void VulkanDemoApp::copyBuffer(
    vk::raii::Buffer& srcBuffer,
    vk::raii::Buffer& dstBuffer,
    vk::DeviceSize size
) {
    executeOneTimeCommands([&](const vk::raii::CommandBuffer& commandBuffer) {
        commandBuffer.copyBuffer(*srcBuffer, *dstBuffer, vk::BufferCopy(0, 0, size));
    } );
}

void VulkanDemoApp::copyBufferToImage(
    const vk::raii::CommandBuffer &commandBuffer,
    const vk::raii::Buffer &buffer,
    const vk::raii::Image &image,
    uint32_t width, uint32_t height
) {
    // specify which region of the generic buffer ought to be copied over to the image
    // buffer
    vk::BufferImageCopy region {};
    region.bufferOffset = 0;
    // specifying 0 for both row length and image height indicates that pixels are tightly
    // packed
    region.bufferRowLength = 0;
    region.bufferImageHeight = 0;
    region.imageSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
    region.imageSubresource.mipLevel = 0;
    region.imageSubresource.baseArrayLayer = 0;
    region.imageSubresource.layerCount = 1;
    region.imageOffset = vk::Offset3D { 0, 0, 0 };
    region.imageExtent = vk::Extent3D { width, height, 1 };

    commandBuffer.copyBufferToImage(buffer,
        image,
        vk::ImageLayout::eTransferDstOptimal,
        region
    );
}

