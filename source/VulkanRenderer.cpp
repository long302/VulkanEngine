#include "VulkanRenderer.h"
#define TINYOBJLOADER_DISABLE_FAST_FLOAT
#define TINYOBJLOADER_IMPLEMENTATION
#include <tiny_obj_loader.h>
#include "Platform.h"
void VulkanRenderer::loadModel()
{

	tinyobj::attrib_t attrib;
	std::vector<tinyobj::shape_t> shapes;
	std::vector<tinyobj::material_t> materials;
	std::string warn, err;

	if (!tinyobj::LoadObj(
		&attrib, &shapes, &materials,
		&warn, &err, MODEL_PATH.c_str()))
	{
		std::cerr << "MODEL_PATH: " << MODEL_PATH << '\n';
		std::cerr << "Warning: " << warn << '\n';
		std::cerr << "Error: " << err << '\n';
		return;
	}
	for (const auto& shape : shapes)
	{
		for (const auto& index : shape.mesh.indices)
		{
			Vertex vertex{};
			vertex.pos = { attrib.vertices[3 * index.vertex_index + 0],
				attrib.vertices[3 * index.vertex_index + 1],
				attrib.vertices[3 * index.vertex_index + 2]
			};

			vertex.texCoord = {
				attrib.texcoords[2 * index.texcoord_index + 0],
				attrib.texcoords[2 * index.texcoord_index + 1]
			};

			vertex.color = { 1.0f, 1.0f, 1.0f,1.0f };
			vertices.push_back(vertex);
			indices.push_back(indices.size());
		}
	}

}
//Vulkan Renderer
VulkanRenderer::VulkanRenderer()
{
	loadModel();
}


void VulkanRenderer::CreateInstance()
{
	//Create Vulkan instance
	constexpr vk::ApplicationInfo appInfo{ "Hello Triangle", VK_MAKE_VERSION(1, 0, 0),
		"No Engine",VK_MAKE_VERSION(1, 0, 0),  vk::ApiVersion13 };
	Uint32 extensionCount = 0;
	const char* const* extensions = m_methods->GetInstanceExtensions(&extensionCount);
	auto extensionProperties = context.enumerateInstanceExtensionProperties();
	for (uint32_t i = 0; i < extensionCount; ++i)
	{
		if (std::ranges::none_of(extensionProperties,
			[extension = extensions[i]](auto const& extensionProperty)
			{ return strcmp(extensionProperty.extensionName, extension) == 0; }))
		{
			throw std::runtime_error("Required SDL extension not supported: " + std::string(extensions[i]));
		}
	}

	//get required layers
	std::vector<char const*> requiredLayers;
	if (enableValidationLayers)
	{
		requiredLayers.assign(validationLayers.begin(), validationLayers.end());
	}

	// Check if the required layers are supported by the Vulkan implementation.
	auto layerProperties = context.enumerateInstanceLayerProperties();
	auto unsupportedLayerIt = std::ranges::find_if(requiredLayers,
		[&layerProperties](auto const& requiredLayer) {
			return std::ranges::none_of(layerProperties,
				[requiredLayer](auto const& layerProperty) { return strcmp(layerProperty.layerName, requiredLayer) == 0; });
		});
	if (unsupportedLayerIt != requiredLayers.end())
	{
		throw std::runtime_error("Required layer not supported: " + std::string(*unsupportedLayerIt));
	}
	// Get the required extensions.
	auto requiredExtensions = getRequiredInstanceExtensions();

	// Check if the required extensions are supported by the Vulkan implementation.
	extensionProperties = context.enumerateInstanceExtensionProperties();
	auto unsupportedExtensionIt = std::ranges::find_if(requiredExtensions,
		[&extensionProperties](auto const& requiredExtension) {
			return std::ranges::none_of(extensionProperties,
				[requiredExtension](auto const& extensionProperty) { return strcmp(extensionProperty.extensionName, requiredExtension) == 0; });
		});
	if (unsupportedExtensionIt != requiredExtensions.end())
	{
		throw std::runtime_error("Required extension not supported: " + std::string(*unsupportedExtensionIt));
	}
	vk::InstanceCreateInfo createInfo;
	createInfo.pApplicationInfo = &appInfo;
	createInfo.enabledLayerCount = static_cast<uint32_t>(requiredLayers.size());
	createInfo.ppEnabledLayerNames = requiredLayers.data();
	createInfo.enabledExtensionCount = static_cast<uint32_t>(requiredExtensions.size());
	createInfo.ppEnabledExtensionNames = requiredExtensions.data();
	instance = vk::raii::Instance(context, createInfo);
}

void VulkanRenderer::CreateSurface(WindowPointer window)
{
	VkSurfaceKHR rawSurface{};
	VkInstance ins = static_cast<VkInstance>(*instance);
	switch (window->GetType())
	{
	case WindowType::SDL:

		m_methods->CreateSurface(window->GetWindow<SDL_Window>(), &ins, nullptr, &rawSurface);
		break;
	case WindowType::NONE:
		std::cout << "SetWindowTypeNow\n";
		return;
	}
	surface = vk::raii::SurfaceKHR(instance, rawSurface);
}

bool VulkanRenderer::isDeviceSuitable(const vk::raii::PhysicalDevice& physicalDevice)
{
	auto deviceProperties = physicalDevice.getProperties();
	std::cout << "Device Name: " << deviceProperties.deviceName.data() << std::endl;

	auto queueFamilies = physicalDevice.getQueueFamilyProperties();
	bool supportsGraphics =
		std::ranges::any_of(queueFamilies, [](auto const& qfp) { return !!(qfp.queueFlags & vk::QueueFlagBits::eGraphics); });

	auto availableDeviceExtensions = physicalDevice.enumerateDeviceExtensionProperties();
	bool supportsAllRequiredExtensions =
		std::ranges::all_of(requiredDeviceExtensions,
			[&availableDeviceExtensions](auto const& requiredDeviceExtension)
			{
				return std::ranges::any_of(availableDeviceExtensions,
					[requiredDeviceExtension](auto const& availableDeviceExtension)
					{ return strcmp(availableDeviceExtension.extensionName, requiredDeviceExtension) == 0; });
			});
	//require device extension is dev shoosen ? -> dev choose, we should know what our app wanna be

	bool supportsVulkan13 = deviceProperties.apiVersion >= VK_API_VERSION_1_3;
	auto deviceFeatures2 = physicalDevice.getFeatures2< vk::PhysicalDeviceFeatures2,
		vk::PhysicalDeviceVulkan11Features,
		vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT,
		vk::PhysicalDeviceVulkan13Features>();

	auto const& vulkan11 = deviceFeatures2.get<vk::PhysicalDeviceVulkan11Features>();
	auto const& vulkanF2 = deviceFeatures2.get<vk::PhysicalDeviceFeatures2>();
	auto const& vulkanEXT = deviceFeatures2.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
	auto const& vulkan13 = deviceFeatures2.get<vk::PhysicalDeviceVulkan13Features>();
	bool supportsFeatures = vulkan11.shaderDrawParameters
		&& vulkanF2.features.samplerAnisotropy
		&& vulkanEXT.extendedDynamicState
		&& vulkan13.dynamicRendering;


	return supportsAllRequiredExtensions && supportsGraphics && supportsVulkan13 && supportsFeatures;
}

