#include "VulkanInstance.h"

//Vulkan Instance
VulkanInstance::VulkanInstance()
{
	vertices =
	{
		{{-0.5f, 0.5f,0.0f}, {1.0f, 1.0f, 1.0f,1.0f}},
		{{0.5f, 0.5f,0.0f}, {0.0f, 1.0f, 0.0f,1.0f}},
		{{0.5f, -0.5f,0.0f}, {0.0f, 0.0f, 1.0f,1.0f}},
		{{-0.5f,-1.0f,0.0f},{1.0f,0.0f,0.0f,1.0f}}
	};
	indices = { 0,1,2,0,2,3 };
}
void VulkanInstance::CreateInstance()
{
	//Create Vulkan instance
	constexpr vk::ApplicationInfo appInfo{ "Hello Triangle", VK_MAKE_VERSION(1, 0, 0),
		"No Engine",VK_MAKE_VERSION(1, 0, 0),  vk::ApiVersion13 };
	Uint32 extensionCount = 0;
	const char* const* extensions = SDL_Vulkan_GetInstanceExtensions(&extensionCount);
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

void VulkanInstance::CreateSurface(SDL_Window* window)
{
	VkSurfaceKHR rawSurface;
	SDL_Vulkan_CreateSurface(window, *instance, nullptr, &rawSurface);
	surface = vk::raii::SurfaceKHR(instance, rawSurface);
}

bool VulkanInstance::isDeviceSuitable(const vk::raii::PhysicalDevice& physicalDevice)
{
	auto deviceProperties = physicalDevice.getProperties();
	std::cout << "Device Name: " << deviceProperties.deviceName.data() << std::endl;
	auto deviceFeatures = physicalDevice.getFeatures();
	auto deviceFeature2 = physicalDevice.getFeatures2();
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
	auto const& vulkanEXT = deviceFeatures2.get<vk::PhysicalDeviceExtendedDynamicStateFeaturesEXT>();
	auto const& vulkan13 = deviceFeatures2.get<vk::PhysicalDeviceVulkan13Features>();
	bool supportsFeatures = vulkan11.shaderDrawParameters
		&& vulkanEXT.extendedDynamicState
		&& vulkan13.dynamicRendering;


	return supportsAllRequiredExtensions && supportsGraphics && supportsVulkan13 && supportsFeatures;
}

void VulkanInstance::PickPhysicalDevice()
{
	std::vector<vk::raii::PhysicalDevice> physicalDevices = instance.enumeratePhysicalDevices();
	auto const devIter = std::ranges::find_if(physicalDevices, [&](auto const& physicalDevice) { return isDeviceSuitable(physicalDevice); });
	if (devIter == physicalDevices.end())
	{
		throw std::runtime_error("failed to find a suitable GPU!");
	}
	physicalDevice = *devIter;
}

void VulkanInstance::CreateLogicalDevice()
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
void VulkanInstance::CreateSwapChain()
{
	auto formats = physicalDevice.getSurfaceFormatsKHR(surface);
	auto surfaceFormat = chooseSwapSurfaceFormat(formats);
	auto modes = physicalDevice.getSurfacePresentModesKHR(surface);
	auto capabilities = physicalDevice.getSurfaceCapabilitiesKHR(surface);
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

void VulkanInstance::CreateImageViews()
{
	swapChainImages = swapChain.getImages();
	assert(swapChainImageViews.empty());
	vk::ImageViewCreateInfo createInfo{};
	auto formats = physicalDevice.getSurfaceFormatsKHR(surface);
	auto surfaceFormat = chooseSwapSurfaceFormat(formats);
	createInfo.viewType = vk::ImageViewType::e2D;
	createInfo.format = surfaceFormat.format;
	createInfo.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
	createInfo.subresourceRange.baseMipLevel = 0;
	createInfo.subresourceRange.levelCount = 1;
	createInfo.subresourceRange.baseArrayLayer = 0;
	createInfo.subresourceRange.layerCount = 1;
	for (auto const& image : swapChainImages)
	{
		createInfo.setImage(image);
		swapChainImageViews.emplace_back(device, createInfo);
	}
}

void VulkanInstance::CreateDescriptorSetLayout()
{
	vk::DescriptorSetLayoutBinding uboLayoutBinding;
	uboLayoutBinding.binding = 0;
	uboLayoutBinding.descriptorType = vk::DescriptorType::eUniformBuffer;
	uboLayoutBinding.descriptorCount = 1;
	uboLayoutBinding.stageFlags = vk::ShaderStageFlagBits::eVertex;
	vk::DescriptorSetLayoutCreateInfo layoutInfo;
	layoutInfo.bindingCount = 1;
	layoutInfo.pBindings = &uboLayoutBinding;
	descriptorSetLayout = vk::raii::DescriptorSetLayout(device, layoutInfo);
	vk::PipelineLayoutCreateInfo pipelineLayoutInfo;
	pipelineLayoutInfo.setLayoutCount = 1;
	pipelineLayoutInfo.pSetLayouts = &*descriptorSetLayout;
	pipelineLayoutInfo.pushConstantRangeCount = 0;
	pipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

}

vk::raii::ShaderModule VulkanInstance::createShaderModule(const std::vector<char>& code) const
{
	vk::ShaderModuleCreateInfo createInfo{};
	createInfo.codeSize = code.size();
	createInfo.pCode = reinterpret_cast<uint32_t const*>(code.data());
	return vk::raii::ShaderModule(device, createInfo);
}

void VulkanInstance::CreateGraphicsPipeline()
{
	std::string src = "shaders/hlsl/compiled/";

	auto vertShaderCode = readFile(src + "vertMyShader.spv");
	auto fragShaderCode = readFile(src + "fragMyShader.spv");

	auto vertShaderModule = createShaderModule(vertShaderCode);
	auto fragShaderModule = createShaderModule(fragShaderCode);

	vk::PipelineShaderStageCreateInfo vertShaderStageInfo{};
	vertShaderStageInfo.stage = vk::ShaderStageFlagBits::eVertex;
	vertShaderStageInfo.module = vertShaderModule;
	vertShaderStageInfo.pName = "vertMain";
	vk::PipelineShaderStageCreateInfo fragShaderStageInfo{};
	fragShaderStageInfo.stage = vk::ShaderStageFlagBits::eFragment;
	fragShaderStageInfo.module = fragShaderModule;
	fragShaderStageInfo.pName = "fragMain";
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

	vk::raii::PipelineLayout pipelineLayout = nullptr;

	vk::PipelineLayoutCreateInfo pipelineLayoutInfo{};
	pipelineLayoutInfo.setLayoutCount = 0;
	pipelineLayoutInfo.pushConstantRangeCount = 0;
	pipelineLayout = vk::raii::PipelineLayout(device, pipelineLayoutInfo);

	vk::PipelineMultisampleStateCreateInfo multisampling;
	multisampling.rasterizationSamples = vk::SampleCountFlagBits::e1;
	multisampling.sampleShadingEnable = vk::False;

	vk::PipelineColorBlendStateCreateInfo colorBlending;
	colorBlending.logicOpEnable = vk::False;
	colorBlending.logicOp = vk::LogicOp::eCopy;
	colorBlending.attachmentCount = 1;
	colorBlending.pAttachments = &colorBlendAttachment;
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
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().layout = pipelineLayout;
	pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>().renderPass = nullptr;
	pipelineCreateInfoChain.get<vk::PipelineRenderingCreateInfo>().colorAttachmentCount = 1;
	pipelineCreateInfoChain.get<vk::PipelineRenderingCreateInfo>().pColorAttachmentFormats = &swapChainSurfaceFormat.format;

	graphicsPipeline = vk::raii::Pipeline(device, nullptr, pipelineCreateInfoChain.get<vk::GraphicsPipelineCreateInfo>());
}

void VulkanInstance::CreateCommandPool()
{
	vk::CommandPoolCreateInfo poolInfo;
	poolInfo.flags = vk::CommandPoolCreateFlagBits::eResetCommandBuffer;
	poolInfo.queueFamilyIndex = queueIndex;
	commandPool = vk::raii::CommandPool(device, poolInfo);
}

uint32_t VulkanInstance::findMemoryType(uint32_t typeFilter, vk::MemoryPropertyFlags properties) {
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
std::pair<vk::raii::Buffer, vk::raii::DeviceMemory> VulkanInstance::createBuffer(vk::DeviceSize size, vk::BufferUsageFlags usage, vk::MemoryPropertyFlags properties)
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
void VulkanInstance::copyBuffer(vk::raii::Buffer& src, vk::raii::Buffer& dst, std::size_t sizeBuffer)
{
	vk::CommandBufferAllocateInfo allocInfo;
	allocInfo.commandPool = commandPool;
	allocInfo.level = vk::CommandBufferLevel::ePrimary;
	allocInfo.commandBufferCount = 1;
	vk::raii::CommandBuffer commandCopyBuffer = std::move(device.allocateCommandBuffers(allocInfo).front());
	vk::CommandBufferBeginInfo beginInfo;
	beginInfo.flags = vk::CommandBufferUsageFlagBits::eOneTimeSubmit;
	commandCopyBuffer.begin(beginInfo);

	commandCopyBuffer.copyBuffer(*src, *dst, vk::BufferCopy(0, 0, sizeBuffer));
	commandCopyBuffer.end();
	vk::SubmitInfo sbInfo;
	sbInfo.commandBufferCount = 1;
	sbInfo.pCommandBuffers = &*commandCopyBuffer;

	graphicsQueue.submit(sbInfo,nullptr);
	WaitForGPU();

}
void VulkanInstance::CreateVertexBuffer()
{
	std::size_t sizeBuffer = vertices.size() * sizeof(vertices[0]);
	auto [stagingBuffer, stagingBufferMemory] = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
	std::tie(vertexBuffer,vertexBufferMemory) = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eVertexBuffer|vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal );
	void* data = stagingBufferMemory.mapMemory(0, sizeBuffer);
	memcpy(data, vertices.data(), sizeBuffer);
	stagingBufferMemory.unmapMemory();
	copyBuffer(stagingBuffer, vertexBuffer, sizeBuffer);

}

void VulkanInstance::CreateIndexBuffer()
{

	std::size_t sizeBuffer = indices.size() * sizeof(indices[0]);
	auto [stagingBuffer, stagingBufferMemory] = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eTransferSrc, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent);
	std::tie(indexBuffer, indexBufferMemory) = createBuffer(sizeBuffer, vk::BufferUsageFlagBits::eIndexBuffer | vk::BufferUsageFlagBits::eTransferDst, vk::MemoryPropertyFlagBits::eDeviceLocal);
	void* data = stagingBufferMemory.mapMemory(0, sizeBuffer);
	memcpy(data, indices.data(), sizeBuffer);
	stagingBufferMemory.unmapMemory();
	copyBuffer(stagingBuffer, indexBuffer, sizeBuffer);
}

void VulkanInstance::CreateUniformBuffers()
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

void VulkanInstance::CreateDescriptorPool()
{
	vk::DescriptorPoolSize poolSize;
	poolSize.type = vk::DescriptorType::eUniformBuffer;
	poolSize.descriptorCount = MAX_FRAME_IN_FLIGHT;

	vk::DescriptorPoolCreateInfo poolInfo;
	poolInfo.flags = vk::DescriptorPoolCreateFlagBits::eFreeDescriptorSet;
	poolInfo.maxSets = MAX_FRAME_IN_FLIGHT;
	poolInfo.poolSizeCount = 1;
	poolInfo.pPoolSizes = &poolSize;
	descriptorPool = vk::raii::DescriptorPool(device, poolInfo);
}
void VulkanInstance::CreateDescriptorSets()
{
	std::vector<vk::DescriptorSetLayout> layouts(MAX_FRAME_IN_FLIGHT, *descriptorSetLayout);
	vk::DescriptorSetAllocateInfo allocInfo;
	allocInfo.descriptorPool = descriptorPool;
	allocInfo.descriptorSetCount = static_cast<uint32_t>(layouts.size());
	allocInfo.pSetLayouts = layouts.data();
	descriptorSets = device.allocateDescriptorSets(allocInfo);
	for (std::size_t i = 0; i < MAX_FRAME_IN_FLIGHT; i++)
	{
		vk::DescriptorBufferInfo bufferInfo;
		bufferInfo.buffer = uniformBuffers[i];
		bufferInfo.offset = 0;
		bufferInfo.range = sizeof(UniformBufferObject);
		vk::WriteDescriptorSet descriptorWrite;
		descriptorWrite.dstSet = descriptorSets[i];
		descriptorWrite.dstBinding = 0;
		descriptorWrite.dstArrayElement = 0;
		descriptorWrite.descriptorCount = 1;
		descriptorWrite.descriptorType = vk::DescriptorType::eUniformBuffer;
		descriptorWrite.pBufferInfo = &bufferInfo;
		device.updateDescriptorSets(descriptorWrite, {});
	}

}
void VulkanInstance::CreateCommandBuffer()
{
	vk::CommandBufferAllocateInfo allocInfo;
	allocInfo.commandPool = commandPool;
	allocInfo.level = vk::CommandBufferLevel::ePrimary;
	allocInfo.commandBufferCount = MAX_FRAME_IN_FLIGHT;

	commandBuffers = vk::raii::CommandBuffers(device, allocInfo);
}

void VulkanInstance::transition_image_layout(uint32_t imageIndex, vk::ImageLayout old_layout, vk::ImageLayout new_layout, vk::AccessFlags2 src_access_mask, vk::AccessFlags2 dst_access_mask, vk::PipelineStageFlags2 src_stage_mask, vk::PipelineStageFlags2 dst_stage_mask)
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
	barrier.image = swapChainImages[imageIndex];

	barrier.subresourceRange.aspectMask = vk::ImageAspectFlagBits::eColor;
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

void VulkanInstance::RecordCommandBuffer(uint32_t imageIndex)
{
	commandBuffers[current_frame].begin({});
	// Transition sang ColorAttachmentOptimal
	transition_image_layout(
		imageIndex,
		vk::ImageLayout::eUndefined,
		vk::ImageLayout::eColorAttachmentOptimal,
		{},
		vk::AccessFlagBits2::eColorAttachmentWrite,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eColorAttachmentOutput
	);

	vk::ClearValue clearColor =	vk::ClearColorValue(std::array<float, 4>{1.0f, 0.5f, 0.2f, 1.0f});

	vk::RenderingAttachmentInfo attachmentInfo{};
	attachmentInfo.imageView = swapChainImageViews[imageIndex];
	attachmentInfo.imageLayout = vk::ImageLayout::eColorAttachmentOptimal;
	attachmentInfo.loadOp = vk::AttachmentLoadOp::eClear;
	attachmentInfo.storeOp = vk::AttachmentStoreOp::eStore;
	attachmentInfo.clearValue = clearColor;

	vk::RenderingInfo renderingInfo{};
	renderingInfo.renderArea.offset = vk::Offset2D(0, 0);
	renderingInfo.renderArea.extent = swapChainExtent;
	renderingInfo.layerCount = 1;
	renderingInfo.colorAttachmentCount = 1;
	renderingInfo.pColorAttachments = &attachmentInfo;

	commandBuffers[current_frame].beginRendering(renderingInfo);

	commandBuffers[current_frame].bindPipeline(
		vk::PipelineBindPoint::eGraphics,
		*graphicsPipeline);
	commandBuffers[current_frame].bindVertexBuffers(0, *vertexBuffer, {0});
	commandBuffers[current_frame].bindIndexBuffer(*indexBuffer, 0, vk::IndexType::eUint16);

	commandBuffers[current_frame].setViewport(0, vk::Viewport{ 0.0f, 0.0f, static_cast<float>(swapChainExtent.width), static_cast<float>(swapChainExtent.height), 0.0f, 1.0f });
	commandBuffers[current_frame].setScissor(0, vk::Rect2D{ vk::Offset2D{0, 0}, swapChainExtent });

	//commandBuffers[current_frame].draw(vertices.size(), 1, 0, 0);
	commandBuffers[current_frame].drawIndexed(static_cast<uint32_t>(indices.size()), 1, 0, 0, 0);
	commandBuffers[current_frame].endRendering();
	// Transition sang Present
	transition_image_layout(
		imageIndex,
		vk::ImageLayout::eColorAttachmentOptimal,
		vk::ImageLayout::ePresentSrcKHR,
		vk::AccessFlagBits2::eColorAttachmentWrite,
		{},
		vk::PipelineStageFlagBits2::eColorAttachmentOutput,
		vk::PipelineStageFlagBits2::eBottomOfPipe
	);

	commandBuffers[current_frame].end();
}

void VulkanInstance::CreateSyncObjects()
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

void VulkanInstance::ResetSwapChain()
{
	swapChainImageViews.clear();
	swapChainImages.clear();
	swapChain.clear();
}

void VulkanInstance::RecreateSwapChain()
{
	device.waitIdle();
	ResetSwapChain();
	CreateSwapChain();
	CreateImageViews();
}

void VulkanInstance::updateUniformBuffer(uint32_t currentImage)
{
	static auto startTime = std::chrono::high_resolution_clock::now();

	auto currentTime = std::chrono::high_resolution_clock::now();
	float time = std::chrono::duration<float, std::chrono::seconds::period>(currentTime - startTime).count();
	UniformBufferObject ubo{};
	ubo.model = rotate(glm::mat4(1.0f), time * glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	ubo.view = lookAt(glm::vec3(2.0f, 2.0f, 2.0f), glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 0.0f, 1.0f));
	ubo.proj =
		glm::perspective(glm::radians(60.0f), static_cast<float>(swapChainExtent.width) / static_cast<float>(swapChainExtent.height), 0.1f, 10.0f);
	ubo.proj[1][1] *= -1;
	memcpy(uniformBuffersMapped[currentImage], &ubo, sizeof(ubo));
}

void VulkanInstance::DrawFrame()
{
	current_frame = ++current_frame % MAX_FRAME_IN_FLIGHT;
	auto fenceResult = device.waitForFences(*drawFences[current_frame], vk::True, UINT64_MAX);
	if (fenceResult != vk::Result::eSuccess)
	{
		throw std::runtime_error("failed to wait for fence!");
	}
	auto [result, imageIndex] = swapChain.acquireNextImage(UINT64_MAX, presentCompleteSemaphores[current_frame], nullptr);
	if (result == vk::Result::eErrorOutOfDateKHR)
	{
		std::cout << "Window size change\n";
		RecreateSwapChain();
		return;
	}
	if (result != vk::Result::eSuccess && result != vk::Result::eSuboptimalKHR)
	{
		assert(result == vk::Result::eTimeout || result == vk::Result::eNotReady);
		throw std::runtime_error("failed to acquire swap chain image!");
	}
	device.resetFences(*drawFences[current_frame]);
	updateUniformBuffer(imageIndex);
	RecordCommandBuffer(imageIndex);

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
		RecreateSwapChain();
		std::cout << "Window size change\n";
		
	}
	else
	{
		// There are no other success codes than eSuccess; on any error code, presentKHR already threw an exception.
		assert(result == vk::Result::eSuccess);
	}
}

void VulkanInstance::WaitForGPU()
{
	device.waitIdle();
}


// addition function
std::vector<char> readFile(const std::string& filename)
{
	std::ifstream file(filename, std::ios::ate | std::ios::binary);

	if (!file.is_open()) {
		throw std::runtime_error("failed to open file "+ filename);
	}
	std::vector<char> buffer(file.tellg());
	file.seekg(0, std::ios::beg);
	file.read(buffer.data(), static_cast<std::streamsize>(buffer.size()));
	file.close();

	return buffer;

}
std::vector<const char*> getRequiredInstanceExtensions()
{
	uint32_t sdlExtensionCount = 0;
	auto sdl_extensions = SDL_Vulkan_GetInstanceExtensions(&sdlExtensionCount);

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
