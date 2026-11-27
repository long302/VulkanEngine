#pragma once


#include"MyRenderer.h"
#include<vulkan/vulkan_raii.hpp>
#include<fstream>
#include<thread>
#include<chrono>
#include"VulkanElements.h"
//just for load image, can replace
#include<SDL3/SDL.h>
#include<SDL3_image/SDL_image.h>
//#include"VulkanSDLMethods.h"

#define WIDTH 1500
#define HEIGHT 750

const std::vector<char const*> validationLayers = {
	"VK_LAYER_KHRONOS_validation"
};

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

std::vector<char> readFile(const std::string& filename);
vk::SurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats);
vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes);
SDL_Surface* FlipSurfaceVertical(SDL_Surface* src);
//struct for shader-convert

// what we need ? 
// id: mesh source, texture source
// entity pos
// camera pos, direction, up-axis
//Vulkan Instance
class VulkanRenderer : public MyRenderer
{
private:

	vk::raii::Context context;
	vk::raii::Instance instance = nullptr;
	vk::raii::SurfaceKHR surface = nullptr;
	vk::raii::PhysicalDevice physicalDevice = nullptr;
	vk::raii::Device device = nullptr;

	uint32_t queueIndex = ~0;
	vk::raii::Queue graphicsQueue = nullptr;
	vk::raii::SwapchainKHR swapChain = nullptr;
	std::vector<vk::Image> swapChainImages;
	vk::SurfaceFormatKHR swapChainSurfaceFormat;
	vk::Extent2D swapChainExtent;
	std::vector<vk::raii::ImageView> swapChainImageViews;

	vk::raii::DescriptorSetLayout descriptorSetLayout = nullptr;
	vk::raii::PipelineLayout pipelineLayout = nullptr;
	vk::raii::DescriptorPool descriptorPool = nullptr;
	std::vector<vk::raii::DescriptorSet> descriptorSets;

	vk::raii::Pipeline graphicsPipeline = nullptr;
	vk::raii::CommandPool commandPool = nullptr;
	vk::raii::CommandBuffers commandBuffers = nullptr;
	const unsigned int MAX_FRAME_IN_FLIGHT{ 2 };
	unsigned int current_frame{ 0 };
	//data buffers
	vk::raii::Buffer stagingVertexBuffer{ nullptr };
	vk::raii::DeviceMemory stagingVertexBufferMemory{ nullptr };
	vk::raii::Buffer vertexBuffer = nullptr;
	vk::raii::DeviceMemory vertexBufferMemory = nullptr;

	vk::raii::Buffer indexBuffer = nullptr;
	vk::raii::DeviceMemory indexBufferMemory = nullptr;

	//matrix
	std::vector<vk::raii::Buffer> uniformBuffers;
	std::vector<vk::raii::DeviceMemory> uniformBuffersMemory;
	std::vector<void*> uniformBuffersMapped;

	//sampler
	uint32_t mipLevels = 0;
	vk::raii::Image textureImage = nullptr;
	vk::raii::DeviceMemory textureImageMemory = nullptr;
	vk::raii::ImageView textureImageView = nullptr;
	vk::raii::Sampler textureSampler = nullptr;
	//antialiasing
	vk::SampleCountFlagBits msaaSamples = vk::SampleCountFlagBits::e1;
	bool msaaState = true;
	vk::raii::Image        colorImage = nullptr;
	vk::raii::DeviceMemory colorImageMemory = nullptr;
	vk::raii::ImageView    colorImageView = nullptr;
	//depth
	vk::raii::Image depthImage = nullptr;
	vk::raii::DeviceMemory depthImageMemory = nullptr;
	vk::raii::ImageView depthImageView = nullptr;
	vk::Format depthFormat{};
	vk::ClearValue clearColor = vk::ClearColorValue(0.0f, 0.0f, 0.0f, 1.0f);
	vk::ClearValue clearDepth = vk::ClearDepthStencilValue(1.0f, 0);

	//sync
	std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
	std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
	std::vector<vk::raii::Fence> drawFences;
	//data
	std::vector<Vertex> vertices;
	std::vector<uint16_t> indices;
	//PATH