void VulkanRenderer::PickPhysicalDevice()
{
	std::vector<vk::raii::PhysicalDevice> physicalDevices = instance.enumeratePhysicalDevices();
	auto const devIter = std::ranges::find_if(physicalDevices, [&](auto const& physicalDevice) { return isDeviceSuitable(physicalDevice); });
	if (devIter == physicalDevices.end())
	{
		throw std::runtime_error("failed to find a suitable GPU!");
	}
	physicalDevice = *devIter;
	if (msaaState)
	{
		msaaSamples = getMaxUsableSampleCount();

	}
	else
	{
		msaaSamples = vk::SampleCountFlagBits::e1;
	}
	if (msaaState && msaaSamples & vk::SampleCountFlagBits::e1)
	{
		std::cout << "this device doesnt support msaa\n";
	}

}

void VulkanRenderer::CreateLogicalDevice()
{
	// find the index of the first queue family that supports graphics
	std::vector<vk::QueueFamilyProperties> queueFamilyProperties = physicalDevice.getQueueFamilyProperties();

	// get the first index into queueFamilyProperties which supports both graphics and present

	for (uint32_t qfpIndex = 0; qfpIndex < queueFamilyProperties.size(); qfpIndex++)
	{
		if ((queueFamilyProperties[qfpIndex].queueFlags & vk::QueueFlagBits::eGraphics) &&
			physicalDevice.getSurfaceSupportKHR(qfpIndex, *surface))
		{
			// found a queue family that supports both graphics and present
			queueIndex = qfpIndex;
			break;
		}
	}
	if (queueIndex == ~0)
	{
		throw std::runtime_error("Could not find a queue for graphics and present -> terminating");
	}
	// Create a chain of feature structure
	vk::StructureChain<vk::PhysicalDeviceFeatures2,
		vk::PhysicalDeviceVulkan11Features,
		vk::PhysicalDeviceVulkan13Features,
		vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>
		featureChain;
	featureChain.get<vk::PhysicalDeviceFeatures2>().features.fillModeNonSolid = true;
	featureChain.get<vk::PhysicalDeviceFeatures2>().features.samplerAnisotropy = true;
	featureChain.get<vk::PhysicalDeviceFeatures2>().features.sampleRateShading = true;
	featureChain.get<vk::PhysicalDeviceVulkan11Features>().shaderDrawParameters = true;
	featureChain.get<vk::PhysicalDeviceVulkan13Features>().dynamicRendering = true; // Enable dynamic rendering from Vulkan 1.3
	featureChain.get<vk::PhysicalDeviceVulkan13Features>().synchronization2 = true;
	featureChain.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>().extendedDynamicState = true;        // Enable extended dynamic state from the extension
	vk::DeviceCreateInfo deviceCreateInfo;
	deviceCreateInfo.pNext = &featureChain.get<vk::PhysicalDeviceFeatures2>();
	deviceCreateInfo.queueCreateInfoCount = 1;
	float queuePriority = 1.0f;
	vk::DeviceQueueCreateInfo queueCreateInfo({}, queueIndex, 1, &queuePriority);
	deviceCreateInfo.pQueueCreateInfos = &queueCreateInfo;
	deviceCreateInfo.enabledExtensionCount = requiredDeviceExtensions.size();
	deviceCreateInfo.ppEnabledExtensionNames = requiredDeviceExtensions.data();
	device = vk::raii::Device(physicalDevice, deviceCreateInfo);
	graphicsQueue = vk::raii::Queue(device, queueIndex, 0);
}
void VulkanRenderer::CreateSwapChain()
{
	auto formats = physicalDevice.getSurfaceFormatsKHR(*surface);
	auto surfaceFormat = chooseSwapSurfaceFormat(formats);
	auto modes = physicalDevice.getSurfacePresentModesKHR(*surface);
	auto capabilities = physicalDevice.getSurfaceCapabilitiesKHR(*surface);
	vk::SwapchainCreateInfoKHR createInfo{};
	auto extent = capabilities.currentExtent;

	extent.width = std::clamp(static_cast<uint32_t>(extent.width), capabilities.minImageExtent.width, capabilities.maxImageExtent.width);
	extent.height = std::clamp(static_cast<uint32_t>(extent.height), capabilities.minImageExtent.height, capabilities.maxImageExtent.height);
	createInfo.surface = *surface;
	createInfo.minImageCount = capabilities.minImageCount + 1;
	createInfo.imageFormat = surfaceFormat.format;
	swapChainSurfaceFormat = surfaceFormat.format;
	createInfo.imageColorSpace = surfaceFormat.colorSpace;
	createInfo.imageExtent = extent;
	swapChainExtent = extent;
	createInfo.imageArrayLayers = 1;
	createInfo.imageUsage = vk::ImageUsageFlagBits::eColorAttachment;
	createInfo.imageSharingMode = vk::SharingMode::eExclusive;
	createInfo.preTransform = capabilities.currentTransform;
	createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
	createInfo.presentMode = chooseSwapPresentMode(modes);
	createInfo.clipped = true;
	createInfo.oldSwapchain = nullptr;
	swapChain = vk::raii::SwapchainKHR(device, createInfo);
}

void VulkanRenderer::CreateImageViews()
{
	swapChainImages = swapChain.getImages();
	assert(swapChainImageViews.empty());
	auto formats = physicalDevice.getSurfaceFormatsKHR(*surface);
	auto surfaceFormat = chooseSwapSurfaceFormat(formats);
	swapChainImageViews.reserve(swapChainImages.size());
	for (auto const& image : swapChainImages)
	{
		swapChainImageViews.emplace_back(createImageView(image, surfaceFormat.format, vk::ImageAspectFlagBits::eColor, 1));
	}
}

