//    Copyright 2025 olokreZ ( Долгополов Василий Васильевич | Dolgopolov Vasily Vasilievich )
//
//    Licensed under the Apache License, Version 2.0 (the "License");
//    you may not use this file except in compliance with the License.
//    You may obtain a copy of the License at
//
//        http://www.apache.org/licenses/LICENSE-2.0
//
//    Unless required by applicable law or agreed to in writing, software
//    distributed under the License is distributed on an "AS IS" BASIS,
//    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
//    See the License for the specific language governing permissions and
//    limitations under the License.

//
// Created by olokr on 09.02.2025.
//

#include "tier0/dbg.h"
#include "tier0/platform.h"
#include "tier0/valve_minmax_off.h"

#include <render/windowmgr.h>

#define GLFW_INCLUDE_NONE

// glfw
#include <GLFW/glfw3.h>
#include <GLFW/glfw3native.h>

// vulkan
#include <vulkan/vulkan.hpp>

// glm
#include <glm/vec2.hpp>
#include <glm/vec3.hpp>
#include <glm/vec4.hpp>

// stl
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iostream>
#include <optional>
#include <set>
#include <stdexcept>
#include <vector>

// memdbgon must be the last include file in a .cpp file!!!
#include "tier0/memdbgon.h"

// Размеры окна
constexpr uint32 WIDTH		      = 800;
constexpr uint32 HEIGHT		      = 600;
constexpr int32	 MAX_FRAMES_IN_FLIGHT = 2;

// Слои валидации (если нужны)
const std::vector< const char* > validationLayers = { "VK_LAYER_KHRONOS_validation" };

// Расширение, необходимое для swap‑chain
const std::vector< const char* > deviceExtensions = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };

#ifdef NDEBUG
constexpr bool enableValidationLayers = false;
#else
constexpr bool enableValidationLayers = true;
#endif

// Структура для индексов очередей (графическая и презентационная)
struct SQueueFamilyIndices
{
	std::optional< uint32 > graphicsFamily;
	std::optional< uint32 > presentFamily;

	bool isComplete( ) const { return graphicsFamily.has_value( ) && presentFamily.has_value( ); }
};

// Структура для описания поддержки swap‑chain
struct SSwapChainSupportDetails
{
	vk::SurfaceCapabilitiesKHR	    capabilities;
	std::vector< vk::SurfaceFormatKHR > formats;
	std::vector< vk::PresentModeKHR >   presentModes;
};

// Структура вершины
struct Vertex
{
	glm::vec2 pos;
	ALIGN16 glm::vec4 color;

	static vk::VertexInputBindingDescription getBindingDescription( ) { return vk::VertexInputBindingDescription( 0, sizeof( Vertex ), vk::VertexInputRate::eVertex ); }

	static std::array< vk::VertexInputAttributeDescription, 2 > getAttributeDescriptions( )
	{
		std::array< vk::VertexInputAttributeDescription, 2 > attributeDescriptions{ };
		attributeDescriptions[ 0 ] = vk::VertexInputAttributeDescription( 0, 0, vk::Format::eR32G32Sfloat, offsetof( Vertex, pos ) );
		attributeDescriptions[ 1 ] = vk::VertexInputAttributeDescription( 1, 0, vk::Format::eR32G32B32Sfloat, offsetof( Vertex, color ) );
		return attributeDescriptions;
	}
};

// Vertex CT Asserts
COMPILE_TIME_ASSERT( sizeof( Vertex ) == 32 );
COMPILE_TIME_ASSERT( __builtin_offsetof( Vertex, color ) % 16 == 0 );

// Данные для треугольника
const std::vector< Vertex > vertices = {
	{{ 0.0f, -0.5f }, { 1.0f, 0.0f, 0.0f, 1.f }},
	{{ 0.5f, 0.5f },  { 0.0f, 1.0f, 0.0f, 1.f }},
	       {{ -0.5f, 0.5f }, { 0.0f, 0.0f, 1.0f, 1.f }}
};

class VulkanApp
{
public:
	void run( )
	{
		initWindow( );
		initVulkan( );
		mainLoop( );
		cleanup( );
	}

private:
	GLFWwindow* window;

