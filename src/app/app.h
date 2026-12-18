#pragma once

#include "../core/renderer/vulkanApp/vulkanApp.h"
#include "../core/vkRAII/buffer.h"
#include "../core/vkRAII/texture.h"
#include "../debugUtils/debugUtils.h"
#include "../primitive/primitive.h"
#include "../objectTypes/objectTypes.hpp"
#include "../bvh/bvh.h"
#include <random>
#include <thread>
#include <unordered_map>
#define INFINITY 1./0.

class App : public IVulkanApp
{
	public:
	App() = default;
	~App(){};

	constexpr static int frames 		= 2;
	constexpr static int SAMPLE_COUNT 	= 100;
	uint32_t	 storageBufferSize;
	uint32_t 	 imageIndex 		= 0;
	bool 		 loaded 		= false;
	std::vector<std::shared_ptr<hittable>> hittables{};

	Model * model;
	AABB aabb;

	std::vector<VkPipelineShaderStageCreateInfo> shaderStages;

	//compute
	VkCommandPool 				computeCommandPool;
	std::array<VkCommandBuffer, frames> 	computeCommandBuffer;
	std::vector<VkFence> 			computeInFlightFences;
	std::vector<VkSemaphore> 		computeFinishedSemaphores;
	VkFence 				computeFinished;
	VkDescriptorSetLayout 			computeDescriptorSetLayout;
	std::array<VkDescriptorSet, frames> 	computeDescriptorSets;

	enum Scene
	{
		BVH = 0,
		TEXTURE_MAP,
		EARTH,
		PERLIN_NOISE,
		QUADS,
	};

	Scene scene{QUADS};

	VkSampler      sampler;

	struct
	{
		vk::Texture earth;
		vk::Texture compute;
		vk::Texture accumulation;
	} textures;		

	struct
	{
		std::array<vk::Buffer, frames> shaderStorageBuffer;
	} buffers;

	struct alignas(16) UniformData
	{
		glm::vec4 lookFrom;
		glm::vec4 lookAt;
		int width;
		int height;
		int index;
	};
	
	struct 
	{
		VkRenderPass renderPass;	
	} renderPasses{};

	struct
	{
		VkPipelineLayout compute;
	} pipelineLayouts{};	

	struct 
	{
		VkPipeline compute{VK_NULL_HANDLE};	
	} pipelines;

	struct
	{
		VkDescriptorSetLayout compute;
	} descriptorSetLayouts;

	struct DescriptorSets
	{
	}; 

	std::array<DescriptorSets, frames> descriptorSets;

	struct UniformBuffers
	{
		VkBuffer compute;
		VkBuffer world;
		VkBuffer uniform;
	};

	struct UniformBuffersMapped
	{
		void * compute;
		void * world;
		void * uniform;
	};

	struct UniformBuffersMemory
	{
		VkDeviceMemory compute;
		VkDeviceMemory world;
		VkDeviceMemory uniform;
	};

	std::array<UniformBuffers, frames> uniformBuffers;
	std::array<UniformBuffersMapped, frames> uniformBuffersMapped;
	std::array<UniformBuffersMemory, frames> uniformBuffersMemory;
	
	void setupUniformBuffers()
	{
		VkDeviceSize bufferSize = storageBufferSize;
		VkDeviceSize uniformBufferSize = sizeof(UniformData);
		
		for (size_t i = 0; i < frames; i++)
		{
			Buffer::create(uniformBufferSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, uniformBuffers[i].uniform, uniformBuffersMemory[i].uniform, VulkanConfig::device, VulkanConfig::physicalDevice);

			vkMapMemory(VulkanConfig::device, uniformBuffersMemory[i].uniform, 0, uniformBufferSize, 0, &uniformBuffersMapped[i].uniform);
		}	
	};

	void init(GLFWwindow* window)
	{
		IVulkanApp::init(window);	
		setupEarthTexture();
		setupEarthImageView();
		loadModel();
		setupUniformBuffers();
		loadHittables();
		setupSampler();
		setupComputeImage();
		setupComputeImageView();
		setupAccumulationImage();
		setupAccumulationImageView();
		setupComputeCommandBuffer();
		setupComputeDescriptorSets();
		setupComputePipeline();
		recordRaytraceCompute();
	};

	void createVertexBuffer(std::vector<Vertex> vertices, VkBuffer& buffer, VkDeviceMemory& memory)
	{
		VkDeviceSize bufferSize = sizeof(vertices[0]) * vertices.size();

		VkBuffer stagingBuffer;
		VkDeviceMemory stagingBufferMemory;
		Buffer::create(bufferSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT | VK_BUFFER_USAGE_2_SHADER_DEVICE_ADDRESS_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory, VulkanConfig::device, VulkanConfig::physicalDevice);

		void* data;
		vkMapMemory(VulkanConfig::device, stagingBufferMemory, 0, bufferSize, 0, &data);
		memcpy(data, vertices.data(), (size_t)bufferSize);
		vkUnmapMemory(VulkanConfig::device, stagingBufferMemory);

		Buffer::create(bufferSize, VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT | VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, buffer, memory, VulkanConfig::device, VulkanConfig::physicalDevice);

		copyBuffer(stagingBuffer, buffer, bufferSize);

		vkDestroyBuffer(VulkanConfig::device, stagingBuffer, nullptr);
		vkFreeMemory(VulkanConfig::device, stagingBufferMemory, nullptr);
	};	

	void updateTrianglePositions()
	{
		for (size_t i = 0; i < model->triangles.size(); i++)
		{
			hittables.emplace_back(new hittable(model->triangles[i].p, model->triangles[i].normal, glm::vec4(1., 0., 0. ,1.), 1., 0, 0, LAMBERTIAN, TRIANGLE, 0, false));
		};
	};

	void updateCubePositions()
	{
		//Cubes
		hittable cube;
//		cube.color 		= glm::vec4(1., 0.,0.,0.);
//		cube.bounds[0] 	= glm::vec4(5.5, 0.0, .0, 0.);
//		cube.bounds[1] 	= glm::vec4(6, 0.5, 0.5, 0.);
//		cube.fuzz 		= 0.25;
//		cube.refraction_index = 1.5;
//		cube.type 	= 0;
//		cube.type 	= 0;
	};

	void updateSphereEarth()
	{
		hittables.clear();

		int sphere_index = 0;
		std::random_device dev;
		std::mt19937 rng(dev());
		std::uniform_real_distribution<> random_double(-1., 1.);
		std::uniform_real_distribution<> random_double2(0., .5);
		std::uniform_real_distribution<> random_color(0.f, 1.f);
		std::uniform_real_distribution<> random_color2(.5f, 1.f);

//		glm::mat4 model = glm::mat4(1.);
		glm::mat4 view = camera.getViewMatrix();
		glm::mat4 proj = glm::perspective(glm::radians(90.f), float(800./600.), 0.1f, FAR_PLANE);
		proj[1][1] *= 1.;

		hittables.emplace_back(new hittable(glm::vec4(0.f, 0.f, 0.f, 1.f), glm::vec4(.5f, 0.5f, 0.5f, 1.f), 2., 0, 0, 0, 1));
	};