void VulkanRenderer::CreateDescriptorSetLayout()
{

	std::array<vk::DescriptorSetLayoutBinding, 2> bindings;
	bindings[0].binding = 0;
	bindings[0].descriptorType = vk::DescriptorType::eUniformBuffer;
	bindings[0].descriptorCount = 1;
	bindings[0].stageFlags = vk::ShaderStageFlagBits::eVertex;

	bindings[1].binding = 1;
	bindings[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
	bindings[1].descriptorCount = 1;
	bindings[1].stageFlags = vk::ShaderStageFlagBits::eFragment;

	vk::DescriptorSetLayoutCreateInfo layoutInfo;
	layoutInfo.bindingCount = static_cast<uint32_t>(bindings.size());
	layoutInfo.pBindings = bindings.data();
	descriptorSetLayout = vk::raii::DescriptorSetLayout(device, layoutInfo);

	vk::PipelineLayoutCreateInfo pipelineLayoutInfo;
	pipelineLayoutInfo.setLayoutCount = 1;
	pipelineLayoutInfo.pSetLayouts = &*descriptorSetLayout;
	pipelineLayoutInfo.pushConstantRangeCount = 0;
	pipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

}

vk::raii::ShaderModule VulkanRenderer::createShaderModule(const std::vector<char>& code) const
{
	vk::ShaderModuleCreateInfo createInfo{};
	createInfo.codeSize = code.size();
	createInfo.pCode = reinterpret_cast<uint32_t const*>(code.data());
	return vk::raii::ShaderModule(device, createInfo);
}
//need a source, i think  so
void VulkanRenderer::CreateGraphicsPipeline()
{
	std::string src = "shaders/hlsl/compiled/";

	auto vertShaderCode = readFile(src + "vertMyShader.spv");
	auto fragShaderCode = readFile(src + "fragMyShader.spv");

	auto vertShaderModule = createShaderModule(vertShaderCode);
	auto fragShaderModule = createShaderModule(fragShaderCode);

	vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
	vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
	vertShaderStageInfo.module = *vertShaderModule;
	vertShaderStageInfo.pName = "main";
	vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
	fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
	fragShaderStageInfo.module = *fragShaderModule;
	fragShaderStageInfo.pName = "main";
	std::vector<vk::PipelineShaderStageCreateInfo> shaderStages = { vertShaderStageInfo, fragShaderStageInfo };

	std::vector<vk::DynamicState> dynamicStates = { vk::DynamicState::eViewport, vk::DynamicState::eScissor };

	vk::PipelineDynamicStateCreateInfo dynamicState;
	dynamicState.dynamicStateCount = static_cast<uint32_t>(dynamicStates.size());
	dynamicState.pDynamicStates = dynamicStates.data();

	auto bindingDescription = Vertex::getBindingDescription();
	auto attributeDescriptions = Vertex::getAttributeDescriptions();
	vk::PipelineVertexInputStateCreateInfo vertexInputInfo{};
	vertexInputInfo.vertexBindingDescriptionCount = 1;
	vertexInputInfo.pVertexBindingDescriptions = &bindingDescription;
	vertexInputInfo.vertexAttributeDescriptionCount = static_cast<uint32_t>(attributeDescriptions.size());
	vertexInputInfo.pVertexAttributeDescriptions = attributeDescriptions.data();

	vk::PipelineInputAssemblyStateCreateInfo inputAssembly;
	inputAssembly.topology = vk::PrimitiveTopology::eTriangleList;

	vk::PipelineViewportStateCreateInfo viewportState;
	viewportState.viewportCount = 1;
	viewportState.scissorCount = 1;

	vk::PipelineRasterizationStateCreateInfo rasterizer;
	rasterizer.depthClampEnable = vk::False;
	rasterizer.rasterizerDiscardEnable = vk::False;
	rasterizer.polygonMode = vk::PolygonMode::eFill;
	rasterizer.cullMode = vk::CullModeFlagBits::eNone;
	rasterizer.frontFace = vk::FrontFace::eClockwise;
	rasterizer.depthBiasEnable = vk::False;
	rasterizer.lineWidth = 1.0f;

	vk::PipelineColorBlendAttachmentState colorBlendAttachment;
	colorBlendAttachment.blendEnable = vk::True;
	colorBlendAttachment.srcColorBlendFactor = vk::BlendFactor::eSrcAlpha;
	colorBlendAttachment.dstColorBlendFactor = vk::BlendFactor::eOneMinusSrcAlpha;
	colorBlendAttachment.colorBlendOp = vk::BlendOp::eAdd;
	colorBlendAttachment.srcAlphaBlendFactor = vk::BlendFactor::eOne;
	colorBlendAttachment.dstAlphaBlendFactor = vk::BlendFactor::eZero;
	colorBlendAttachment.alphaBlendOp = vk::BlendOp::eAdd;
	colorBlendAttachment.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;

	vk::PipelineMultisampleStateCreateInfo multisampling;
	multisampling.rasterizationSamples = msaaSamples;
	multisampling.sampleShadingEnable = vk::True;
	multisampling.minSampleShading = 0.2f;

	vk::PipelineColorBlendStateCreateInfo colorBlending;
	colorBlending.logicOpEnable = vk::False;
	colorBlending.logicOp = vk::LogicOp::eCopy;
	colorBlending.attachmentCount = 1;
	colorBlending.pAttachments = &colorBlendAttachment;

	vk::PipelineDepthStencilStateCreateInfo depthStencil{};
	depthStencil.depthTestEnable = vk::True;
	depthStencil.depthWriteEnable = vk::True;
	depthStencil.depthCompareOp = vk::CompareOp::eLess;
	depthStencil.depthBoundsTestEnable = vk::False;
	depthStencil.stencilTestEnable = vk::False;

	vk::StructureChain<vk::GraphicsPipelineCreateInfo, vk::PipelineRenderingCreateInfo> pipelineCreateInfoChain;

	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().stageCount = 2;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pStages = shaderStages.data();
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pVertexInputState = &vertexInputInfo;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pInputAssemblyState = &inputAssembly;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pViewportState = &viewportState;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pRasterizationState = &rasterizer;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pMultisampleState = &multisampling;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pColorBlendState = &colorBlending;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pDynamicState = &dynamicState;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().layout = *pipelineLayout;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().renderPass = nullptr;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().pDepthStencilState = &depthStencil;
	pipelineCreateInfoChain.get<vk::PipelineRenderingCreateInfo>().colorAttachmentCount = 1;
	pipelineCreateInfoChain.get<vk::PipelineRenderingCreateInfo>().pColorAttachmentFormats = &swapChainSurfaceFormat.format;
	pipelineCreateInfoChain.get<vk::PipelineRenderingCreateInfo>().depthAttachmentFormat = depthFormat;

	graphicsPipeline = vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
}

void VulkanRenderer::CreateCommandPool()
{
	vk::CommandPoolCreateInfo poolInfo;
	poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
	poolInfo.queueFamilyIndex = queueIndex;
	commandPool = vk::raii::CommandPool(device, poolInfo);
}

vk::Format VulkanRenderer::findSupportedFormat(const std::vector<vk::Format>& candidates, vk::ImageTiling tiling, vk::FormatFeatureFlags features)
{
	for (const auto format : candidates) {
		vk::FormatProperties props = physicalDevice.getFormatProperties(format);
		if (((tiling == vk::ImageTiling::eLinear) && ((props.linearTilingFeatures & features) == features)) ||
			((tiling == vk::ImageTiling::eOptimal) && ((props.optimalTilingFeatures & features) == features)))
		{
			return format;
		}
	}
	std::cerr << ("failed to find supported format!\n");
	return vk::Format();
}

vk::Format VulkanRenderer::findDepthFormat()
{
	const std::vector<vk::Format>& formats = { vk::Format::eD32Sfloat, vk::Format::eD32SfloatS8Uint, vk::Format::eD24UnormS8Uint };
	return findSupportedFormat(formats,
		vk::ImageTiling::eOptimal,
		vk::FormatFeatureFlagBits::eDepthStencilAttachment);
}

void VulkanRenderer::CreateDepthResources()
{
	depthFormat = findDepthFormat();
	std::tie(depthImage, depthImageMemory) = createImage(swapChainExtent.width, swapChainExtent.height, 1, msaaSamples, depthFormat, vk::ImageTiling::eOptimal, vk::ImageUsageFlagBits::eDepthStencilAttachment, vk::MemoryPropertyFlagBits::eDeviceLocal);
	depthImageView = createImageView(*depthImage, depthFormat, vk::ImageAspectFlagBits::eDepth, 1);
}
void VulkanRenderer::CreateTextureImage()
{

	SDL_Surface* sur = IMG_Load(TEXTURE_PATH.c_str());
	SDL_Surface* flip_sur = FlipSurfaceVertical(sur); 
	SDL_Surface* rgba_surface = SDL_ConvertSurface(flip_sur, SDL_PIXELFORMAT_RGBA32);
	void* pixels = rgba_surface->pixels;
	int texWidth = rgba_surface->w;
	int texHeight = rgba_surface->h;
	vk::DeviceSize imageSize = texWidth * texHeight * 4;
	mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;
	if (!pixels)
	{
		std::cerr << ("failed to load texture image!\n");
		SDL_DestroySurface(sur);
		SDL_DestroySurface(rgba_surface);
		return;
	}
	auto [stagingBuffer, stagingBufferMemory] = createBuffer(imageSize, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
	void* data = stagingBufferMemory.mapMemory(0, imageSize);
	memcpy(data, pixels, imageSize);
	stagingBufferMemory.unmapMemory();

	std::tie(textureImage, textureImageMemory) = createImage(
		texWidth,
		texHeight,
		mipLevels,
		vk::SampleCountFlagBits::e1,
		vk::Format::eR8G8B8A8Srgb,
		vk::ImageTiling::eOptimal,
		vk::ImageUsageFlagBits::eTransferSrc | vk::ImageUsageFlagBits::eTransferDst | vk::ImageUsageFlagBits::eSampled,
		vk::MemoryPropertyFlagBits::eDeviceLocal);
	vk::raii::CommandBuffer cb = beginSingleTimeCommands();
	transitionImageLayout(cb, textureImage, vk::ImageLayout::eUndefined, vk::ImageLayout::eTransferDstOptimal, mipLevels);
	copyBufferToImage(cb, stagingBuffer, textureImage, static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight));
	//transitionImageLayout(cb, textureImage, vk::ImageLayout::eTransferDstOptimal, vk::ImageLayout::eShaderReadOnlyOptimal,mipLevels);
	//gen_func had transition to shaderReadOnlyOptimal
	generateMipmaps(cb, textureImage, vk::Format::eR8G8B8A8Srgb, texWidth, texHeight, mipLevels);
	endSingleTimeCommands(std::move(cb));
	std::cout << "Mipmap levels: " << mipLevels << std::endl;
	SDL_DestroySurface(sur);
	SDL_DestroySurface(flip_sur);
	SDL_DestroySurface(rgba_surface);
}
void VulkanRenderer::generateMipmaps(vk::raii::CommandBuffer& commandBuffer, vk::raii::Image& image, vk::Format imageFormat, int32_t texWidth, int32_t texHeight, uint32_t mipLevels)
{
	vk::FormatProperties formatProperties = physicalDevice.getFormatProperties(imageFormat);
	if (!(formatProperties.optimalTilingFeatures & vk::FormatFeatureFlagBits::eSampledImageFilterLinear))
	{
		throw std::runtime_error("texture image format does not support linear blitting!");
	}
	vk::ImageMemoryBarrier barrier;

	barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
	barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
	barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
	barrier.srcQueueFamilyIndex = vk::QueueFamilyIgnored;
	barrier.dstQueueFamilyIndex = vk::QueueFamilyIgnored;
	barrier.image = image;

	barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = 1;
	int32_t mipWidth = texWidth;
	int32_t mipHeight = texHeight;

	for (uint32_t i = 1; i < mipLevels; i++)
	{
		barrier.subresourceRange.baseMipLevel = i - 1;
		barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
		barrier.newLayout = vk::ImageLayout::eTransferSrcOptimal;
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eTransferRead;
		commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eTransfer, {}, {}, {}, barrier);
		vk::ImageBlit blit;

		blit.srcSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
		blit.srcSubresource.mipLevel = i - 1;
		blit.srcSubresource.baseArrayLayer = 0;
		blit.srcSubresource.layerCount = 1;

		blit.srcOffsets[0] = vk::Offset3D{ 0, 0, 0 };
		blit.srcOffsets[1] = vk::Offset3D{ mipWidth, mipHeight, 1 };

		blit.dstSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
		blit.dstSubresource.mipLevel = i;
		blit.dstSubresource.baseArrayLayer = 0;
		blit.dstSubresource.layerCount = 1;

		blit.dstOffsets[0] = vk::Offset3D{ 0, 0, 0 };
		blit.dstOffsets[1] = vk::Offset3D{ mipWidth > 1 ? mipWidth / 2 : 1, mipHeight > 1 ? mipHeight / 2 : 1, 1 };
		commandBuffer.blitImage(*image, vk::ImageLayout::eTransferSrcOptimal, *image, vk::ImageLayout::eTransferDstOptimal, blit, vk::Filter::eLinear);
		barrier.oldLayout = vk::ImageLayout::eTransferSrcOptimal;
		barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferRead;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

		commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);
		if (1 < mipWidth)
		{
			mipWidth /= 2;
		}
		if (1 < mipHeight)
		{
			mipHeight /= 2;
		}

	}
	barrier.subresourceRange.baseMipLevel = mipLevels - 1;
	barrier.oldLayout = vk::ImageLayout::eTransferDstOptimal;
	barrier.newLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
	barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
	barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;
	commandBuffer.pipelineBarrier(vk::PipelineStageFlagBits::eTransfer, vk::PipelineStageFlagBits::eFragmentShader, {}, {}, {}, barrier);

}
vk::SampleCountFlagBits VulkanRenderer::getMaxUsableSampleCount()
{
	vk::PhysicalDeviceProperties physicalDeviceProperties = physicalDevice.getProperties();

	vk::SampleCountFlags counts = physicalDeviceProperties.limits.framebufferColorSampleCounts & physicalDeviceProperties.limits.framebufferDepthSampleCounts;
	std::cout << "Cac muc MSAA duoc ho tro:\n";

	if (counts & vk::SampleCountFlagBits::e64) std::cout << "64x\n";
	if (counts & vk::SampleCountFlagBits::e32) std::cout << "32x\n";
	if (counts & vk::SampleCountFlagBits::e16) std::cout << "16x\n";
	if (counts & vk::SampleCountFlagBits::e8)  std::cout << "8x\n";
	if (counts & vk::SampleCountFlagBits::e4)  std::cout << "4x\n";
	if (counts & vk::SampleCountFlagBits::e2)  std::cout << "2x\n";
	if (counts & vk::SampleCountFlagBits::e1)  std::cout << "1x (khong MSAA)\n";

	if (counts & vk::SampleCountFlagBits::e64) { return vk::SampleCountFlagBits::e64; }
	if (counts & vk::SampleCountFlagBits::e32) { return vk::SampleCountFlagBits::e32; }
	if (counts & vk::SampleCountFlagBits::e16) { return vk::SampleCountFlagBits::e16; }
	if (counts & vk::SampleCountFlagBits::e8) { return vk::SampleCountFlagBits::e8; }
	if (counts & vk::SampleCountFlagBits::e4) { return vk::SampleCountFlagBits::e4; }
	if (counts & vk::SampleCountFlagBits::e2) { return vk::SampleCountFlagBits::e2; }

	return vk::SampleCountFlagBits::e1;
}
void VulkanRenderer::CreateColorResources()
{
	vk::Format colorFormat = swapChainSurfaceFormat.format;

	std::tie(colorImage, colorImageMemory) = createImage(
		swapChainExtent.width,
		swapChainExtent.height,
		1,
		msaaSamples,
		colorFormat,
		vk::ImageTiling::eOptimal,
		vk::ImageUsageFlagBits::eTransientAttachment |
		vk::ImageUsageFlagBits::eColorAttachment,
		vk::MemoryPropertyFlagBits::eDeviceLocal
	);

	colorImageView = createImageView(
		colorImage,
		colorFormat,
		vk::ImageAspectFlagBits::eColor,
		1
	);
}
vk::raii::ImageView VulkanRenderer::createImageView(const vk::Image& image, vk::Format format, vk::ImageAspectFlags aspectFlags, uint32_t mipLevels)
{
	vk::ImageViewCreateInfo viewInfo{};
	viewInfo.image = image;
	viewInfo.viewType = vk::ImageViewType::e2D;
	viewInfo.format = format;
	viewInfo.subresourceRange.aspectMask = aspectFlags;
	viewInfo.subresourceRange.baseMipLevel = 0;
	viewInfo.subresourceRange.levelCount = mipLevels;
	viewInfo.subresourceRange.baseArrayLayer = 0;
	viewInfo.subresourceRange.layerCount = 1;
	return vk::raii::ImageView(device, viewInfo);
}
void VulkanRenderer::CreateTextureImageView()
{
	textureImageView = createImageView(*textureImage, vk::Format::eR8G8B8A8Srgb, vk::ImageAspectFlagBits::eColor, mipLevels);
}