	vk::UniqueInstance		       instance;
	vk::PhysicalDevice		       physicalDevice;
	vk::UniqueDevice		       device;
	vk::Queue			       graphicsQueue;
	vk::Queue			       presentQueue;
	vk::UniqueSurfaceKHR		       surface;
	vk::UniqueSwapchainKHR		       swapChain;
	std::vector< vk::Image >	       swapChainImages;
	vk::Format			       swapChainImageFormat;
	vk::Extent2D			       swapChainExtent;
	std::vector< vk::UniqueImageView >     swapChainImageViews;
	vk::UniqueRenderPass		       renderPass;
	vk::UniquePipelineLayout	       pipelineLayout;
	vk::UniquePipeline		       graphicsPipeline;
	std::vector< vk::UniqueFramebuffer >   swapChainFramebuffers;
	vk::UniqueCommandPool		       commandPool;
	std::vector< vk::UniqueCommandBuffer > commandBuffers;

	vk::UniqueBuffer       vertexBuffer;
	vk::UniqueDeviceMemory vertexBufferMemory;

	std::vector< vk::UniqueSemaphore > imageAvailableSemaphores;
	std::vector< vk::UniqueSemaphore > renderFinishedSemaphores;
	std::vector< vk::UniqueFence >	   inFlightFences;
	size_t				   currentFrame = 0;

	// Инициализация GLFW‑окна
	void initWindow( )
	{
		glfwInit( );
		glfwWindowHint( GLFW_CLIENT_API, GLFW_NO_API );	   // Отключаем OpenGL
		window = glfwCreateWindow( WIDTH, HEIGHT, "Vulkan Triangle", nullptr, nullptr );
	}

	// Основная инициализация Vulkan
	void initVulkan( )
	{
		createInstance( );
		createSurface( );
		pickPhysicalDevice( );
		createLogicalDevice( );
		createSwapChain( );
		createImageViews( );
		createRenderPass( );
		createGraphicsPipeline( );
		createFramebuffers( );
		createCommandPool( );
		createVertexBuffer( );
		createCommandBuffers( );
		createSyncObjects( );
	}

	// Главный цикл приложения
	void mainLoop( )
	{
		while ( !glfwWindowShouldClose( window ) ) {
			glfwPollEvents( );
			drawFrame( );
		}
		device->waitIdle( );
	}

	// Очистка ресурсов (благодаря vk::Unique* очистка происходит автоматически)
	void cleanup( )
	{
		glfwDestroyWindow( window );
		glfwTerminate( );
	}

	// Функция чтения файла (для загрузки SPIR-V шейдеров)
	std::vector< char > readFile( const std::string& filename )
	{
		std::ifstream file( filename, std::ios::ate | std::ios::binary );
		if ( !file.is_open( ) ) throw std::runtime_error( "Не удалось открыть файл: " + filename );

		size_t		    fileSize = ( size_t )file.tellg( );
		std::vector< char > buffer( fileSize );
		file.seekg( 0 );
		file.read( buffer.data( ), fileSize );
		file.close( );
		return buffer;
	}

	// Создание инстанса Vulkan
	void createInstance( )
	{
		vk::ApplicationInfo    appInfo( "Vulkan Triangle", 1, "No Engine", 1, VK_API_VERSION_1_0 );
		vk::InstanceCreateInfo createInfo( { }, &appInfo );

		// Расширения, необходимые GLFW
		uint32_t		   glfwExtensionCount = 0;
		const char**		   glfwExtensions     = glfwGetRequiredInstanceExtensions( &glfwExtensionCount );
		std::vector< const char* > extensions( glfwExtensions, glfwExtensions + glfwExtensionCount );
		if ( enableValidationLayers ) extensions.push_back( VK_EXT_DEBUG_UTILS_EXTENSION_NAME );
		createInfo.setPEnabledExtensionNames( extensions );

		if ( enableValidationLayers ) createInfo.setPEnabledLayerNames( validationLayers );

		instance = vk::createInstanceUnique( createInfo );
	}

	// Создание поверхности для окна
	void createSurface( )
	{
		VkSurfaceKHR rawSurface;
		if ( glfwCreateWindowSurface( instance.get( ), window, nullptr, &rawSurface ) != VK_SUCCESS ) throw std::runtime_error( "Не удалось создать окно поверхности!" );
		surface = vk::UniqueSurfaceKHR( rawSurface, instance.get( ) );
	}