	void updateSpherePerlinNoise()
	{
		hittables.clear();

		int sphere_index = 0;
		std::random_device dev;
		std::mt19937 rng(dev());
		std::uniform_real_distribution<> random_double(-1., 1.);
		std::uniform_real_distribution<> random_double2(0., .5);
		std::uniform_real_distribution<> random_color(0.f, 1.f);
		std::uniform_real_distribution<> random_color2(.5f, 1.f);

//		glm::mat4 model = glm::mat4(1.);
		glm::mat4 view = camera.getViewMatrix();
		glm::mat4 proj = glm::perspective(glm::radians(90.f), float(800./600.), 0.1f, FAR_PLANE);
		proj[1][1] *= 1.;

		hittables.emplace_back(new hittable(glm::vec4(0.f, -1000.f, 0.f, 1.f), glm::vec4(.5f, 0.5f, 0.5f, 1.f), 1000., 0, 0, 0, SPHERE, true));
		hittables.emplace_back(new hittable(glm::vec4(0.f, 2.f, 0.f, 1.f), glm::vec4(0.7f, 0.6f, 0.5f, 1.f), 2., 0, 0, 0, SPHERE, true));
	};

	void updateSpherePositions()
	{
		hittables.clear();

		int sphere_index = 0;
		std::random_device dev;
		std::mt19937 rng(dev());
		std::uniform_real_distribution<> random_double(-1., 1.);
		std::uniform_real_distribution<> random_double2(0., .5);
		std::uniform_real_distribution<> random_color(0.f, 1.f);
		std::uniform_real_distribution<> random_color2(.5f, 1.f);

//		glm::mat4 model = glm::mat4(1.);
		glm::mat4 view = camera.getViewMatrix();
		glm::mat4 proj = glm::perspective(glm::radians(90.f), float(800./600.), 0.1f, FAR_PLANE);
		proj[1][1] *= 1.;

		hittables.emplace_back(new hittable(glm::vec4(0.f, -1000.f, 0.f, 1.f), glm::vec4(.5f, 0.5f, 0.5f, 1.f), 1000., 0, 0, 0, 1));

		glm::vec4 centerStart = glm::vec4( 0.9 * random_double(rng), 0.2, 0.9*random_double(rng), 1.);
		glm::vec4 centerEnd = centerStart + glm::vec4(0.f, random_double2(rng), 0.f, 0.f);
		glm::vec4 albedo = glm::vec4(random_color(rng), random_color(rng), random_color(rng), 1.) * glm::vec4(random_color(rng), random_color(rng), random_color(rng), 1.f);

		for (int a = -11; a < 11; a++)
		{
			for (int b = -11; b < 11; b++)
			{
				auto choose_mat = random_double(rng);
				glm::vec4 centerStart = glm::vec4(a + 0.9 * random_double(rng), 0.2, b + 0.9*random_double(rng), 1.);

				if ((glm::vec3(centerStart) - glm::vec3(4, 0.2, 0)).length() > 0.9)
				{
					if (choose_mat < 0.8)
					{
						glm::vec4 albedo = glm::vec4(random_color(rng), random_color(rng), random_color(rng), 1.) * glm::vec4(random_color(rng), random_color(rng), random_color(rng), 1.f);

						hittables.emplace_back(new hittable(centerStart, centerStart + glm::vec4(0.f, random_double2(rng), 0.f, 0.f), albedo, .2, 0, 0, 0, 1, false));
					}
					else if (choose_mat < 0.95)
					{	
						glm::vec4 albedo = glm::vec4(random_color2(rng), random_color2(rng), random_color2(rng), 1.) * glm::vec4(random_color2(rng), random_color2(rng), random_color2(rng), 1.f);
						double fuzz = random_double2(rng);

						hittables.emplace_back(new hittable(centerStart, albedo, .2, fuzz, 0, 1, 1));
					}
					else
					{
						hittables.emplace_back(new hittable(centerStart, glm::vec4(0.1f, 0.1f, 0.1f, 1.f), .2, 0, 1.5, 2, 1));
					};
				};
			};
		};

		hittables.emplace_back(new hittable(glm::vec4(0.f, 1.f, 0.f, 1.f), glm::vec4(0.1f, 0.1f, 0.1f, 1.f), 1., 0, 1.5, 2, SPHERE));
		hittables.emplace_back(new hittable(glm::vec4(-4.f,1.f, 0.f, 1.f), glm::vec4(.4f, 0.2f, 0.1f, 1.), 1., 0, 0, 0, SPHERE));
		hittables.emplace_back(new hittable(glm::vec4(4.f, 1.f, 0.f, 1.f), glm::vec4(0.7f, 0.6f, 0.5f, 1.f), 1., 0, 0, 1, SPHERE));

	};

	void updateQuadPositions()
	{
		hittables.clear();

		hittables.emplace_back(new hittable(glm::vec4(-3, -2, 5, 1.f), glm::vec4(0, 0, -4, 1.f), glm::vec4(0, 4, 0, 1.f), glm::vec4(1., 0.2, 0.2, 1.), 0, 0, 0, QUAD, 0));
		hittables.emplace_back(new hittable(glm::vec4(-2, -2, 0, 1.f), glm::vec4(4, 0, 0, 1.f), glm::vec4(0, 4, 0, 1.f), glm::vec4(.2, 1.0, 0.2, 1.), 0, 0, 0, QUAD, 0));
		hittables.emplace_back(new hittable(glm::vec4(3, -2, 1, 1.f), glm::vec4(0, 0, 4, 1.f), glm::vec4(0, 4, 0, 1.f), glm::vec4(0.2, 0.2, 1.0, 1.), 0, 0, 0, QUAD, 0));
		hittables.emplace_back(new hittable(glm::vec4(-2, 3, 1, 1.f), glm::vec4(4, 0, 0, 1.f), glm::vec4(0, 0, 4, 1.f), glm::vec4(1., 0.5, 0., 1.), 0, 0, 0, QUAD, 0));
		hittables.emplace_back(new hittable(glm::vec4(-2, -3, 5, 1.f), glm::vec4(4, 0, 0, 1.f), glm::vec4(0, 0, -4, 1.f), glm::vec4(.2, 0.8, 0.8, 1.), 0, 0, 0, QUAD, 0));
	};