void VulkanRenderer::CreateTextureSampler()
{
	vk::PhysicalDeviceProperties properties = physicalDevice.getProperties();

	vk::SamplerCreateInfo samplerInfo;
	samplerInfo.magFilter = vk::Filter::eLinear;
	samplerInfo.minFilter = vk::Filter::eLinear;
	samplerInfo.mipmapMode = vk::SamplerMipmapMode::eLinear;

	samplerInfo.addressModeU = vk::SamplerAddressMode::eRepeat;
	samplerInfo.addressModeV = vk::SamplerAddressMode::eRepeat;
	samplerInfo.addressModeW = vk::SamplerAddressMode::eRepeat;

	samplerInfo.mipLodBias = 0.0f;
	samplerInfo.anisotropyEnable = vk::True;
	samplerInfo.maxAnisotropy = properties.limits.maxSamplerAnisotropy;

	samplerInfo.compareEnable = vk::False;
	samplerInfo.compareOp = vk::CompareOp::eAlways;

	samplerInfo.minLod = 0.0f;
	samplerInfo.maxLod = vk::LodClampNone;
	//anisotropy: graphics quality
	// so here we ll choose efficiency or graphics quality

	textureSampler = vk::raii::Sampler(device, samplerInfo);
}

uint32_t VulkanRenderer::findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties) {
	vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties();

	for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
	{
		if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
		{
			return i;
		}
	}
	return 0;
}
std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> VulkanRenderer::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties)
{
	vk::BufferCreateInfo bufferInfo;
	bufferInfo.size = size;
	bufferInfo.usage = usage;
	bufferInfo.sharingMode = vk::SharingMode::eExclusive;
	vk::raii::Buffer buffer = vk::raii::Buffer(device, bufferInfo);
	vk::MemoryRequirements memRequirements = buffer.getMemoryRequirements();
	vk::MemoryAllocateInfo allocInfo;
	allocInfo.allocationSize = memRequirements.size;
	allocInfo.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, properties);
	vk::raii::DeviceMemory bufferMemory = vk::raii::DeviceMemory(device, allocInfo);
	buffer.bindMemory(*bufferMemory, 0);
	return { std::move(buffer), std::move(bufferMemory) };
}
void VulkanRenderer::copyBuffer(vk::raii::Buffer& src, vk::raii::Buffer& dst, std::size_t sizeBuffer)
{
	vk::raii::CommandBuffer commandCopyBuffer = beginSingleTimeCommands();
	vk::BufferCopy bc;
	bc.size = sizeBuffer;
	commandCopyBuffer.copyBuffer(*src, *dst, bc);
	endSingleTimeCommands(std::move(commandCopyBuffer));

}
void VulkanRenderer::CreateVertexBuffer()
{
	std::size_t sizeBuffer = vertices.size() * sizeof(vertices[0]);
	std::tie(stagingVertexBuffer, stagingVertexBufferMemory) = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
	std::tie(vertexBuffer, vertexBufferMemory) = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eVertexBuffer | vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal);
	void* data = stagingVertexBufferMemory.mapMemory(0, sizeBuffer);
	memcpy(data, vertices.data(), sizeBuffer);
	stagingVertexBufferMemory.unmapMemory();
	copyBuffer(stagingVertexBuffer, vertexBuffer, sizeBuffer);

}
void VulkanRenderer::updateVertexBuffer()
{
	std::size_t sizeBuffer = vertices.size() * sizeof(vertices[0]);
	void* data = stagingVertexBufferMemory.mapMemory(0, sizeBuffer);
	memcpy(data, vertices.data(), sizeBuffer);
	stagingVertexBufferMemory.unmapMemory();
	copyBuffer(stagingVertexBuffer, vertexBuffer, sizeBuffer);

}
void VulkanRenderer::CreateIndexBuffer()
{

	std::size_t sizeBuffer = indices.size() * sizeof(indices[0]);
	auto [stagingBuffer, stagingBufferMemory] = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
	std::tie(indexBuffer, indexBufferMemory) = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal);
	void* data = stagingBufferMemory.mapMemory(0, sizeBuffer);
	memcpy(data, indices.data(), sizeBuffer);
	stagingBufferMemory.unmapMemory();
	copyBuffer(stagingBuffer, indexBuffer, sizeBuffer);
}