	// Выбор физического устройства (GPU)
	void pickPhysicalDevice( )
	{
		auto devices = instance->enumeratePhysicalDevices( );
		if ( devices.empty( ) ) throw std::runtime_error( "Не найдено устройств, поддерживающих Vulkan!" );

		for ( const auto& deviceCandidate : devices ) {
			if ( isDeviceSuitable( deviceCandidate ) ) {
				physicalDevice = deviceCandidate;
				break;
			}
		}
		if ( !physicalDevice ) throw std::runtime_error( "Не удалось найти подходящее физическое устройство!" );
	}

	bool isDeviceSuitable( const vk::PhysicalDevice& deviceCandidate )
	{
		SQueueFamilyIndices indices		= findQueueFamilies( deviceCandidate );
		bool		    extensionsSupported = checkDeviceExtensionSupport( deviceCandidate );

		bool swapChainAdequate = false;
		if ( extensionsSupported ) {
			SSwapChainSupportDetails swapChainSupport = querySwapChainSupport( deviceCandidate );
			swapChainAdequate			  = !swapChainSupport.formats.empty( ) && !swapChainSupport.presentModes.empty( );
		}
		return indices.isComplete( ) && extensionsSupported && swapChainAdequate;
	}

	SQueueFamilyIndices findQueueFamilies( const vk::PhysicalDevice& deviceCandidate )
	{
		SQueueFamilyIndices indices;
		auto		    queueFamilies = deviceCandidate.getQueueFamilyProperties( );
		int		    i		  = 0;
		for ( const auto& queueFamily : queueFamilies ) {
			if ( queueFamily.queueFlags & vk::QueueFlagBits::eGraphics ) indices.graphicsFamily = i;

			VkBool32 presentSupport = deviceCandidate.getSurfaceSupportKHR( i, surface.get( ) );
			if ( presentSupport ) indices.presentFamily = i;

			if ( indices.isComplete( ) ) break;
			i++;
		}
		return indices;
	}

	bool checkDeviceExtensionSupport( const vk::PhysicalDevice& deviceCandidate )
	{
		auto			availableExtensions = deviceCandidate.enumerateDeviceExtensionProperties( );
		std::set< std::string > requiredExtensions( deviceExtensions.begin( ), deviceExtensions.end( ) );
		for ( const auto& extension : availableExtensions ) requiredExtensions.erase( extension.extensionName );
		return requiredExtensions.empty( );
	}

	SSwapChainSupportDetails querySwapChainSupport( const vk::PhysicalDevice& deviceCandidate )
	{
		SSwapChainSupportDetails details;
		details.capabilities = deviceCandidate.getSurfaceCapabilitiesKHR( surface.get( ) );
		details.formats	     = deviceCandidate.getSurfaceFormatsKHR( surface.get( ) );
		details.presentModes = deviceCandidate.getSurfacePresentModesKHR( surface.get( ) );
		return details;
	}

	// Создание логического устройства
	void createLogicalDevice( )
	{
		SQueueFamilyIndices			 indices	     = findQueueFamilies( physicalDevice );
		std::set< uint32_t >			 uniqueQueueFamilies = { indices.graphicsFamily.value( ), indices.presentFamily.value( ) };
		std::vector< vk::DeviceQueueCreateInfo > queueCreateInfos;
		float					 queuePriority = 1.0f;
		for ( uint32_t queueFamily : uniqueQueueFamilies ) queueCreateInfos.push_back( vk::DeviceQueueCreateInfo( { }, queueFamily, 1, &queuePriority ) );

		std::vector< const char* > _{ };

		vk::PhysicalDeviceFeatures deviceFeatures{ };
		vk::DeviceCreateInfo	   createInfo( { }, queueCreateInfos, enableValidationLayers ? validationLayers : _, deviceExtensions, &deviceFeatures );
		device = physicalDevice.createDeviceUnique( createInfo );

		graphicsQueue = device->getQueue( indices.graphicsFamily.value( ), 0 );
		presentQueue  = device->getQueue( indices.presentFamily.value( ), 0 );
	}

