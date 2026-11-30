#pragma once

#include <SDL3/SDL.h>
#include <vulkan/vulkan.h>
#include <vk_mem_alloc.h>
#include "GpuResources.hpp"
#include "GpuUniforms.hpp"
#include "RenderSettings.hpp"
#include "ShadowCascades.hpp"

struct ImDrawData;
#include "scene/Scene.hpp"
#include "scene/Camera.hpp"
#include <array>
#include <cstdint>
#include <vector>

class Renderer {
public:
    static void validateScene(const Scene& scene);

    Renderer(SDL_Window* window, const Scene& scene, bool enableUi = false);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Synchronizes in-flight draws; texture/UV/geometry edits still require a rebuild.
    void updateMaterialFactors(const Scene& scene);
    void beginUiFrame();
    void drawFrame(const Scene& scene, const Camera& camera, bool showGuides = true,
        const RenderSettings& settings = RenderSettings{}, ImDrawData* uiDrawData = nullptr);

private:
    static constexpr std::uint32_t maxFramesInFlight = 2;
    struct QueueFamilies {
        std::uint32_t graphics = UINT32_MAX;
        std::uint32_t present = UINT32_MAX;
        [[nodiscard]] bool complete() const { return graphics != UINT32_MAX && present != UINT32_MAX; }
    };

    void initializeUi();
    bool uiEnabled_ = false;
    bool uiInitialized_ = false;
    void createInstance();
    void createSurface();
    void pickPhysicalDevice();
    void createDevice();
    void createAllocator();
    GpuBuffer createBuffer(
    VkDeviceSize size,
    VkBufferUsageFlags usage,
    VmaMemoryUsage memoryUsage,
    VmaAllocationCreateFlags allocationFlags = 0
);
void destroyBuffer(GpuBuffer& buffer);
void copyBuffer(
    VkBuffer source,
    VkBuffer destination,
    VkDeviceSize size
);
GpuBuffer uploadBuffer(
    const void* data,
    VkDeviceSize size,
    VkBufferUsageFlags finalUsage
);
GpuBuffer createVertexBuffer(
    const void* vertexData,
    VkDeviceSize size
);
GpuBuffer createIndexBuffer(
    const void* indexData,
    VkDeviceSize size
);
GpuBuffer createUniformBuffer(
    VkDeviceSize size
);
void updateUniformBuffer(
    GpuBuffer& buffer,
    const void* data,
    VkDeviceSize size
);
void createUniformBuffers();
GpuMaterial createMaterial(
    const MaterialUniforms& material, const SceneMaterial& source, const Scene& scene
);
void createDescriptorSetLayouts();

void createDescriptorPool(std::size_t materialCount);
void createDescriptorSets();
GpuTexture createImage(
    uint32_t width,
    uint32_t height,
    uint32_t mipLevels,
    VkFormat format,
    VkImageUsageFlags usage,
    uint32_t arrayLayers = 1
);

void destroyImage(GpuTexture& texture);
void transitionImageLayout(
    VkImage image,
    VkImageLayout oldLayout,
    VkImageLayout newLayout,
    uint32_t mipLevels
);
void copyBufferToImage(
    VkBuffer buffer,
    VkImage image,
    uint32_t width,
    uint32_t height
);

GpuTexture uploadTexture(
    // Tightly packed RGBA8 pixels; normal and ORM maps ignore alpha.
    const void* pixelData,
    uint32_t width,
    uint32_t height,
    TextureSemantic semantic = TextureSemantic::Color,
    const SceneSampler& settings = SceneSampler{},
    int bits = 8
);
VkImageView createImageView(
    VkImage image,
    VkFormat format,
    uint32_t mipLevels
);
VkSampler createTextureSampler(
    uint32_t mipLevels, const SceneSampler& settings
);
void generateMipmaps(
    VkImage image,
    VkFormat imageFormat,
    int32_t width,
    int32_t height,
    uint32_t mipLevels
);
    void createSwapchain();
    void destroySwapchain();
    void destroyAllocator();
    void createRenderPass();
    void createDepthResources();
    void createPipeline();
    void createFramebuffers();
    void createPostProcess();
    void createShadowResources();
    void destroyShadowResources();
    void updateShadows(const Scene& scene, const Camera& camera, const RenderSettings& settings);
    void recordShadows(VkCommandBuffer buffer, const Scene& scene, const RenderSettings& settings);
    struct ShadowFrame {
        GpuTexture map;
        std::array<VkImageView, shadowCascadeCount> layerViews{};
        std::array<VkFramebuffer, shadowCascadeCount> framebuffers{};
        GpuBuffer uniforms;
        bool enabled = false;
        bool initialized = false;
    };
    std::array<ShadowFrame, maxFramesInFlight> shadowFrames_{};
    VkRenderPass shadowRenderPass_ = VK_NULL_HANDLE;
    VkPipelineLayout shadowPipelineLayout_ = VK_NULL_HANDLE;
    // Groups of four for list/strip/fan; mirrored and double-sided variants.
    std::array<VkPipeline, 12> shadowPipelines_{};
    void createCommandPool();
    void createCommandBuffers();
    void createSyncObjects();
    void recreateSwapchain();
    void recordCommandBuffer(VkCommandBuffer commandBuffer, std::uint32_t imageIndex, const Scene& scene, const Camera& camera, bool showGuides, const RenderSettings& settings, ImDrawData* uiDrawData);
    [[nodiscard]] QueueFamilies findQueueFamilies(VkPhysicalDevice device) const;
    [[nodiscard]] bool supportsSwapchain(VkPhysicalDevice device) const;