void VulkanRenderer::CreateUniformBuffers()
{
	vk::DeviceSize bufferSize = sizeof(UniformBufferObject);
	for (size_t i = 0; i < MAX_FRAME_IN_FLIGHT; i++)
	{
		auto [buffer, bufferMem] = createBuffer(
			bufferSize, vk::BufferUsageFlagBits::eUniformBuffer, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
		uniformBuffers.emplace_back(std::move(buffer));
		uniformBuffersMemory.emplace_back(std::move(bufferMem));
		uniformBuffersMapped.emplace_back(uniformBuffersMemory.back().mapMemory(0, bufferSize));
	}

}

std::pair<vk::raii::Image, vk::raii::DeviceMemory> VulkanRenderer::createImage(
	uint32_t width,
	uint32_t height,
	uint32_t mipLevels,
	vk::SampleCountFlagBits numSamples,
	vk::Format format,
	vk::ImageTiling tiling,
	vk::ImageUsageFlags usage,
	vk::MemoryPropertyFlags properties)
{
	vk::ImageCreateInfo imageInfo{};
	imageInfo.imageType = vk::ImageType::e2D;
	imageInfo.format = format;
	imageInfo.extent = vk::Extent3D{ width, height, 1 };
	imageInfo.mipLevels = mipLevels;
	imageInfo.arrayLayers = 1;
	imageInfo.samples = numSamples;
	imageInfo.tiling = tiling;
	imageInfo.usage = usage;
	imageInfo.sharingMode = vk::SharingMode::eExclusive;

	vk::raii::Image image(device, imageInfo);

	vk::MemoryRequirements memRequirements = image.getMemoryRequirements();

	vk::MemoryAllocateInfo allocInfo{};
	allocInfo.allocationSize = memRequirements.size;
	allocInfo.memoryTypeIndex = findMemoryType(
		memRequirements.memoryTypeBits,
		properties
	);

	vk::raii::DeviceMemory imageMemory(device, allocInfo);

	image.bindMemory(*imageMemory, 0);

	return {
		std::move(image),
		std::move(imageMemory)
	};
}

vk::raii::CommandBuffer VulkanRenderer::beginSingleTimeCommands()
{
	vk::CommandBufferAllocateInfo allocInfo{};
	allocInfo.commandPool = *commandPool;
	allocInfo.level = vk::CommandBufferLevel::ePrimary;
	allocInfo.commandBufferCount = 1;

	vk::raii::CommandBuffer commandBuffer = std::move(device.allocateCommandBuffers(allocInfo).front());

	vk::CommandBufferBeginInfo beginInfo{};
	beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;

	commandBuffer.begin(beginInfo);

	return commandBuffer;
}

void VulkanRenderer::endSingleTimeCommands(vk::raii::CommandBuffer&& commandBuffer)
{
	commandBuffer.end();

	vk::SubmitInfo submitInfo{};
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &*commandBuffer;

	graphicsQueue.submit(submitInfo, nullptr);
	graphicsQueue.waitIdle();

}

void VulkanRenderer::transitionImageLayout(vk::raii::CommandBuffer& commandBuffer, const vk::raii::Image& image, vk::ImageLayout oldLayout, vk::ImageLayout newLayout, uint32_t mipLevels)
{
	vk::ImageMemoryBarrier barrier{};
	barrier.oldLayout = oldLayout;
	barrier.newLayout = newLayout;
	barrier.srcQueueFamilyIndex = vk::QueueFamilyIgnored;
	barrier.dstQueueFamilyIndex = vk::QueueFamilyIgnored;
	barrier.image = *image;
	barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = mipLevels;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = 1;
	vk::PipelineStageFlags sourceStage;
	vk::PipelineStageFlags destinationStage;

	if (oldLayout == vk::ImageLayout::eUndefined && newLayout == vk::ImageLayout::eTransferDstOptimal)
	{
		barrier.srcAccessMask = {};
		barrier.dstAccessMask = vk::AccessFlagBits::eTransferWrite;

		sourceStage = vk::PipelineStageFlagBits::eTopOfPipe;
		destinationStage = vk::PipelineStageFlagBits::eTransfer;
	}
	else if (oldLayout == vk::ImageLayout::eTransferDstOptimal && newLayout == vk::ImageLayout::eShaderReadOnlyOptimal)
	{
		barrier.srcAccessMask = vk::AccessFlagBits::eTransferWrite;
		barrier.dstAccessMask = vk::AccessFlagBits::eShaderRead;

		sourceStage = vk::PipelineStageFlagBits::eTransfer;
		destinationStage = vk::PipelineStageFlagBits::eFragmentShader;
	}
	else
	{
		std::cerr << ("unsupported layout transition!\n");
	}
	commandBuffer.pipelineBarrier(sourceStage, destinationStage, {}, {}, nullptr, barrier);
}

void VulkanRenderer::copyBufferToImage(vk::raii::CommandBuffer& commandBuffer, const vk::raii::Buffer& buffer, vk::raii::Image& image, uint32_t width, uint32_t height)
{
	vk::BufferImageCopy region{};
	region.bufferOffset = 0;
	region.bufferRowLength = 0;
	region.bufferImageHeight = 0;
	region.imageSubresource.aspectMask = vk::ImageAspectFlagBits::eColor;
	region.imageSubresource.mipLevel = 0;
	region.imageSubresource.baseArrayLayer = 0;
	region.imageSubresource.layerCount = 1;
	region.imageOffset = vk::Offset3D(0, 0, 0);
	region.imageExtent = vk::Extent3D(width, height, 1);
	commandBuffer.copyBufferToImage(*buffer, *image, vk::ImageLayout::eTransferDstOptimal, region);
}

void VulkanRenderer::CreateDescriptorPool()
{
	std::array<vk::DescriptorPoolSize, 2> poolSize{};

	poolSize[0].type = vk::DescriptorType::eUniformBuffer;
	poolSize[0].descriptorCount = MAX_FRAME_IN_FLIGHT;

	poolSize[1].type = vk::DescriptorType::eCombinedImageSampler;
	poolSize[1].descriptorCount = MAX_FRAME_IN_FLIGHT;

	vk::DescriptorPoolCreateInfo poolInfo{};
	poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
	poolInfo.maxSets = MAX_FRAME_IN_FLIGHT;
	poolInfo.poolSizeCount = static_cast<uint32_t>(poolSize.size());
	poolInfo.pPoolSizes = poolSize.data();

	descriptorPool = vk::raii::DescriptorPool(device, poolInfo);
}
void VulkanRenderer::CreateDescriptorSets()
{
	std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAME_IN_FLIGHT, *descriptorSetLayout);
	vk::DescriptorSetAllocateInfo allocInfo;
	allocInfo.descriptorPool = *descriptorPool;
	allocInfo.descriptorSetCount = static_cast<uint32_t>(layouts.size());
	allocInfo.pSetLayouts = layouts.data();
	descriptorSets = device.allocateDescriptorSets(allocInfo);
	for (std::size_t i = 0; i < MAX_FRAME_IN_FLIGHT; i++)
	{
		vk::DescriptorBufferInfo bufferInfo;
		bufferInfo.buffer = *uniformBuffers[i];
		bufferInfo.offset = 0;
		bufferInfo.range = sizeof(UniformBufferObject);
		vk::DescriptorImageInfo imageInfo{};
		imageInfo.sampler = *textureSampler;
		imageInfo.imageView = *textureImageView;
		imageInfo.imageLayout = vk::ImageLayout::eShaderReadOnlyOptimal;
		std::array<vk::WriteDescriptorSet, 2> descriptorWrites;
		descriptorWrites[0].dstSet = *descriptorSets[i];
		descriptorWrites[0].dstBinding = 0;
		descriptorWrites[0].dstArrayElement = 0;
		descriptorWrites[0].descriptorCount = 1;
		descriptorWrites[0].descriptorType = vk::DescriptorType::eUniformBuffer;
		descriptorWrites[0].pBufferInfo = &bufferInfo;
		descriptorWrites[1].dstSet = *descriptorSets[i];
		descriptorWrites[1].dstBinding = 1;
		descriptorWrites[1].dstArrayElement = 0;
		descriptorWrites[1].descriptorCount = 1;
		descriptorWrites[1].descriptorType = vk::DescriptorType::eCombinedImageSampler;
		descriptorWrites[1].pImageInfo = &imageInfo;
		device.updateDescriptorSets(descriptorWrites, {});
	}

}
void VulkanRenderer::CreateCommandBuffer()
{
	vk::CommandBufferAllocateInfo allocInfo;
	allocInfo.commandPool = *commandPool;
	allocInfo.level = vk::CommandBufferLevel::ePrimary;
	allocInfo.commandBufferCount = MAX_FRAME_IN_FLIGHT;

	commandBuffers = vk::raii::CommandBuffers(device, allocInfo);
}

