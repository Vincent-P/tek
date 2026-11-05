#pragma once
#include "offalloc.h"
#include "vulkan.h"
#include <vulkan/vulkan.h>

// -- Device
#define FRAME_COUNT 2
// #define ENABLE_VALIDATION
#define MAX_BACKBUFFER_COUNT 5
#define VK_BUFFER_CAPACITY 64
#define VK_PROGRAM_CAPACITY 64
#define VK_RT_CAPACITY 16
#define VK_TEXTURE_CAPACITY 16
#define VK_BUFFER_TEXTURE_COPY_CAPACITY 64

typedef struct VulkanGraphicsProgram
{
	VkPipeline pipeline;
} VulkanGraphicsProgram;

typedef struct VulkanComputeProgram
{
	VkPipeline pipeline;
} VulkanComputeProgram;

typedef struct VulkanBuffer
{
	oa_allocation_t allocation;
	VkBuffer buffer;
	void* mapped;
	uint64_t gpu_address;
	uint32_t size;
	VkBufferCreateFlags flags;
	VkBufferUsageFlagBits  usage;
} VulkanBuffer;

typedef struct VulkanRenderTarget
{
	oa_allocation_t allocation;
	const char* debug_name;
	VkImage image;
	VkImageView image_view;
	VkFormat format;
	uint32_t memory_offset;
	uint32_t width;
	uint32_t height;
	int multisamples;
} VulkanRenderTarget;

typedef struct VulkanTexture
{
	oa_allocation_t allocation;
	const char* debug_name;
	VkImage image;
	VkImageView image_view;
	VkFormat format;
	uint32_t memory_offset;
	uint32_t width;
	uint32_t height;
	uint32_t upload_size; // temp
	bool had_first_upload;
} VulkanTexture;

struct VulkanDevice
{
	// device
	VkInstance instance;
	VkDevice device;
	VkQueue graphics_queue;
	VkPhysicalDevice physical_device;
	uint32_t graphics_family_idx;
#if defined(ENABLE_VALIDATION)
	PFN_vkCreateDebugUtilsMessengerEXT my_vkCreateDebugUtilsMessengerEXT;
	PFN_vkDestroyDebugUtilsMessengerEXT my_vkDestroyDebugUtilsMessengerEXT;
	PFN_vkCmdInsertDebugUtilsLabelEXT my_vkCmdInsertDebugUtilsLabelEXT;
	PFN_vkSetDebugUtilsObjectNameEXT my_vkSetDebugUtilsObjectNameEXT;
#endif
	PFN_vkCmdPushDescriptorSetKHR my_vkCmdPushDescriptorSetKHR;
	// memory
	oa_allocator_t main_memory_allocator;
	oa_allocator_t rt_memory_allocator;
	VkDeviceMemory main_memory;
	VkDeviceMemory rt_memory;
	void* main_memory_mapped;
	uint32_t main_memory_type_index;
	uint32_t rt_type_index;
	// command buffers
	VkCommandPool command_pool[FRAME_COUNT];
	VkCommandBuffer command_buffer[FRAME_COUNT];
	VkFence command_fence[FRAME_COUNT];
	uint32_t current_frame;
	// swapchain
	VkSwapchainKHR swapchain;
	uint32_t swapchain_image_count;
	int should_recreate_swapchain;
	uint32_t swapchain_width;
	uint32_t swapchain_height;
	VkSurfaceFormatKHR swapchain_format;
	void *swapchain_last_wnd;
	VkImage swapchain_images[MAX_BACKBUFFER_COUNT];
	VkSemaphore swapchain_acquire_semaphore[MAX_BACKBUFFER_COUNT];
	VkSemaphore swapchain_present_semaphore[MAX_BACKBUFFER_COUNT];
	// resources
	VulkanGraphicsProgram graphics_psos[VK_PROGRAM_CAPACITY];
	VulkanComputeProgram compute_psos[VK_PROGRAM_CAPACITY];
	VulkanBuffer buffers[VK_BUFFER_CAPACITY];
	VulkanRenderTarget rts[VK_RT_CAPACITY];
	VulkanTexture textures[VK_TEXTURE_CAPACITY];
	struct VulkanBufferTextureCopy buffer_texture_copies[VK_BUFFER_TEXTURE_COPY_CAPACITY];
	uint32_t buffer_texture_copies_length;
	uint32_t upload_buffer; // TEMP
	uint32_t upload_buffer_offset;
	VkSampler default_sampler;
	VkPipelineLayout pipeline_layout;
};

struct VulkanFrame
{
	VkCommandBuffer cmd;
	uint32_t iframe;
};

struct VulkanRenderPass
{
	VulkanFrame *frame;
	VulkanRenderTarget *color_rts[8];
	uint32_t color_rts_length;
	VulkanRenderTarget *depth_rt;
	uint32_t render_width;
	uint32_t render_height;
};