	// Создание swap‑chain
	void createSwapChain( )
	{
		SSwapChainSupportDetails swapChainSupport = querySwapChainSupport( physicalDevice );
		vk::SurfaceFormatKHR	 surfaceFormat	  = chooseSwapSurfaceFormat( swapChainSupport.formats );
		vk::PresentModeKHR	 presentMode	  = chooseSwapPresentMode( swapChainSupport.presentModes );
		vk::Extent2D		 extent		  = chooseSwapExtent( swapChainSupport.capabilities );

		uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;
		if ( swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount ) imageCount = swapChainSupport.capabilities.maxImageCount;

		vk::SwapchainCreateInfoKHR createInfo( { }, surface.get( ), imageCount, surfaceFormat.format, surfaceFormat.colorSpace, extent, 1, vk::ImageUsageFlagBits::eColorAttachment );

		SQueueFamilyIndices indices		 = findQueueFamilies( physicalDevice );
		uint32_t	    queueFamilyIndices[] = { indices.graphicsFamily.value( ), indices.presentFamily.value( ) };
		if ( indices.graphicsFamily != indices.presentFamily ) {
			createInfo.imageSharingMode	 = vk::SharingMode::eConcurrent;
			createInfo.queueFamilyIndexCount = 2;
			createInfo.pQueueFamilyIndices	 = queueFamilyIndices;
		} else {
			createInfo.imageSharingMode = vk::SharingMode::eExclusive;
		}

		createInfo.preTransform	  = swapChainSupport.capabilities.currentTransform;
		createInfo.compositeAlpha = vk::CompositeAlphaFlagBitsKHR::eOpaque;
		createInfo.presentMode	  = presentMode;
		createInfo.clipped	  = VK_TRUE;

		swapChain	     = device->createSwapchainKHRUnique( createInfo );
		swapChainImages	     = device->getSwapchainImagesKHR( swapChain.get( ) );
		swapChainImageFormat = surfaceFormat.format;
		swapChainExtent	     = extent;
	}

	vk::SurfaceFormatKHR chooseSwapSurfaceFormat( const std::vector< vk::SurfaceFormatKHR >& availableFormats )
	{
		for ( const auto& availableFormat : availableFormats )
			if ( availableFormat.format == vk::Format::eB8G8R8A8Unorm && availableFormat.colorSpace == vk::ColorSpaceKHR::eSrgbNonlinear ) return availableFormat;
		return availableFormats[ 0 ];
	}

	vk::PresentModeKHR chooseSwapPresentMode( const std::vector< vk::PresentModeKHR >& availablePresentModes )
	{
		for ( const auto& availablePresentMode : availablePresentModes )
			if ( availablePresentMode == vk::PresentModeKHR::eMailbox ) return availablePresentMode;
		return vk::PresentModeKHR::eFifo;
	}

	vk::Extent2D chooseSwapExtent( const vk::SurfaceCapabilitiesKHR& capabilities )
	{
		if ( capabilities.currentExtent.width != UINT32_MAX ) return capabilities.currentExtent;
		else {
			int width, height;
			glfwGetFramebufferSize( window, &width, &height );
			vk::Extent2D actualExtent = { static_cast< uint32_t >( width ), static_cast< uint32_t >( height ) };
			actualExtent.width	  = std::max( capabilities.minImageExtent.width, std::min( capabilities.maxImageExtent.width, actualExtent.width ) );
			actualExtent.height	  = std::max( capabilities.minImageExtent.height, std::min( capabilities.maxImageExtent.height, actualExtent.height ) );
			return actualExtent;
		}
	}

	// Создание image view для каждого изображения swap‑chain
	void createImageViews( )
	{
		swapChainImageViews.resize( swapChainImages.size( ) );
		for ( size_t i = 0; i < swapChainImages.size( ); i++ ) {
			vk::ImageViewCreateInfo createInfo( { }, swapChainImages[ i ], vk::ImageViewType::e2D, swapChainImageFormat, vk::ComponentMapping( ), vk::ImageSubresourceRange( vk::ImageAspectFlagBits::eColor, 0, 1, 0, 1 ) );
			swapChainImageViews[ i ] = device->createImageViewUnique( createInfo );
		}
	}