	//P_func
	void loadModel();
	//extension
	std::vector<const char*> requiredDeviceExtensions = {
		vk::KHRSwapchainExtensionName
	};

	// Initialization
	void CreateInstance();
	void CreateSurface(WindowPointer window);
	void PickPhysicalDevice();
	void CreateLogicalDevice();
	void CreateSwapChain();
	void CreateImageViews();
	void CreateTextureSampler();
	void CreateDescriptorSetLayout();
	void CreateColorResources();
	void CreateDepthResources();
	void CreateGraphicsPipeline();
	void CreateCommandPool();
	void CreateTextureImage();
	void CreateTextureImageView();
	void CreateVertexBuffer();
	void CreateIndexBuffer();
	void CreateUniformBuffers();
	void CreateDescriptorPool();
	void CreateDescriptorSets();
	void CreateCommandBuffer();
	void CreateSyncObjects();

	// Device and instance helpers
	bool isDeviceSuitable(const vk::raii::PhysicalDevice& physicalDevice);
	std::vector<const char*> getRequiredInstanceExtensions();
	uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);
	vk::SampleCountFlagBits getMaxUsableSampleCount();

	// Swapchain and window
	void resetSwapChain();
	void recreateWindow();

	// Shader and pipeline
	vk::raii::ShaderModule createShaderModule(const std::vector<char>& code) const;

	// Format and image helpers
	vk::Format findSupportedFormat(
		const std::vector<vk::Format>& candidates,
		vk::ImageTiling tiling,
		vk::FormatFeatureFlags features
	);

	vk::Format findDepthFormat();

	vk::raii::ImageView createImageView(
		const vk::Image& image,
		vk::Format format,
		vk::ImageAspectFlags aspectFlags,
		uint32_t mipLevels
	);

	std::pair<vk::raii::Image, vk::raii::DeviceMemory> createImage(
		uint32_t width,
		uint32_t height,
		uint32_t mipLevels,
		vk::SampleCountFlagBits numSamples,
		vk::Format format,
		vk::ImageTiling tiling,
		vk::ImageUsageFlags usage,
		vk::MemoryPropertyFlags properties
	);

	// Buffer helpers
	std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(
		vk::DeviceSize size,
		vk::BufferUsageFlags usage,
		vk::MemoryPropertyFlags properties
	);

	void copyBuffer(
		vk::raii::Buffer& src,
		vk::raii::Buffer& dst,
		std::size_t sizeBuffer
	);

	// Command buffer and image operations
	vk::raii::CommandBuffer beginSingleTimeCommands();

	void endSingleTimeCommands(vk::raii::CommandBuffer&& commandBuffer);

	void generateMipmaps(
		vk::raii::CommandBuffer& commandBuffer,
		vk::raii::Image& image,
		vk::Format imageFormat,
		int32_t texWidth,
		int32_t texHeight,
		uint32_t mipLevels
	);

	void transitionImageLayout(
		vk::raii::CommandBuffer& commandBuffer,
		const vk::raii::Image& image,
		vk::ImageLayout oldLayout,
		vk::ImageLayout newLayout,
		uint32_t mipLevels
	);

	void copyBufferToImage(
		vk::raii::CommandBuffer& commandBuffer,
		const vk::raii::Buffer& buffer,
		vk::raii::Image& image,
		uint32_t width,
		uint32_t height
	);

	void transition_image_layout(
		const vk::Image& image,
		vk::ImageLayout old_layout,
		vk::ImageLayout new_layout,
		vk::AccessFlags2 src_access_mask,
		vk::AccessFlags2 dst_access_mask,
		vk::PipelineStageFlags2 src_stage_mask,
		vk::PipelineStageFlags2 dst_stage_mask,
		vk::ImageAspectFlags image_aspect_flags
	);

	// Frame operations
	void updateVertexBuffer();
	void recordCommandBuffer(uint32_t imageIndex);
	void updateUniformBuffer(uint32_t currentImage);
	void SetType() override { m_type = RendererType::Vulkan; }
public:
	VulkanRenderer();
	~VulkanRenderer() {};

	bool Init(WindowPointer window, WindowMethodsPointer methods, CameraPointer camera, RendererType type) override;
	void DrawFrame() override;
	void WaitForGPU() override;


};