void VulkanRenderer::transition_image_layout(const vk::Image& image, vk::ImageLayout old_layout, vk::ImageLayout new_layout, vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask, vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask, vk::ImageAspectFlags    image_aspect_flags)
{
	vk::ImageMemoryBarrier2 barrier{};
	barrier.srcStageMask = src_stage_mask;
	barrier.srcAccessMask = src_access_mask;
	barrier.dstStageMask = dst_stage_mask;
	barrier.dstAccessMask = dst_access_mask;
	barrier.oldLayout = old_layout;
	barrier.newLayout = new_layout;
	barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
	barrier.image = image;

	barrier.subresourceRange.aspectMask = image_aspect_flags;
	barrier.subresourceRange.baseMipLevel = 0;
	barrier.subresourceRange.levelCount = 1;
	barrier.subresourceRange.baseArrayLayer = 0;
	barrier.subresourceRange.layerCount = 1;

	vk::DependencyInfo dependencyInfo{};
	dependencyInfo.dependencyFlags = {};
	dependencyInfo.imageMemoryBarrierCount = 1;
	dependencyInfo.pImageMemoryBarriers = &barrier;

	commandBuffers[current_frame].pipelineBarrier2(dependencyInfo);
}

void VulkanRenderer::recordCommandBuffer(uint32_t imageIndex)
{
	commandBuffers[current_frame].begin({});
	// Transition sang ColorAttachmentOptimal
	transition_image_layout(
		swapChainImages[imageIndex],
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		{},
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::ImageAspectFlagBits::eColor
	);
	transition_image_layout(
		*colorImage,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::ImageAspectFlagBits::eColor);
	transition_image_layout(
		*depthImage,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eDepthAttachmentOptimal,
		vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		vk::AccessFlagBits2::eDepthStencilAttachmentWrite,
		vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		vk::PipelineStageFlagBits2::eEarlyFragmentTests | vk::PipelineStageFlagBits2::eLateFragmentTests,
		vk::ImageAspectFlagBits::eDepth);


	vk::RenderingAttachmentInfo colorAttachment;
	if (msaaState)
	{
		colorAttachment.imageView = *colorImageView;
		colorAttachment.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
		colorAttachment.resolveMode = vk::ResolveModeFlagBits::eAverage;
		colorAttachment.resolveImageView = *swapChainImageViews[imageIndex];
		colorAttachment.resolveImageLayout = vk::ImageLayout::eColorAttachmentOptimal;
		colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
		colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
		colorAttachment.clearValue = clearColor;
	}
	else
	{
		colorAttachment.imageView = *swapChainImageViews[imageIndex];
		colorAttachment.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
		colorAttachment.loadOp = vk::AttachmentLoadOp::eClear;
		colorAttachment.storeOp = vk::AttachmentStoreOp::eStore;
		colorAttachment.clearValue = clearColor;
	}


	vk::RenderingAttachmentInfo depthAttachmentInfo{};
	depthAttachmentInfo.imageView = *depthImageView;
	depthAttachmentInfo.imageLayout = vk::ImageLayout::eDepthAttachmentOptimal;
	depthAttachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
	depthAttachmentInfo.storeOp = vk::AttachmentStoreOp::eDontCare;
	depthAttachmentInfo.clearValue = clearDepth;

	vk::RenderingInfo renderingInfo{};
	renderingInfo.renderArea.offset = vk::Offset2D(0, 0);
	renderingInfo.renderArea.extent = swapChainExtent;
	renderingInfo.layerCount = 1;
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &colorAttachment;
	renderingInfo.pDepthAttachment = &depthAttachmentInfo;

	commandBuffers[current_frame].beginRendering(renderingInfo);

	commandBuffers[current_frame].bindPipeline(
		vk::PipelineBindPoint::eGraphics,
		*graphicsPipeline);
	commandBuffers[current_frame].bindVertexBuffers(0, *vertexBuffer, { 0 });
	commandBuffers[current_frame].bindIndexBuffer(*indexBuffer, 0, vk::IndexTypeValue<decltype(indices)::value_type>::value);

	commandBuffers[current_frame].setViewport(0, vk::Viewport{ 0.0f, 0.0f, static_cast<float>(swapChainExtent.width), static_cast<float>(swapChainExtent.height), 0.0f, 1.0f });
	commandBuffers[current_frame].setScissor(0, vk::Rect2D{ vk::Offset2D{0, 0}, swapChainExtent });
	commandBuffers[current_frame].bindDescriptorSets(vk::PipelineBindPoint::eGraphics, *pipelineLayout, 0, *descriptorSets[current_frame], nullptr);
	//commandBuffers[current_frame].draw(vertices.size(), 1, 0, 0);
	commandBuffers[current_frame].drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
	commandBuffers[current_frame].endRendering();
	// Transition sang Present
	transition_image_layout(
		swapChainImages[imageIndex],
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::ImageLayout::ePresentSrcKHR,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		{},
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eBottomOfPipe,
		vk::ImageAspectFlagBits::eColor
	);

	commandBuffers[current_frame].end();
}

