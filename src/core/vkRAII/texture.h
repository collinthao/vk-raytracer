#pragma once

namespace vk
{
	struct Texture
	{
		~Texture()
		{
			vkDestroyImage(VulkanConfig::device, image, VK_NULL_HANDLE);
			vkDestroyImageView(VulkanConfig::device, imageView, VK_NULL_HANDLE);
			vkFreeMemory(VulkanConfig::device, imageMemory, VK_NULL_HANDLE);
		};

		VkImage        image;
		VkImageView    imageView;
		VkDeviceMemory imageMemory;
	};
}
