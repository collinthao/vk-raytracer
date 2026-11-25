#pragma once

namespace vk
{
	struct Buffer
	{
		~Buffer()
		{
			vkDestroyBuffer(VulkanConfig::device, buffer, nullptr);
			vkFreeMemory(VulkanConfig::device, memory, nullptr);
		};		

		void * 	 	mapped;
		VkBuffer 	buffer;
		VkDeviceMemory 	memory;
	};
};