void VulkanRenderer::CreateSyncObjects()
{
	vk::FenceCreateInfo fenceInfo{};
	fenceInfo.flags = vk::FenceCreateFlagBits::eSignaled;
	for (unsigned int i = 0; i < MAX_FRAME_IN_FLIGHT; i++)
	{
		presentCompleteSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
		renderFinishedSemaphores.emplace_back(device, vk::SemaphoreCreateInfo());
		drawFences.emplace_back(device, fenceInfo);
	}
}

void VulkanRenderer::resetSwapChain()
{
	swapChainImageViews.clear();
	swapChainImages.clear();
	swapChain.clear();
}

void VulkanRenderer::recreateWindow()
{
	device.waitIdle();
	resetSwapChain();
	CreateSwapChain();
	CreateImageViews();
	CreateColorResources();
	CreateDepthResources();
}

void VulkanRenderer::updateUniformBuffer(uint32_t currentImage)
{
	UniformBufferObject ubo{};
	glm::vec3 obj_pos = { 10.0,0.0,0.0 };
	ubo.model = rotate(glm::mat4(1.0f),glm::radians(90.0f), glm::vec3(.0f, .0f, 1));
	ubo.model = glm::translate(ubo.model, obj_pos);
	
	{
		std::shared_lock<std::shared_mutex> mut{m_camera->GetMutex()};
		glm::vec3 cam_pos = glm::vec3(m_camera->GetPosition().x, m_camera->GetPosition().y, m_camera->GetPosition().z);
		glm::vec3 cam_target = glm::vec3((m_camera->GetPosition() + m_camera->GetForwardDirection()).x, (m_camera->GetPosition() + m_camera->GetForwardDirection()).y, (m_camera->GetPosition() + m_camera->GetForwardDirection()).z);
		glm::vec3 cam_up = glm::vec3(m_camera->GetUpAxis().x, m_camera->GetUpAxis().y, m_camera->GetUpAxis().z);
		ubo.view = lookAt(cam_pos, cam_target, cam_up);
		ubo.proj = glm::perspective(glm::radians(m_camera->GetFOV()), static_cast<float>(m_camera->GetWidth()) / static_cast<float>(m_camera->GetHeight()), 0.1f, 100.0f);
		ubo.proj[1][1] *= -1;
	}
	memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));

}