	void loadHittables()
	{
		
		switch (scene)
		{
			case BVH:
		//		updateCubePositions();
				updateSpherePositions();
		//		updateTrianglePositions();
				break;
			case TEXTURE_MAP:
				updateCubePositions();
		//		updateSpherePositions();
				updateTrianglePositions();
				break;
			case EARTH:
				updateSphereEarth();
				break;
			case PERLIN_NOISE:
				updateSpherePerlinNoise();
				break;
			case QUADS:
				updateQuadPositions();
				break;
		};

		bvh_node node(hittables);

		flatten_tree(node);

/*
		for (size_t i = 0; i < flat_tree.size(); i++)
		{
			std::cout << "--------- INDEX "  << i << "---------------"<< '\n';
			std::cout << "flat_tree[i].mat_type: " <<    flat_tree[i].mat_type << '\n';
			std::cout << "flat_tree[i].object_type: " << flat_tree[i].object_type << '\n';
			std::cout << "flat_tree[i].aabb: " << flat_tree[i].bbox<< '\n';
			std::cout << "flat_tree[i].left_index: " << flat_tree[i].left_index<< '\n';
			std::cout << "flat_tree[i].right_index: " << flat_tree[i].right_index<< '\n';
			std::cout << "flat_tree[i].hasTexture: " << flat_tree[i].hasTexture << '\n';

			std::cout << "--------- INDEX "  << i << " END---------------"<< '\n';
		};
*/

		storageBufferSize = sizeof(hittable) * flat_tree.size();

		for (size_t i = 0; i < frames; i++)
		{
			Buffer::create(storageBufferSize, VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, uniformBuffers[i].world, uniformBuffersMemory[i].world, VulkanConfig::device, VulkanConfig::physicalDevice);

			vkMapMemory(VulkanConfig::device, uniformBuffersMemory[i].world, 0, storageBufferSize, 0, &uniformBuffersMapped[i].world);
		};

		memcpy(uniformBuffersMapped[0].world, flat_tree.data(), storageBufferSize);
	};

	void updateUniformBuffer(uint32_t currentImage)
	{
		UniformData ud;
		ud.lookFrom = glm::vec4(camera.cameraPos, 1.);
		ud.lookAt   = glm::vec4(camera.cameraFront, 1.);
		ud.width   = VulkanConfig::swapChainExtent.width;
		ud.height   = VulkanConfig::swapChainExtent.height;

		memcpy(uniformBuffersMapped[currentImage].uniform, &ud, sizeof(ud));
	};

	void processInput(GLFWwindow * window)
	{
		camera.cameraSpeed = 10.f * lastFrameTime;
		if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
		{
			camera.move(BACKWARD);
		}
		if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
			camera.move(FORWARD);
		if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
			camera.move(LEFT);
		if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
			camera.move(RIGHT);
	};

	void cleanup(GLFWwindow * window)
	{
		cleanupSwapChain();

		if (enableValidationLayers)
		{
			DestroyDebugUtilsMessengerEXT(instance, debugMessenger, nullptr);
		}

		for (size_t i = 0; i < frames; i++)
		{
			vkDestroyBuffer(VulkanConfig::device, uniformBuffers[i].compute, nullptr);
			vkFreeMemory(VulkanConfig::device, uniformBuffersMemory[i].compute, nullptr);
		}		

		vkDestroyBuffer(VulkanConfig::device, indexBuffer, nullptr);
		vkFreeMemory(VulkanConfig::device, indexBufferMemory, nullptr);
		
		vkDestroyBuffer(VulkanConfig::device, vertexCubeBuffer, nullptr);
		vkFreeMemory(VulkanConfig::device, vertexCubeBufferMemory, nullptr);
		vkDestroyBuffer(VulkanConfig::device, vertexCubeBuffer, nullptr);

		vkFreeMemory(VulkanConfig::device, vertexCubeBufferMemory, nullptr);

		vkDestroyRenderPass(VulkanConfig::device, renderPasses.renderPass, nullptr);

		vkDestroyDevice(VulkanConfig::device, nullptr);

		vkDestroySurfaceKHR(instance, surface, nullptr);
		
		vkDestroyInstance(instance, nullptr);

		glfwDestroyWindow(window);

		glfwTerminate();
	};

	void setupComputePipelineLayout()
	{
		VkPipelineLayoutCreateInfo pipelineLayoutInfo
		{
			.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
			.setLayoutCount = 1,
			.pSetLayouts = &computeDescriptorSetLayout,
			.pushConstantRangeCount = 0,
			.pPushConstantRanges = nullptr
		};
	
		if (vkCreatePipelineLayout(VulkanConfig::device, &pipelineLayoutInfo, nullptr, &pipelineLayouts.compute) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create compute pipeline layout!");
		};
	};

	void setupComputePipeline()
	{
		setupComputePipelineLayout();

		auto shaderCode = FileContext::readFile(SHADER_DIRECTORY + "/raytracingCompute/comp.spv");

		VkShaderModule shaderModule = createShaderModule(shaderCode, VulkanConfig::device);

		VkPipelineShaderStageCreateInfo shaderStageInfo{};
		shaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		shaderStageInfo.stage = VK_SHADER_STAGE_COMPUTE_BIT;
		shaderStageInfo.module = shaderModule;
		shaderStageInfo.pName = "main";

		VkComputePipelineCreateInfo pipelineInfo
		{
			.sType 	= VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
			.stage	= shaderStageInfo,
			.layout = pipelineLayouts.compute,
		};
		
		if (vkCreateComputePipelines(VulkanConfig::device, VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipelines.compute) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create compute pipeline!");
		};
	};