	// Создание render pass
	void createRenderPass( )
	{
		vk::AttachmentDescription colorAttachment( { }, swapChainImageFormat, vk::SampleCountFlagBits::e1, vk::AttachmentLoadOp::eClear, vk::AttachmentStoreOp::eStore, vk::AttachmentLoadOp::eDontCare, vk::AttachmentStoreOp::eDontCare,
							   vk::ImageLayout::eUndefined, vk::ImageLayout::ePresentSrcKHR );

		vk::AttachmentReference colorAttachmentRef( 0, vk::ImageLayout::eColorAttachmentOptimal );
		vk::SubpassDescription	subpass( { }, vk::PipelineBindPoint::eGraphics, 0, nullptr, 1, &colorAttachmentRef );

		vk::SubpassDependency dependency( VK_SUBPASS_EXTERNAL, 0, vk::PipelineStageFlagBits::eColorAttachmentOutput, vk::PipelineStageFlagBits::eColorAttachmentOutput, { }, vk::AccessFlagBits::eColorAttachmentWrite );

		vk::RenderPassCreateInfo renderPassInfo( { }, 1, &colorAttachment, 1, &subpass, 1, &dependency );
		renderPass = device->createRenderPassUnique( renderPassInfo );
	}

	// Создание графического пайплайна
	void createGraphicsPipeline( )
	{
		// Загружаем SPIR-V шейдеры (файлы должны быть скомпилированы)
		auto vertShaderCode = readFile( "shader.vert.spv" );
		auto fragShaderCode = readFile( "shader.frag.spv" );

		vk::ShaderModuleCreateInfo vertCreateInfo( { }, vertShaderCode.size( ), reinterpret_cast< const uint32_t* >( vertShaderCode.data( ) ) );
		vk::UniqueShaderModule	   vertShaderModule = device->createShaderModuleUnique( vertCreateInfo );

		vk::ShaderModuleCreateInfo fragCreateInfo( { }, fragShaderCode.size( ), reinterpret_cast< const uint32_t* >( fragShaderCode.data( ) ) );
		vk::UniqueShaderModule	   fragShaderModule = device->createShaderModuleUnique( fragCreateInfo );

		vk::PipelineShaderStageCreateInfo vertShaderStageInfo( { }, vk::ShaderStageFlagBits::eVertex, vertShaderModule.get( ), "main" );
		vk::PipelineShaderStageCreateInfo fragShaderStageInfo( { }, vk::ShaderStageFlagBits::eFragment, fragShaderModule.get( ), "main" );
		vk::PipelineShaderStageCreateInfo shaderStages[] = { vertShaderStageInfo, fragShaderStageInfo };

		auto				       bindingDescription    = Vertex::getBindingDescription( );
		auto				       attributeDescriptions = Vertex::getAttributeDescriptions( );
		vk::PipelineVertexInputStateCreateInfo vertexInputInfo( { }, 1, &bindingDescription, static_cast< uint32_t >( attributeDescriptions.size( ) ), attributeDescriptions.data( ) );

		vk::PipelineInputAssemblyStateCreateInfo inputAssembly( { }, vk::PrimitiveTopology::eTriangleList, VK_FALSE );

		vk::Viewport			    viewport( 0.0f, 0.0f, ( float )swapChainExtent.width, ( float )swapChainExtent.height, 0.0f, 1.0f );
		vk::Rect2D			    scissor( { 0, 0 }, swapChainExtent );
		vk::PipelineViewportStateCreateInfo viewportState( { }, 1, &viewport, 1, &scissor );

		vk::PipelineRasterizationStateCreateInfo rasterizer( { }, VK_FALSE, VK_FALSE, vk::PolygonMode::eFill, vk::CullModeFlagBits::eFront, vk::FrontFace::eCounterClockwise, VK_FALSE, 0, 0, 0, 1.0f );

		vk::PipelineMultisampleStateCreateInfo multisampling( { }, vk::SampleCountFlagBits::e1, VK_FALSE );

		vk::PipelineColorBlendAttachmentState colorBlendAttachment( VK_FALSE );
		colorBlendAttachment.colorWriteMask = vk::ColorComponentFlagBits::eR | vk::ColorComponentFlagBits::eG | vk::ColorComponentFlagBits::eB | vk::ColorComponentFlagBits::eA;
		vk::PipelineColorBlendStateCreateInfo colorBlending( { }, VK_FALSE, vk::LogicOp::eCopy, 1, &colorBlendAttachment );

		vk::PipelineLayoutCreateInfo pipelineLayoutInfo{ };
		pipelineLayout = device->createPipelineLayoutUnique( pipelineLayoutInfo );

		vk::GraphicsPipelineCreateInfo pipelineInfo{ };

		// { },
		// 2,
		// shaderStages,
		// &vertexInputInfo,
		// &inputAssembly,
		// nullptr,
		// &viewportState,
		// &rasterizer,
		// &multisampling,
		// &colorBlending,
		// nullptr,
		// pipelineLayout.get( ),
		// renderPass.get( ),
		// 0

		pipelineInfo.setStageCount( 2 )
				.setPStages( shaderStages )
				.setPVertexInputState( &vertexInputInfo )
				.setPInputAssemblyState( &inputAssembly )
				.setPViewportState( &viewportState )
				.setPRasterizationState( &rasterizer )
				.setPMultisampleState( &multisampling )
				.setPColorBlendState( &colorBlending )
				.setLayout( pipelineLayout.get( ) )
				.setRenderPass( renderPass.get( ) )
				.setSubpass( 0 );

		auto result = device->createGraphicsPipelineUnique( nullptr, pipelineInfo );
		if ( result.result != vk::Result::eSuccess ) throw std::runtime_error( "Не удалось создать графический пайплайн!" );
		graphicsPipeline = std::move( result.value );
	}