    std::vector<GpuMesh> meshes_;
    std::vector<GpuMaterial> materials_;
    SDL_Window* window_ = nullptr;
    VkInstance instance_ = VK_NULL_HANDLE;
    VkSurfaceKHR surface_ = VK_NULL_HANDLE;
    VkPhysicalDevice physicalDevice_ = VK_NULL_HANDLE;
    VkDevice device_ = VK_NULL_HANDLE;
    VmaAllocator allocator_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout frameDescriptorSetLayout_ =
    VK_NULL_HANDLE;

VkDescriptorSetLayout materialDescriptorSetLayout_ =
    VK_NULL_HANDLE;
    VkDescriptorPool descriptorPool_ =
    VK_NULL_HANDLE;
    std::array<GpuBuffer, maxFramesInFlight> frameUniformBuffers_{};

std::array<GpuBuffer, maxFramesInFlight> lightingUniformBuffers_{};
std::array<VkDescriptorSet, maxFramesInFlight> frameDescriptorSets_{};
    VkQueue graphicsQueue_ = VK_NULL_HANDLE;
    VkQueue presentQueue_ = VK_NULL_HANDLE;
    QueueFamilies queueFamilies_{};
    VkSwapchainKHR swapchain_ = VK_NULL_HANDLE;
    VkFormat swapchainFormat_ = VK_FORMAT_UNDEFINED;
    VkExtent2D swapchainExtent_{};
    std::vector<VkImage> swapchainImages_;
    std::vector<VkImageView> swapchainImageViews_;
    VkFormat depthFormat_ = VK_FORMAT_UNDEFINED;
    // One depth image per swapchain image avoids sharing across frames in flight.
    std::vector<GpuTexture> depthImages_;
    static constexpr VkFormat hdrFormat_ = VK_FORMAT_R16G16B16A16_SFLOAT;
    std::vector<GpuTexture> hdrImages_;
    std::vector<VkImageView> hdrAttachmentViews_;
    std::vector<VkFramebuffer> postFramebuffers_;
    std::vector<VkDescriptorSet> postDescriptorSets_;
    VkDescriptorPool postDescriptorPool_ = VK_NULL_HANDLE;
    VkDescriptorSetLayout postSetLayout_ = VK_NULL_HANDLE;
    VkPipelineLayout postPipelineLayout_ = VK_NULL_HANDLE;
    VkPipeline postPipeline_ = VK_NULL_HANDLE;
    VkPipeline exposurePipeline_ = VK_NULL_HANDLE;
    GpuBuffer exposureHistory_{};
    uint64_t exposureTimestamp_ = 0;
    VkRenderPass postRenderPass_ = VK_NULL_HANDLE;
    VkRenderPass renderPass_ = VK_NULL_HANDLE;
    VkPipelineLayout pipelineLayout_ = VK_NULL_HANDLE;
    // Groups of 8 for list/strip/fan; bits 0 mirrored, 1 double sided, 2 alpha blend.
    std::array<VkPipeline, 24> pipelines_{};
    std::vector<VkFramebuffer> framebuffers_;
    VkCommandPool commandPool_ = VK_NULL_HANDLE;
    std::array<VkCommandBuffer, maxFramesInFlight> commandBuffers_{};
    std::array<VkSemaphore, maxFramesInFlight> imageAvailable_{};
    // One render-finished semaphore per swapchain image.
    std::vector<VkSemaphore> renderFinished_;
    std::array<VkFence, maxFramesInFlight> inFlight_{};
    std::uint32_t currentFrame_ = 0;
};
