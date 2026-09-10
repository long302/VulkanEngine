#pragma once
#include<iostream>
#include<SDL3/SDL.h>
#include<SDL3_image/SDL_image.h>
#include<SDL3_mixer/SDL_mixer.h>
#include<SDL3_ttf/SDL_ttf.h>
#include<vulkan/vulkan_raii.hpp>
#include<SDL3/SDL_vulkan.h>
#include<fstream>
#include<thread>
#include<chrono>
#include<glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#define VK_USE_PLATFORM_WIN32_KHR
#define SDL_INCLUDE_VULKAN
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
std::vector<const char*> getRequiredInstanceExtensions();
vk::SurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats);
vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes);
//struct for shader-convert
struct Vertex
{
	glm::vec3 pos{};
	glm::vec4 color{};
	static vk::VertexInputBindingDescription getBindingDescription()
	{
		vk::VertexInputBindingDescription inputBinding{ 0, sizeof(Vertex),vk::VertexInputRate::eVertex };
		return inputBinding;
	}
	
	static std::array<vk::VertexInputAttributeDescription, 2> getAttributeDescriptions()
	{
		std::array<vk::VertexInputAttributeDescription, 2> attributeDescriptions{};
		attributeDescriptions[0].location = 0;
		attributeDescriptions[0].binding = 0;
		attributeDescriptions[0].format = vk::Format::eR32G32B32Sfloat;
		attributeDescriptions[0].offset = offsetof(Vertex, pos);

		attributeDescriptions[1].location = 1;
		attributeDescriptions[1].binding = 0;
		attributeDescriptions[1].format = vk::Format::eR32G32B32A32Sfloat;
		attributeDescriptions[1].offset = offsetof(Vertex, color);

		return attributeDescriptions;
	}
};
struct UniformBufferObject
{
	glm::mat4 model;
	glm::mat4 view;
	glm::mat4 proj;
};

//Vulkan Instance
class VulkanInstance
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
	const unsigned int MAX_FRAME_IN_FLIGHT{2};
	unsigned int current_frame{ 0 };
//data buffers
	vk::raii::Buffer vertexBuffer = nullptr;
	vk::raii::DeviceMemory vertexBufferMemory = nullptr;
	vk::raii::Buffer indexBuffer = nullptr;
	vk::raii::DeviceMemory indexBufferMemory = nullptr;

	std::vector<vk::raii::Buffer>       uniformBuffers;
	std::vector<vk::raii::DeviceMemory> uniformBuffersMemory;
	std::vector<void*>                 uniformBuffersMapped;

//sync
	std::vector<vk::raii::Semaphore> renderFinishedSemaphores;
	std::vector<vk::raii::Semaphore> presentCompleteSemaphores;
	std::vector<vk::raii::Fence> drawFences;
//data
	std::vector<Vertex> vertices;
	std::vector<uint16_t> indices;

public:
	VulkanInstance() ;
	~VulkanInstance() {};
	std::vector<const char*> requiredDeviceExtensions = std::vector<const char*>{ vk::KHRSwapchainExtensionName };
	void CreateInstance();
	void CreateSurface(SDL_Window* window);
	bool isDeviceSuitable(const vk::raii::PhysicalDevice& physicalDevice);
	void PickPhysicalDevice();
	void CreateLogicalDevice();
	void CreateSwapChain();	
	void CreateImageViews();
	void CreateDescriptorSetLayout();
	vk::raii::ShaderModule createShaderModule(const std::vector<char>& code) const;
	void CreateGraphicsPipeline();
	void CreateCommandPool();
	uint32_t findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties);
	std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties);
	void copyBuffer(vk::raii::Buffer& src, vk::raii::Buffer& dst,std::size_t sizeBuffer);
	void CreateVertexBuffer();
	void CreateIndexBuffer();
	void CreateUniformBuffers();
	void CreateDescriptorPool();
	void CreateDescriptorSets();
	void CreateCommandBuffer();
	void transition_image_layout(
		uint32_t                imageIndex,
		vk::ImageLayout         old_layout,
		vk::ImageLayout         new_layout,
		vk::AccessFlags2        src_access_mask,
		vk::AccessFlags2        dst_access_mask,
		vk::PipelineStageFlags2 src_stage_mask,
		vk::PipelineStageFlags2 dst_stage_mask);
	void RecordCommandBuffer(uint32_t imageIndex);
	void CreateSyncObjects();
	void ResetSwapChain();
	void RecreateSwapChain();
	void updateUniformBuffer(uint32_t currentImage);
	void DrawFrame();
	void WaitForGPU();
	
};