	// Создание фреймбуферов для каждого image view
	void createFramebuffers( )
	{
		swapChainFramebuffers.resize( swapChainImageViews.size( ) );
		for ( size_t i = 0; i < swapChainImageViews.size( ); i++ ) {
			vk::ImageView		  attachments[] = { swapChainImageViews[ i ].get( ) };
			vk::FramebufferCreateInfo framebufferInfo( { }, renderPass.get( ), 1, attachments, swapChainExtent.width, swapChainExtent.height, 1 );
			swapChainFramebuffers[ i ] = device->createFramebufferUnique( framebufferInfo );
		}
	}

	// Создание командного пула
	void createCommandPool( )
	{
		SQueueFamilyIndices	  queueFamilyIndices = findQueueFamilies( physicalDevice );
		vk::CommandPoolCreateInfo poolInfo( { }, queueFamilyIndices.graphicsFamily.value( ) );
		commandPool = device->createCommandPoolUnique( poolInfo );
	}

	// Создание вершинного буфера (с использованием памяти, видимой для хоста, для простоты)
	void createVertexBuffer( )
	{
		vk::DeviceSize	     bufferSize = sizeof( vertices[ 0 ] ) * vertices.size( );
		vk::BufferCreateInfo bufferInfo( { }, bufferSize, vk::BufferUsageFlagBits::eVertexBuffer, vk::SharingMode::eExclusive );
		vertexBuffer = device->createBufferUnique( bufferInfo );

		vk::MemoryRequirements memRequirements = device->getBufferMemoryRequirements( vertexBuffer.get( ) );
		vk::MemoryAllocateInfo allocInfo( memRequirements.size, findMemoryType( memRequirements.memoryTypeBits, vk::MemoryPropertyFlagBits::eHostVisible | vk::MemoryPropertyFlagBits::eHostCoherent ) );
		vertexBufferMemory = device->allocateMemoryUnique( allocInfo );
		device->bindBufferMemory( vertexBuffer.get( ), vertexBufferMemory.get( ), 0 );

		void* data = device->mapMemory( vertexBufferMemory.get( ), 0, bufferSize );
		memcpy( data, vertices.data( ), static_cast< size_t >( bufferSize ) );
		device->unmapMemory( vertexBufferMemory.get( ) );
	}

	// Поиск подходящего типа памяти
	uint32_t findMemoryType( uint32_t typeFilter, vk::MemoryPropertyFlags properties )
	{
		vk::PhysicalDeviceMemoryProperties memProperties = physicalDevice.getMemoryProperties( );
		for ( uint32_t i = 0; i < memProperties.memoryTypeCount; i++ )
			if ( ( typeFilter & ( 1 << i ) ) && ( ( memProperties.memoryTypes[ i ].propertyFlags & properties ) == properties ) ) return i;
		throw std::runtime_error( "Не удалось найти подходящий тип памяти!" );
	}

