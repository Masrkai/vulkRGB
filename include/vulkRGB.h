#ifndef VULKRGB_H
#define VULKRGB_H

#include <vulkan/vulkan.h>
#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>
#include <stdbool.h>

#define APP_MAX_FRAMES_IN_FLIGHT 2

extern const char *VALIDATION_LAYERS[];
extern const uint32_t VALIDATION_LAYER_COUNT;

typedef struct App {
    GLFWwindow *window;

    VkInstance instance;
    VkSurfaceKHR surface;

    VkPhysicalDevice physicalDevice;
    VkDevice device;

    VkQueue graphicsQueue;
    VkQueue presentQueue;

    VkSwapchainKHR swapchain;
    uint32_t swapchainImageCount;
    VkImage *swapchainImages;
    VkImageView *swapchainImageViews;
    VkFormat swapchainImageFormat;
    VkExtent2D swapchainExtent;

    VkRenderPass renderPass;
    VkPipelineLayout pipelineLayout;
    VkPipeline graphicsPipeline;

    VkFramebuffer *framebuffers;

    VkBuffer vertexBuffer;
    VkDeviceMemory vertexBufferMemory;

    VkCommandPool commandPool;
    VkCommandBuffer commandBuffers[APP_MAX_FRAMES_IN_FLIGHT];

    VkSemaphore *imageAvailableSemaphores;
    VkSemaphore *renderFinishedSemaphores;
    VkFence *inFlightFences;

    uint32_t currentFrame;

    uint32_t graphicsQueueFamilyIndex;
    uint32_t presentQueueFamilyIndex;
} App;

int  app_init(App *app);
void app_run(App *app);
void app_cleanup(App *app);

bool app_create_window_surface(App *app, const char *title, int width, int height);
void app_destroy_window_surface(App *app);
bool app_create_instance(App *app);
void app_destroy_instance(App *app);
bool app_pick_physical_device(App *app, VkPhysicalDevice *out_device);
bool app_create_logical_device(App *app);
void app_destroy_device(App *app);
uint32_t app_find_memory_type(App *app, uint32_t typeFilter, VkMemoryPropertyFlags properties);
bool app_create_swapchain(App *app);
void app_destroy_swapchain(App *app);
bool app_create_render_pass(App *app);
void app_destroy_render_pass(App *app);
bool app_create_pipeline(App *app);
void app_destroy_pipeline(App *app);
bool app_create_framebuffers(App *app);
void app_destroy_framebuffers(App *app);
bool app_create_vertex_buffer(App *app);
void app_destroy_vertex_buffer(App *app);
bool app_create_command_buffers(App *app);
void app_destroy_command_buffers(App *app);
void app_record_command_buffer(App *app, VkCommandBuffer commandBuffer, uint32_t imageIndex);
void app_draw_frame(App *app);
void app_recreate_swapchain(App *app);

#endif