	void setupComputeDescriptorSets()
	{
		VkDescriptorPool descriptorPool;

		std::array<VkDescriptorSetLayoutBinding, 5> layoutBindings{};
		
		layoutBindings[0].binding 		= 0;
		layoutBindings[0].stageFlags 		= VK_SHADER_STAGE_COMPUTE_BIT;
		layoutBindings[0].descriptorType 	= VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		layoutBindings[0].descriptorCount 	= 1;
		layoutBindings[0].pImmutableSamplers 	= nullptr;

		layoutBindings[1].binding 		= 1;
		layoutBindings[1].stageFlags 		= VK_SHADER_STAGE_COMPUTE_BIT;
		layoutBindings[1].descriptorType 	= VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		layoutBindings[1].descriptorCount 	= 1;
		layoutBindings[1].pImmutableSamplers 	= nullptr;

		layoutBindings[2].binding 		= 2;
		layoutBindings[2].stageFlags 		= VK_SHADER_STAGE_COMPUTE_BIT;
		layoutBindings[2].descriptorType 	= VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		layoutBindings[2].descriptorCount 	= 1;
		layoutBindings[2].pImmutableSamplers 	= nullptr;

		layoutBindings[3].binding 		= 3;
		layoutBindings[3].stageFlags 		= VK_SHADER_STAGE_COMPUTE_BIT;
		layoutBindings[3].descriptorType 	= VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		layoutBindings[3].descriptorCount 	= 1;
		layoutBindings[3].pImmutableSamplers 	= nullptr;

		layoutBindings[4].binding 		= 4;
		layoutBindings[4].stageFlags 		= VK_SHADER_STAGE_COMPUTE_BIT;
		layoutBindings[4].descriptorType 	= VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		layoutBindings[4].descriptorCount 	= 1;
		layoutBindings[4].pImmutableSamplers 	= nullptr;

		VkDescriptorSetLayoutCreateInfo layoutInfo
		{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
			.bindingCount = static_cast<uint32_t>(layoutBindings.size()),
			.pBindings = layoutBindings.data()
		};
	
		if (vkCreateDescriptorSetLayout(VulkanConfig::device, &layoutInfo, nullptr, &computeDescriptorSetLayout))
		{
			throw std::runtime_error("Failed to create descriptor set layout!");
		};	
		
		std::array<VkDescriptorPoolSize, 4> poolSizes{};
		poolSizes[0].type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
		poolSizes[0].descriptorCount = static_cast<uint32_t>(frames) * 2;
		poolSizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
		poolSizes[1].descriptorCount = static_cast<uint32_t>(frames) * 2;
		poolSizes[2].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
		poolSizes[2].descriptorCount = static_cast<uint32_t>(frames) * 2;
		poolSizes[3].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
		poolSizes[3].descriptorCount = static_cast<uint32_t>(frames) * 2;


		VkDescriptorPoolCreateInfo poolInfo
		{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO,
			.maxSets = static_cast<uint32_t>(frames) * 2,
			.poolSizeCount = static_cast<uint32_t>(poolSizes.size()),
			.pPoolSizes = poolSizes.data()
		};	
		
		if (vkCreateDescriptorPool(VulkanConfig::device, &poolInfo, nullptr, &descriptorPool) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create descriptor pool!");		
		}
		
		std::array<VkDescriptorSetLayout, 1> layouts{};
		layouts.fill(computeDescriptorSetLayout);	
		
		VkDescriptorSetAllocateInfo allocInfo
		{
			.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO,
			.descriptorPool = descriptorPool,
			.descriptorSetCount = layouts.size(),
			.pSetLayouts = layouts.data()
		};

		for (size_t i = 0; i < frames; i++)
		{
			if (vkAllocateDescriptorSets(VulkanConfig::device, &allocInfo, &computeDescriptorSets[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to allocate descriptor sets!");
			};

			VkDescriptorBufferInfo uniformBufferInfo 
			{
				.buffer = uniformBuffers[i].uniform,
				.offset = 0,
				.range 	= sizeof(UniformData)
			};

			VkDescriptorBufferInfo bufferInfo
			{
				.buffer = uniformBuffers[i].world,
				.offset = 0,
				.range 	= storageBufferSize 
			};

			VkDescriptorImageInfo accumulationImageInfo 
			{
				.sampler = sampler, 
				.imageView = textures.accumulation.imageView, 
				.imageLayout = VK_IMAGE_LAYOUT_GENERAL
			};

			VkDescriptorImageInfo computeImageInfo 
			{
				.sampler = sampler, 
				.imageView = textures.compute.imageView, 
				.imageLayout = VK_IMAGE_LAYOUT_GENERAL
			};

			VkDescriptorImageInfo earthImageInfo 
			{
				.sampler = sampler, 
				.imageView = textures.earth.imageView, 
				.imageLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
			};

			std::array<VkWriteDescriptorSet, 5> descriptorWrites{};
			
			descriptorWrites[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			descriptorWrites[0].dstSet = computeDescriptorSets[i];
			descriptorWrites[0].dstBinding = 0;
			descriptorWrites[0].dstArrayElement = 0;
			descriptorWrites[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			descriptorWrites[0].descriptorCount = 1;
			descriptorWrites[0].pImageInfo = &accumulationImageInfo;

			descriptorWrites[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			descriptorWrites[1].dstSet = computeDescriptorSets[i];
			descriptorWrites[1].dstBinding = 1;
			descriptorWrites[1].dstArrayElement = 0;
			descriptorWrites[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
			descriptorWrites[1].descriptorCount = 1;
			descriptorWrites[1].pImageInfo = &computeImageInfo;

			descriptorWrites[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			descriptorWrites[2].dstSet = computeDescriptorSets[i];
			descriptorWrites[2].dstBinding = 2;
			descriptorWrites[2].dstArrayElement = 0;
			descriptorWrites[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
			descriptorWrites[2].descriptorCount = 1;
			descriptorWrites[2].pBufferInfo = &bufferInfo;

			descriptorWrites[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			descriptorWrites[3].dstSet = computeDescriptorSets[i];
			descriptorWrites[3].dstBinding = 3;
			descriptorWrites[3].dstArrayElement = 0;
			descriptorWrites[3].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
			descriptorWrites[3].descriptorCount = 1;
			descriptorWrites[3].pBufferInfo = &uniformBufferInfo;

			descriptorWrites[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
			descriptorWrites[4].dstSet = computeDescriptorSets[i];
			descriptorWrites[4].dstBinding = 4;
			descriptorWrites[4].dstArrayElement = 0;
			descriptorWrites[4].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
			descriptorWrites[4].descriptorCount = 1;
			descriptorWrites[4].pImageInfo = &earthImageInfo;

			vkUpdateDescriptorSets(VulkanConfig::device, static_cast<uint32_t>(descriptorWrites.size()), descriptorWrites.data(),0, nullptr);	
		};
	}	

	void addShader(const std::string&& path, VkShaderStageFlagBits stage)
	{
		auto shaderCode = FileContext::readFile(path);

		VkShaderModule shaderModule = createShaderModule(shaderCode, VulkanConfig::device);
		VkPipelineShaderStageCreateInfo shaderStageInfo{};
		shaderStageInfo.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
		shaderStageInfo.stage = stage;
		shaderStageInfo.module = shaderModule;
		shaderStageInfo.pName = "main";
		
		assert(stage != 0);
		
		shaderStages.push_back(shaderStageInfo);	
	}

	void drawFrame(GLFWwindow * window)
	{
		camera.update();
		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;

		vkWaitForFences(VulkanConfig::device, 1, &computeInFlightFences[currentFrame], VK_TRUE, UINT64_MAX);

		VkResult result = vkAcquireNextImageKHR(VulkanConfig::device, swapChain, UINT64_MAX, imageAvailableSemaphores[currentFrame], VK_NULL_HANDLE, &imageIndex);

		if (result == VK_ERROR_OUT_OF_DATE_KHR)
		{
			recreateSwapChain(window);
			return;
		}
		else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR)
		{
			throw std::runtime_error("failed to acquire swap chain image!");
		}

		vkResetFences(VulkanConfig::device, 1, &computeInFlightFences[currentFrame]);

		updateUniformBuffer(currentFrame);

		VkSemaphore waitSemaphores[] = { imageAvailableSemaphores[currentFrame] };

		VkPipelineStageFlags waitStages[] = { VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT };

		// Copy compute image to swapchain image then transition to present
		VkCommandBuffer commandBuffer = CommandBuffer::beginSingleTimeCommands(VulkanConfig::device);
		setupDebugObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, commandBuffer, "copyCommandBuffer");

		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer;
		submitInfo.signalSemaphoreCount = 1;
		submitInfo.pSignalSemaphores= &computeFinishedSemaphores[imageIndex];
		submitInfo.waitSemaphoreCount = 1;
		submitInfo.pWaitSemaphores = waitSemaphores;
		submitInfo.pWaitDstStageMask = waitStages;

		transitionImageLayout(0, VK_ACCESS_TRANSFER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_IMAGE_ASPECT_COLOR_BIT, swapChainImages[imageIndex], commandBuffer);
		transitionImageLayout(VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_IMAGE_ASPECT_COLOR_BIT, textures.compute.image, commandBuffer);

		VkImageCopy copyRegion = {};

		copyRegion.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		copyRegion.srcSubresource.baseArrayLayer = 0;
		copyRegion.srcSubresource.mipLevel = 0;
		copyRegion.srcSubresource.layerCount = 1;
		copyRegion.srcOffset = { 0, 0, 0 };

		copyRegion.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		copyRegion.dstSubresource.baseArrayLayer = 0;
		copyRegion.dstSubresource.mipLevel = 0; 
		copyRegion.dstSubresource.layerCount = 1;
		copyRegion.dstOffset = { 0, 0, 0 };

		copyRegion.extent.width  = static_cast<uint32_t>(VulkanConfig::swapChainExtent.width);
		copyRegion.extent.height = static_cast<uint32_t>(VulkanConfig::swapChainExtent.height);

		copyRegion.extent.depth = 1;

		vkCmdCopyImage
		(
			commandBuffer,
			textures.compute.image,
			VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
			swapChainImages[imageIndex],
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			1, &copyRegion
		);	

		transitionImageLayout(VK_ACCESS_TRANSFER_WRITE_BIT, 0, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, VK_IMAGE_ASPECT_COLOR_BIT, swapChainImages[imageIndex], commandBuffer);

		transitionImageLayout(VK_ACCESS_TRANSFER_READ_BIT, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_IMAGE_ASPECT_COLOR_BIT, textures.compute.image, commandBuffer);

		vkEndCommandBuffer(commandBuffer);
	
		if (vkQueueSubmit(VulkanConfig::graphicsAndComputeQueue, 1, &submitInfo, computeInFlightFences[currentFrame]) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to submit compute command buffer!");
		}

		//vkQueueWaitIdle(VulkanConfig::graphicsAndComputeQueue);

//		vkFreeCommandBuffers(device, commandPool, 1, &commandBuffer);

		VkPresentInfoKHR presentInfo{};
		presentInfo.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
		presentInfo.waitSemaphoreCount = 1;
		presentInfo.pWaitSemaphores = &computeFinishedSemaphores[imageIndex];

		VkSwapchainKHR swapChains[] = { swapChain };
		presentInfo.swapchainCount = 1;
		presentInfo.pSwapchains = swapChains;
		presentInfo.pImageIndices = &imageIndex;
		presentInfo.pResults = nullptr;

		result = vkQueuePresentKHR(presentQueue, &presentInfo);

		if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || GLFWWindowContext::framebufferResized)
		{
			GLFWWindowContext::framebufferResized = false;
			recreateSwapChain(window);
		}
		else if (result != VK_SUCCESS)
		{
			throw std::runtime_error("failed to present swap chain image!");
		}

		currentFrame = (currentFrame + 1) % VulkanConfig::MAX_FRAMES_IN_FLIGHT;

		double currentTime = glfwGetTime();
		lastFrameTime = (currentTime - lastTime);
		lastTime = currentTime;
	}

	void createSyncObjects()
	{
		renderFinishedSemaphores.resize(swapChainImages.size());
		imageAvailableSemaphores.resize(VulkanConfig::MAX_FRAMES_IN_FLIGHT);

		computeInFlightFences.resize(frames);
		computeFinishedSemaphores.resize(swapChainImages.size());

		inFlightFences.resize(VulkanConfig::MAX_FRAMES_IN_FLIGHT);

		VkSemaphoreCreateInfo semaphoreInfo{};
		semaphoreInfo.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

		VkFenceCreateInfo fenceInfo{};
		fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
		fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

		for (size_t i = 0; i < VulkanConfig::MAX_FRAMES_IN_FLIGHT; i++)
		{
			if (
				vkCreateSemaphore(VulkanConfig::device, &semaphoreInfo, nullptr, &imageAvailableSemaphores[i]) != VK_SUCCESS ||
				vkCreateFence(VulkanConfig::device, &fenceInfo, nullptr, &inFlightFences[i]) != VK_SUCCESS ||
				vkCreateFence(VulkanConfig::device, &fenceInfo, nullptr, &computeInFlightFences[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create semaphores!");
			}
			setupDebugObjectName(VK_OBJECT_TYPE_SEMAPHORE, imageAvailableSemaphores[i], "imageAvailableSemaphores[" + std::string{i} + "]");
			setupDebugObjectName(VK_OBJECT_TYPE_FENCE, inFlightFences[i], "inFlightFences[" + std::string{i} + "]");
		}

		for (size_t i = 0; i < swapChainImages.size(); i++)
		{
			if (vkCreateSemaphore(VulkanConfig::device, &semaphoreInfo, nullptr, &computeFinishedSemaphores[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create semaphores!");
			}

			setupDebugObjectName(VK_OBJECT_TYPE_SEMAPHORE, computeFinishedSemaphores[i], "computeFinishedSemaphores[" + std::string{i} + "]");
		}
	
		if (vkCreateFence(VulkanConfig::device, &fenceInfo, nullptr, &computeFinished) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create compute fence!");
		};
	}

	void setupComputeCommandBuffer()
	{
		QueueFamilyIndices queueFamilyIndices = QueueFamily::findQueueFamilies(VulkanConfig::physicalDevice, surface);

		VkCommandPoolCreateInfo poolInfo{};
		poolInfo.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
		poolInfo.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
		poolInfo.queueFamilyIndex = queueFamilyIndices.graphicsAndComputeFamily.value();

		if (vkCreateCommandPool(VulkanConfig::device, &poolInfo, nullptr, &computeCommandPool) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create command pool!");
		}

		VkCommandBufferAllocateInfo allocInfo{};
		allocInfo.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
		allocInfo.commandPool = computeCommandPool;
		allocInfo.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
		allocInfo.commandBufferCount = frames;

		if (vkAllocateCommandBuffers(VulkanConfig::device, &allocInfo, computeCommandBuffer.data()) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to allocate command buffers!");
		}
		
		setupDebugObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, computeCommandBuffer[0], "computeCommandBuffer[0]");
		setupDebugObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, computeCommandBuffer[1], "computeCommandBuffer[1]");
	};

	void recordComputeCommandBuffer()
	{
		VkCommandBuffer commandBuffer = CommandBuffer::beginSingleTimeCommands(VulkanConfig::device);

		vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelines.compute);

		vkCmdBindDescriptorSets(commandBuffer, VK_PIPELINE_BIND_POINT_COMPUTE, pipelineLayouts.compute, 0, 1, &computeDescriptorSets[0], 0, 0);
	
		int texWidth 	= VulkanConfig::swapChainExtent.width;
		int texHeight	= VulkanConfig::swapChainExtent.height;

		vkCmdDispatch(commandBuffer, texWidth/10, texHeight/10, 1);

		vkEndCommandBuffer(commandBuffer);

		VkSubmitInfo submitInfo{};
		submitInfo.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
		submitInfo.commandBufferCount = 1;
		submitInfo.pCommandBuffers = &commandBuffer;

		vkQueueSubmit(VulkanConfig::graphicsAndComputeQueue, 1, &submitInfo, computeFinished);
		vkQueueWaitIdle(VulkanConfig::graphicsAndComputeQueue);
	}

	uint32_t findMemoryType(uint32_t typeFilter, VkMemoryPropertyFlags properties)
	{
		VkPhysicalDeviceMemoryProperties memProperties;
		vkGetPhysicalDeviceMemoryProperties(VulkanConfig::physicalDevice, &memProperties);

		for (uint32_t i = 0; i < memProperties.memoryTypeCount; i++)
		{
			if ((typeFilter & (1 << i)) && (memProperties.memoryTypes[i].propertyFlags & properties) == properties)
			{
				return i;
			}
		}

		throw std::runtime_error("failed to find a suitable memory type!");
	}

	void setupSampler()
	{
		VkPhysicalDeviceProperties properties{};
		vkGetPhysicalDeviceProperties(VulkanConfig::physicalDevice, &properties);
		
		VkSamplerCreateInfo samplerInfo{
			.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO,
			.magFilter = VK_FILTER_LINEAR,
			.minFilter = VK_FILTER_LINEAR,
			.mipmapMode = VK_SAMPLER_MIPMAP_MODE_LINEAR,
			.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT,
			.mipLodBias = 0.f,
			.anisotropyEnable = VK_TRUE,
			.maxAnisotropy = properties.limits.maxSamplerAnisotropy,
			.compareEnable = VK_FALSE,
			.compareOp = VK_COMPARE_OP_ALWAYS,
			.minLod = 0.f,
			.maxLod = VK_LOD_CLAMP_NONE,
			.borderColor = VK_BORDER_COLOR_INT_OPAQUE_WHITE,
			.unnormalizedCoordinates = VK_FALSE
		};		
		
		if (vkCreateSampler(VulkanConfig::device, &samplerInfo, nullptr, &sampler))
		{
			throw std::runtime_error("failed to create sampler!");	
		};
	};

	void recreateSwapChain(GLFWwindow * window)
	{
		int width = 0, height = 0;
		glfwGetFramebufferSize(window, &width, &height);

		while (width == 0 || height == 0)
		{
			glfwGetFramebufferSize(window, &width, &height);
			glfwWaitEvents();
		}

		vkDeviceWaitIdle(VulkanConfig::device);

		cleanupSwapChain();

		createSwapChain(window);
		createImageViews();
		createFramebuffers();
		setupAccumulationImage();
		setupAccumulationImageView();
		setupComputeImage();
		setupComputeImageView();
		recordRaytraceCompute();
	}

	void createFramebuffers()
	{
		swapChainFramebuffers.resize(swapChainImageViews.size());

		for (size_t i = 0; i < swapChainImageViews.size(); i++)
		{
			std::array<VkImageView, 1> attachments = {
				swapChainImageViews[i], 
			};
			
			VkFramebufferCreateInfo framebufferInfo{};
			framebufferInfo.sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO;
			framebufferInfo.renderPass = basicRenderPasses.renderPass;
			framebufferInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
			framebufferInfo.pAttachments = attachments.data();
			framebufferInfo.width = VulkanConfig::swapChainExtent.width;
			framebufferInfo.height = VulkanConfig::swapChainExtent.height;
			framebufferInfo.layers = 1;

			if (vkCreateFramebuffer(VulkanConfig::device, &framebufferInfo, nullptr, &swapChainFramebuffers[i]) != VK_SUCCESS)
			{
				throw std::runtime_error("failed to create framebuffer!");
			};
		}
	}

	void createRenderPass()
	{
		VkAttachmentDescription colorAttachment{};
		colorAttachment.format = VK_FORMAT_R8G8B8A8_SRGB;
		colorAttachment.samples = VK_SAMPLE_COUNT_1_BIT; 
		colorAttachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
		colorAttachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
		colorAttachment.stencilLoadOp = VK_ATTACHMENT_LOAD_OP_DONT_CARE;
		colorAttachment.stencilStoreOp = VK_ATTACHMENT_STORE_OP_DONT_CARE;
		colorAttachment.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
		colorAttachment.finalLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR;

		VkAttachmentReference colorAttachmentRef{};
		colorAttachmentRef.attachment = 0;
		colorAttachmentRef.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL;

		VkSubpassDescription subpass{};
		subpass.pipelineBindPoint = VK_PIPELINE_BIND_POINT_GRAPHICS;
		subpass.colorAttachmentCount = 1;
		subpass.pColorAttachments = &colorAttachmentRef;

		std::array<VkAttachmentDescription, 1> attachments = {colorAttachment};
		VkRenderPassCreateInfo renderPassInfo{};
		renderPassInfo.sType = VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO;
		renderPassInfo.attachmentCount = static_cast<uint32_t>(attachments.size());
		renderPassInfo.pAttachments = attachments.data();
		renderPassInfo.subpassCount = 1;
		renderPassInfo.pSubpasses = &subpass;

		if (vkCreateRenderPass(VulkanConfig::device, &renderPassInfo, nullptr, &basicRenderPasses.renderPass) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to create render pass!");
		}
	}

	void transitionImageLayout(VkAccessFlags srcMask, VkAccessFlags dstMask, VkImageLayout oldLayout, VkImageLayout newLayout, VkPipelineStageFlags srcStage, VkPipelineStageFlags dstStage, VkImageAspectFlags aspectMask, VkImage& image, VkCommandBuffer& commandBuffer)
	{
		VkImageMemoryBarrier barrier
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
			.srcAccessMask = srcMask,
			.dstAccessMask = dstMask,
			.oldLayout = oldLayout,
			.newLayout = newLayout,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = image
		};

		barrier.subresourceRange.aspectMask = aspectMask; 
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.levelCount = 1;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;

		vkCmdPipelineBarrier(
			commandBuffer,
			srcStage, dstStage,
			0,
			0, nullptr,
			0, nullptr,
			1, &barrier);	
	};

	void loadModel()
	{
		model = new Model("/resource/models/suzanne.obj", VulkanConfig::device, VulkanConfig::physicalDevice, VulkanConfig::graphicsAndComputeQueue);
	}

	void setupComputeImage()
	{
		int texWidth 	= VulkanConfig::swapChainExtent.width;
		int texHeight	= VulkanConfig::swapChainExtent.height;		
		
		VkImageCreateInfo imageInfo
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
			.flags = 0,
			.imageType = VK_IMAGE_TYPE_2D,
			.format = VK_FORMAT_R8G8B8A8_UNORM,
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = VK_SAMPLE_COUNT_1_BIT,
			.tiling = VK_IMAGE_TILING_LINEAR,
			.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT,		 
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
			.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
		};

		imageInfo.extent.width = static_cast<uint32_t>(texWidth);
		imageInfo.extent.height = static_cast<uint32_t>(texHeight);
		imageInfo.extent.depth = 1;

		if(vkCreateImage(VulkanConfig::device, &imageInfo, nullptr, &textures.compute.image))
		{
			throw std::runtime_error("failed to create image!");
		};	

		VkMemoryRequirements memRequirements;
		vkGetImageMemoryRequirements(VulkanConfig::device, textures.compute.image, &memRequirements);
		
		VkMemoryAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
		};

		if (vkAllocateMemory(VulkanConfig::device, &allocInfo, nullptr, &textures.compute.imageMemory) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to allocate image memory!");	
		};
		
		vkBindImageMemory(VulkanConfig::device, textures.compute.image, textures.compute.imageMemory, 0);
		setupDebugObjectName(VK_OBJECT_TYPE_IMAGE, textures.compute.image, "textures.compute.image");
	}	

	void setupComputeImageView()
	{
		VkImageViewCreateInfo viewInfo
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = textures.compute.image,
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			//.format = VK_FORMAT_R32G32B32A32_SFLOAT
			.format = VK_FORMAT_R8G8B8A8_UNORM
		};		

		viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		if (vkCreateImageView(VulkanConfig::device, &viewInfo, nullptr, &textures.compute.imageView))
		{
			throw std::runtime_error("failed to create image view!");	
		};
	};

	void setupEarthTexture()
	{
		const std::string path = ROOT_DIR + "/resource/textures/earthmap.jpg";
		int texWidth, texHeight, texChannels;
		stbi_uc* pixels = stbi_load(path.c_str(), &texWidth, &texHeight, &texChannels, STBI_rgb_alpha);		
		
		if (!pixels)
		{
			throw std::runtime_error("failed to load texture image!");	
		};
		
		VkDeviceSize imageSize = texWidth * texHeight * 4;
		int mipLevels = static_cast<uint32_t>(std::floor(std::log2(std::max(texWidth, texHeight)))) + 1;	
	
		VkBuffer stagingBuffer;
		VkDeviceMemory stagingBufferMemory;
		
		Buffer::create(imageSize, VK_BUFFER_USAGE_TRANSFER_SRC_BIT, VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, stagingBuffer, stagingBufferMemory, VulkanConfig::device, VulkanConfig::physicalDevice);		
		
		void * data;
		vkMapMemory(VulkanConfig::device, stagingBufferMemory, 0, imageSize, 0, &data);
		
		memcpy(data, pixels, static_cast<size_t>(imageSize));	
		vkUnmapMemory(VulkanConfig::device, stagingBufferMemory);
		
		stbi_image_free(pixels);
		
		VkImageCreateInfo imageInfo{
			.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
			.flags = 0,
			.imageType = VK_IMAGE_TYPE_2D,
			.format = VK_FORMAT_R8G8B8A8_SRGB,
			.mipLevels = static_cast<uint32_t>(mipLevels),
			.arrayLayers = 1,
			.samples = VK_SAMPLE_COUNT_1_BIT,
			.tiling = VK_IMAGE_TILING_OPTIMAL,
			.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,		 
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
			.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED};

		imageInfo.extent.width = static_cast<uint32_t>(texWidth);
		imageInfo.extent.height = static_cast<uint32_t>(texHeight);
		imageInfo.extent.depth = 1;

		if(vkCreateImage(VulkanConfig::device, &imageInfo, nullptr, &textures.earth.image))
		{
			throw std::runtime_error("failed to create image!");
		};	
		
		VkMemoryRequirements memRequirements;
		vkGetImageMemoryRequirements(VulkanConfig::device, textures.earth.image, &memRequirements);
		
		VkMemoryAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
		};
		
		if (vkAllocateMemory(VulkanConfig::device, &allocInfo, nullptr, &textures.earth.imageMemory) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to allocate image memory!");	
		};
		
		vkBindImageMemory(VulkanConfig::device, textures.earth.image, textures.earth.imageMemory, 0);
		
		VkCommandBuffer commandBuffer = CommandBuffer::beginSingleTimeCommands(VulkanConfig::device);		
		
		VkImageMemoryBarrier barrier{
			.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
			.srcAccessMask = 0,
			.dstAccessMask = 0,
			.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
			.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
			.image = textures.earth.image};

		barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; 
		barrier.subresourceRange.baseMipLevel = 0;
		barrier.subresourceRange.levelCount = 1;
		barrier.subresourceRange.baseArrayLayer = 0;
		barrier.subresourceRange.layerCount = 1;

		VkPipelineStageFlags srcStage;
		VkPipelineStageFlags dstStage;
		
		barrier.srcAccessMask = 0;
		barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;

		srcStage = VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;
		dstStage = VK_PIPELINE_STAGE_TRANSFER_BIT;		
		vkCmdPipelineBarrier(
			commandBuffer,
			srcStage, dstStage,
			0,
			0, nullptr,
			0, nullptr,
			1, &barrier);	
		
		CommandBuffer::endSingleTimeCommands(commandBuffer, VulkanConfig::graphicsAndComputeQueue, VulkanConfig::device);		

		commandBuffer = CommandBuffer::beginSingleTimeCommands(VulkanConfig::device);	
		
		VkBufferImageCopy region{
			.bufferOffset = 0,
			.bufferRowLength = 0,
			.bufferImageHeight = 0,
			.imageOffset = {0,0,0},
			.imageExtent = {static_cast<uint32_t>(texWidth), static_cast<uint32_t>(texHeight), 1}
		};	

		region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		region.imageSubresource.mipLevel = 0;
		region.imageSubresource.baseArrayLayer = 0;
		region.imageSubresource.layerCount = 1;

		vkCmdCopyBufferToImage(
			commandBuffer,
			stagingBuffer,
			textures.earth.image,
			VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
			1,
			&region);	
	
		CommandBuffer::endSingleTimeCommands(commandBuffer, VulkanConfig::graphicsAndComputeQueue, VulkanConfig::device);

		commandBuffer = CommandBuffer::beginSingleTimeCommands(VulkanConfig::device);	
		barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
		barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;

		barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
		barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
		
		srcStage = VK_PIPELINE_STAGE_TRANSFER_BIT;	
		dstStage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;	
		vkCmdPipelineBarrier(
		commandBuffer,
		srcStage, dstStage,
		0,
		0, nullptr,
		0, nullptr,
		1, &barrier);	
		
		CommandBuffer::endSingleTimeCommands(commandBuffer, VulkanConfig::graphicsAndComputeQueue, VulkanConfig::device);		

		vkDestroyBuffer(VulkanConfig::device, stagingBuffer, nullptr);
		vkFreeMemory(VulkanConfig::device, stagingBufferMemory, nullptr);
	}	

	void setupEarthImageView()
	{
		VkImageViewCreateInfo viewInfo
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = textures.earth.image,
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = VK_FORMAT_R8G8B8A8_SRGB
		};		

		viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		if (vkCreateImageView(VulkanConfig::device, &viewInfo, nullptr, &textures.earth.imageView))
		{
			throw std::runtime_error("failed to create image view!");	
		};
	};

	void setupAccumulationImage()
	{
		int texWidth 	= VulkanConfig::swapChainExtent.width;
		int texHeight	= VulkanConfig::swapChainExtent.height;		
		
		VkImageCreateInfo imageInfo
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO,
			.flags = 0,
			.imageType = VK_IMAGE_TYPE_2D,
			.format = VK_FORMAT_R32G32B32A32_SFLOAT,
			.mipLevels = 1,
			.arrayLayers = 1,
			.samples = VK_SAMPLE_COUNT_1_BIT,
			.tiling = VK_IMAGE_TILING_OPTIMAL,
			.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_STORAGE_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,		 
			.sharingMode = VK_SHARING_MODE_EXCLUSIVE,
			.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED
		};

		imageInfo.extent.width = static_cast<uint32_t>(texWidth);
		imageInfo.extent.height = static_cast<uint32_t>(texHeight);
		imageInfo.extent.depth = 1;

		if(vkCreateImage(VulkanConfig::device, &imageInfo, nullptr, &textures.accumulation.image))
		{
			throw std::runtime_error("failed to create image!");
		};	

		VkMemoryRequirements memRequirements;
		vkGetImageMemoryRequirements(VulkanConfig::device, textures.accumulation.image, &memRequirements);
		
		VkMemoryAllocateInfo allocInfo{
			.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
			.allocationSize = memRequirements.size,
			.memoryTypeIndex = findMemoryType(memRequirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT)
		};

		if (vkAllocateMemory(VulkanConfig::device, &allocInfo, nullptr, &textures.accumulation.imageMemory) != VK_SUCCESS)
		{
			throw std::runtime_error("failed to allocate image memory!");	
		};
		
		vkBindImageMemory(VulkanConfig::device, textures.accumulation.image, textures.accumulation.imageMemory, 0);
		setupDebugObjectName(VK_OBJECT_TYPE_IMAGE, textures.accumulation.image, "textures.accumulation.image");
	}	

	void setupAccumulationImageView()
	{
		VkImageViewCreateInfo viewInfo
		{
			.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
			.image = textures.accumulation.image,
			.viewType = VK_IMAGE_VIEW_TYPE_2D,
			.format = VK_FORMAT_R32G32B32A32_SFLOAT
		};		

		viewInfo.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
		viewInfo.subresourceRange.baseMipLevel = 0;
		viewInfo.subresourceRange.levelCount = 1;
		viewInfo.subresourceRange.baseArrayLayer = 0;
		viewInfo.subresourceRange.layerCount = 1;

		if (vkCreateImageView(VulkanConfig::device, &viewInfo, nullptr, &textures.accumulation.imageView))
		{
			throw std::runtime_error("failed to create image view!");	
		};
	};

	void recordRaytraceCompute()
	{
		VkCommandBuffer commandBuffer = CommandBuffer::beginSingleTimeCommands(VulkanConfig::device);

		setupDebugObjectName(VK_OBJECT_TYPE_COMMAND_BUFFER, commandBuffer, "raytraceCommandBuffer");

		VkClearColorValue clearColor = {0.f, 0.f, 0.f, 0.f};
		
		VkImageSubresourceRange subresourceRange;

		subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT; 
		subresourceRange.baseMipLevel = 0;
		subresourceRange.levelCount = 1;
		subresourceRange.baseArrayLayer = 0;
		subresourceRange.layerCount = 1;

		transitionImageLayout(0, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_IMAGE_ASPECT_COLOR_BIT, textures.accumulation.image, commandBuffer);

		transitionImageLayout(0, VK_ACCESS_SHADER_WRITE_BIT, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL, VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_IMAGE_ASPECT_COLOR_BIT, textures.compute.image, commandBuffer);

		vkCmdClearColorImage(
			commandBuffer,
			textures.accumulation.image,
			VK_IMAGE_LAYOUT_GENERAL,
			&clearColor,
			1,
			&subresourceRange
		);

		CommandBuffer::endSingleTimeCommands(commandBuffer, VulkanConfig::graphicsAndComputeQueue, VulkanConfig::device);

		UniformData ud;
		ud.width = VulkanConfig::swapChainExtent.width;
		ud.height = VulkanConfig::swapChainExtent.height;
		for (int i = 0; i < SAMPLE_COUNT; i++)
		{
			std::cout << i + 1 << " out of " <<  SAMPLE_COUNT << " images finished.\n";
			vkWaitForFences(VulkanConfig::device, 1, &computeFinished, VK_TRUE, UINT64_MAX);
			vkResetFences(VulkanConfig::device, 1, &computeFinished);
			ud.index = i + 1;
			memcpy(uniformBuffersMapped[0].uniform, &ud, sizeof(ud));
			setupComputeDescriptorSets();
			recordComputeCommandBuffer();
		};
	};

	void createSwapChain(GLFWwindow * window)
	{
		SwapChainSupportDetails swapChainSupport = querySwapChainSupport(VulkanConfig::physicalDevice);

		VkSurfaceFormatKHR surfaceFormat = chooseSwapSurfaceFormat(swapChainSupport.formats);
		VkPresentModeKHR presentMode = chooseSwapPresentMode(swapChainSupport.presentModes);
		VkExtent2D extent = chooseSwapExtent(swapChainSupport.capabilities, window);

		uint32_t imageCount = swapChainSupport.capabilities.minImageCount + 1;

		if (swapChainSupport.capabilities.maxImageCount > 0 && imageCount > swapChainSupport.capabilities.maxImageCount)
		{
			imageCount = swapChainSupport.capabilities.maxImageCount;
		}

		VkSwapchainCreateInfoKHR createInfo{};
		createInfo.sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR;
		createInfo.surface = surface;
		createInfo.minImageCount = imageCount;
		createInfo.imageFormat = surfaceFormat.format;
		createInfo.imageColorSpace = surfaceFormat.colorSpace;
		createInfo.imageExtent = extent;
		createInfo.imageArrayLayers = 1;
		createInfo.imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;

		QueueFamilyIndices indices = QueueFamily::findQueueFamilies(VulkanConfig::physicalDevice, surface);
		uint32_t queueFamilyIndices[] = {indices.graphicsAndComputeFamily.value(), indices.presentFamily.value()};

		if (indices.graphicsAndComputeFamily != indices.presentFamily)
		{
			createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
			createInfo.queueFamilyIndexCount = 2;
			createInfo.pQueueFamilyIndices = queueFamilyIndices;
		}
		else
		{
			createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
			createInfo.queueFamilyIndexCount = 0;
			createInfo.pQueueFamilyIndices = nullptr;
		}

		createInfo.preTransform = swapChainSupport.capabilities.currentTransform;
		createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
		createInfo.presentMode = presentMode;
		createInfo.clipped = VK_TRUE;
		createInfo.oldSwapchain = VK_NULL_HANDLE;

		if (vkCreateSwapchainKHR(VulkanConfig::device, &createInfo, nullptr, &swapChain) != VK_SUCCESS)
		{
			throw std::runtime_error("faild to create swap chain!");
		}

		vkGetSwapchainImagesKHR(VulkanConfig::device, swapChain, &imageCount, nullptr);
		swapChainImages.resize(imageCount);
		vkGetSwapchainImagesKHR(VulkanConfig::device, swapChain, &imageCount, swapChainImages.data());

		swapChainImageFormat = surfaceFormat.format;
		VulkanConfig::swapChainExtent = extent;
	}
};