	// Создание командных буферов (один на каждый фрейм)
	void createCommandBuffers( )
	{
		commandBuffers = device->allocateCommandBuffersUnique( vk::CommandBufferAllocateInfo( commandPool.get( ), vk::CommandBufferLevel::ePrimary, static_cast< uint32_t >( swapChainFramebuffers.size( ) ) ) );
		for ( size_t i = 0; i < commandBuffers.size( ); i++ ) {
			vk::CommandBufferBeginInfo beginInfo{ };
			commandBuffers[ i ]->begin( beginInfo );

			vk::ClearValue		clearColor = vk::ClearColorValue( std::array< float, 4 >{ 0.0f, 0.0f, 0.0f, 1.0f } );
			vk::RenderPassBeginInfo renderPassInfo( renderPass.get( ), swapChainFramebuffers[ i ].get( ), vk::Rect2D( { 0, 0 }, swapChainExtent ), 1, &clearColor );
			commandBuffers[ i ]->beginRenderPass( renderPassInfo, vk::SubpassContents::eInline );
			commandBuffers[ i ]->bindPipeline( vk::PipelineBindPoint::eGraphics, graphicsPipeline.get( ) );

			vk::Buffer     vertexBuffers[] = { vertexBuffer.get( ) };
			vk::DeviceSize offsets[]       = { 0 };
			commandBuffers[ i ]->bindVertexBuffers( 0, 1, vertexBuffers, offsets );
			commandBuffers[ i ]->draw( static_cast< uint32_t >( vertices.size( ) ), 1, 0, 0 );

			commandBuffers[ i ]->endRenderPass( );
			commandBuffers[ i ]->end( );
		}
	}

	// Создание синхронизации (семафоры и заборы)
	void createSyncObjects( )
	{
		imageAvailableSemaphores.resize( MAX_FRAMES_IN_FLIGHT );
		renderFinishedSemaphores.resize( MAX_FRAMES_IN_FLIGHT );
		inFlightFences.resize( MAX_FRAMES_IN_FLIGHT );
		vk::SemaphoreCreateInfo semaphoreInfo{ };
		vk::FenceCreateInfo	fenceInfo( vk::FenceCreateFlagBits::eSignaled );
		for ( int i = 0; i < MAX_FRAMES_IN_FLIGHT; i++ ) {
			imageAvailableSemaphores[ i ] = device->createSemaphoreUnique( semaphoreInfo );
			renderFinishedSemaphores[ i ] = device->createSemaphoreUnique( semaphoreInfo );
			inFlightFences[ i ]	      = device->createFenceUnique( fenceInfo );
		}
	}

	// Отрисовка одного кадра
	void drawFrame( )
	{
		device->waitForFences( 1, &inFlightFences[ currentFrame ].get( ), VK_TRUE, UINT64_MAX );
		device->resetFences( 1, &inFlightFences[ currentFrame ].get( ) );

		uint32_t   imageIndex;
		vk::Result result = device->acquireNextImageKHR( swapChain.get( ), UINT64_MAX, imageAvailableSemaphores[ currentFrame ].get( ), nullptr, &imageIndex );

		vk::SubmitInfo	       submitInfo;
		vk::Semaphore	       waitSemaphores[] = { imageAvailableSemaphores[ currentFrame ].get( ) };
		vk::PipelineStageFlags waitStages[]	= { vk::PipelineStageFlagBits::eColorAttachmentOutput };
		submitInfo.waitSemaphoreCount		= 1;
		submitInfo.pWaitSemaphores		= waitSemaphores;
		submitInfo.pWaitDstStageMask		= waitStages;
		submitInfo.commandBufferCount		= 1;
		submitInfo.pCommandBuffers		= &commandBuffers[ imageIndex ].get( );
		vk::Semaphore signalSemaphores[]	= { renderFinishedSemaphores[ currentFrame ].get( ) };
		submitInfo.signalSemaphoreCount		= 1;
		submitInfo.pSignalSemaphores		= signalSemaphores;

		graphicsQueue.submit( submitInfo, inFlightFences[ currentFrame ].get( ) );

		vk::PresentInfoKHR presentInfo;
		presentInfo.waitSemaphoreCount = 1;
		presentInfo.pWaitSemaphores    = signalSemaphores;
		vk::SwapchainKHR swapChains[]  = { swapChain.get( ) };
		presentInfo.swapchainCount     = 1;
		presentInfo.pSwapchains	       = swapChains;
		presentInfo.pImageIndices      = &imageIndex;
		presentQueue.presentKHR( presentInfo );

		currentFrame = ( currentFrame + 1 ) % MAX_FRAMES_IN_FLIGHT;
	}
};

int main( )
{
	VulkanApp app;
	try {
		app.run( );
	} catch ( const std::exception& e ) {
		std::cerr << "Ошибка: " << e.what( ) << std::endl;
		return EXIT_FAILURE;
	}
	return EXIT_SUCCESS;
}