void VulkanRenderer::DrawFrame()
{

	current_frame = ++current_frame % MAX_FRAME_IN_FLIGHT;
	auto fenceResult = device.waitForFences(*drawFences[current_frame], vk::True, UINT64_MAX);
	if (fenceResult != vk::Result::eSuccess)
	{
		throw std::runtime_error("failed to wait for fence!");
	}
	auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, *presentCompleteSemaphores[current_frame], nullptr);
	if (result == vk::Result::eErrorOutOfDateKHR)
	{
		std::cout << "Window size change\n";
		recreateWindow();
		return;
	}
	if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
	{
		assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
		throw std::runtime_error("failed to acquire swap chain image!");
	}
	device.resetFences(*drawFences[current_frame]);
	updateVertexBuffer();
	updateUniformBuffer(current_frame);
	recordCommandBuffer(imageIndex);

	vk::PipelineStageFlags waitDestinationStageMask(vk::PipelineStageFlagBits::eColorAttachmentOutput);

	vk::SubmitInfo submitInfo;
	submitInfo.waitSemaphoreCount = 1;
	submitInfo.pWaitSemaphores = &*presentCompleteSemaphores[current_frame];
	submitInfo.pWaitDstStageMask = &waitDestinationStageMask;
	submitInfo.commandBufferCount = 1;
	submitInfo.pCommandBuffers = &*commandBuffers[current_frame];
	submitInfo.signalSemaphoreCount = 1;
	submitInfo.pSignalSemaphores = &*renderFinishedSemaphores[current_frame];

	graphicsQueue.submit(submitInfo, *drawFences[current_frame]);

	vk::PresentInfoKHR presentInfoKHR;
	presentInfoKHR.waitSemaphoreCount = 1;
	presentInfoKHR.pWaitSemaphores = &*renderFinishedSemaphores[current_frame];
	presentInfoKHR.swapchainCount = 1;
	presentInfoKHR.pSwapchains = &*swapChain;
	presentInfoKHR.pImageIndices = &imageIndex;
	presentInfoKHR.pResults = &result;
	result = graphicsQueue.presentKHR(presentInfoKHR);

	if ((result == vk::Result::eSuboptimalKHR) || (result == vk::Result::eErrorOutOfDateKHR))
	{
		recreateWindow();
		std::cout << "Window size change\n";

	}
	else
	{
		// There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
		assert(result == vk::Result::eSuccess);
	}
}

void VulkanRenderer::WaitForGPU()
{
	device.waitIdle();
}

bool VulkanRenderer::Init(WindowPointer window, WindowMethodsPointer methods, CameraPointer camera, RendererType type)
{
	m_window = window;
	m_methods = methods;
	m_camera = camera;
	m_type = type;
	if (m_window == nullptr) 
	{
		std::cout << "Window is null\n"; return false;
	}
	if (m_camera == nullptr) 
	{
		std::cout << "Camera is null\n"; return false;
	}
	if (m_methods == nullptr)
	{
		std::cout << "Methods is null\n"; return false;
	}
	m_methods->LoadAllLibrary(nullptr);
	SetType();
	CreateInstance();
	CreateSurface(m_window);
	PickPhysicalDevice();
	CreateLogicalDevice();
	CreateSwapChain();
	CreateImageViews();
	CreateTextureSampler();
	CreateDescriptorSetLayout();
	CreateColorResources();
	CreateDepthResources();
	CreateGraphicsPipeline();
	CreateCommandPool();
	CreateTextureImage();
	CreateTextureImageView();
	CreateVertexBuffer();
	CreateIndexBuffer();
	CreateUniformBuffers();
	CreateDescriptorPool();
	CreateDescriptorSets();
	CreateCommandBuffer();
	CreateSyncObjects();

	return true;
}

// addition function
std::vector<char> readFile(const std::string& filename)
{
	std::ifstream file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open()) {
		throw std::runtime_error("failed to open file " + filename);
	}
	std::vector<char> buffer(file.tellg());
	file.seekg(0, std::ios::beg);
	file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
	file.close();

	return buffer;

}
std::vector<const char*> VulkanRenderer::getRequiredInstanceExtensions()
{
	uint32_t sdlExtensionCount = 0;
	auto sdl_extensions = m_methods->GetInstanceExtensions(&sdlExtensionCount);

	std::vector extensions(sdl_extensions, sdl_extensions + sdlExtensionCount);

	return extensions;
}
vk::SurfaceFormatKHR chooseSwapSurfaceFormat(const std::vector<vk::SurfaceFormatKHR>& availableFormats) {
	const auto formatIt = std::ranges::find_if(
		availableFormats,
		[](const auto& format) { return format.format == vk::Format::eB8G8R8A8Srgb && format.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear; });
	return formatIt != availableFormats.end() ? *formatIt : availableFormats[0];
}
vk::PresentModeKHR chooseSwapPresentMode(std::vector<vk::PresentModeKHR> const& availablePresentModes)
{
	assert(std::ranges::any_of(availablePresentModes, [](auto presentMode) { return presentMode == vk::PresentModeKHR::eFifo; }));
	return std::ranges::any_of(availablePresentModes,
		[](const vk::PresentModeKHR value) { return vk::PresentModeKHR::eMailbox == value; }) ?
		vk::PresentModeKHR::eMailbox :
		vk::PresentModeKHR::eFifo;
}
SDL_Surface* FlipSurfaceVertical(SDL_Surface* src)
{
	if (!src)
		return nullptr;

	SDL_Surface* dst = SDL_CreateSurface(src->w, src->h, src->format);
	if (!dst)
		return nullptr;

	if (SDL_MUSTLOCK(src))
		SDL_LockSurface(src);

	if (SDL_MUSTLOCK(dst))
		SDL_LockSurface(dst);

	int bytesPerPixel = SDL_BYTESPERPIXEL(src->format);

	for (int y = 0; y < src->h; ++y)
	{
		Uint8* srcRow = static_cast<Uint8*>(src->pixels) + y * src->pitch;
		Uint8* dstRow = static_cast<Uint8*>(dst->pixels)
			+ (src->h - 1 - y) * dst->pitch;

		SDL_memcpy(dstRow, srcRow, src->w * bytesPerPixel);
	}

	if (SDL_MUSTLOCK(dst))
		SDL_UnlockSurface(dst);

	if (SDL_MUSTLOCK(src))
		SDL_UnlockSurface(src);

	return dst;
}