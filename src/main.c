#define _POSIX_C_SOURCE 199309L
#include "vulkRGB.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

int app_init(App *app) {
    // Initialize GLFW
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW!\n");
        return -1;
    }

    // Create Vulkan instance first (required to create the surface)
    if (!app_create_instance(app)) {
        return -1;
    }

    // Create window and surface
    if (!app_create_window_surface(app, "vulkRGB", 400, 400)) {
        app_destroy_instance(app);
        return -1;
    }

    // Pick physical device
    if (!app_pick_physical_device(app, &app->physicalDevice)) {
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create logical device
    if (!app_create_logical_device(app)) {
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create swapchain
    if (!app_create_swapchain(app)) {
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create render pass
    if (!app_create_render_pass(app)) {
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create graphics pipeline
    if (!app_create_pipeline(app)) {
        app_destroy_render_pass(app);
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create framebuffers
    if (!app_create_framebuffers(app)) {
        app_destroy_pipeline(app);
        app_destroy_render_pass(app);
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create command pool
    VkCommandPoolCreateInfo poolInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .queueFamilyIndex = app->graphicsQueueFamilyIndex,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
    };

    if (vkCreateCommandPool(app->device, &poolInfo, NULL, &app->commandPool) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create command pool!\n");
        app_destroy_framebuffers(app);
        app_destroy_pipeline(app);
        app_destroy_render_pass(app);
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create command buffers
    if (!app_create_command_buffers(app)) {
        vkDestroyCommandPool(app->device, app->commandPool, NULL);
        app_destroy_framebuffers(app);
        app_destroy_pipeline(app);
        app_destroy_render_pass(app);
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create vertex buffer (uses a command buffer to copy staging data)
    if (!app_create_vertex_buffer(app)) {
        app_destroy_command_buffers(app);
        vkDestroyCommandPool(app->device, app->commandPool, NULL);
        app_destroy_framebuffers(app);
        app_destroy_pipeline(app);
        app_destroy_render_pass(app);
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    // Create synchronization objects
    app->imageAvailableSemaphores = malloc(sizeof(VkSemaphore) * APP_MAX_FRAMES_IN_FLIGHT);
    app->renderFinishedSemaphores = malloc(sizeof(VkSemaphore) * APP_MAX_FRAMES_IN_FLIGHT);
    app->inFlightFences = malloc(sizeof(VkFence) * APP_MAX_FRAMES_IN_FLIGHT);

    if (!app->imageAvailableSemaphores || !app->renderFinishedSemaphores || !app->inFlightFences) {
        fprintf(stderr, "Failed to allocate synchronization objects!\n");
        app_destroy_command_buffers(app);
        app_destroy_vertex_buffer(app);
        vkDestroyCommandPool(app->device, app->commandPool, NULL);
        app_destroy_framebuffers(app);
        app_destroy_pipeline(app);
        app_destroy_render_pass(app);
        app_destroy_swapchain(app);
        app_destroy_device(app);
        app_destroy_window_surface(app);
        app_destroy_instance(app);
        return -1;
    }

    VkSemaphoreCreateInfo semaphoreInfo = {
        .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO,
    };

    VkFenceCreateInfo fenceInfo = {
        .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO,
        .flags = VK_FENCE_CREATE_SIGNALED_BIT,
    };

    for (size_t i = 0; i < APP_MAX_FRAMES_IN_FLIGHT; i++) {
        if (vkCreateSemaphore(app->device, &semaphoreInfo, NULL, &app->imageAvailableSemaphores[i]) != VK_SUCCESS ||
            vkCreateSemaphore(app->device, &semaphoreInfo, NULL, &app->renderFinishedSemaphores[i]) != VK_SUCCESS ||
            vkCreateFence(app->device, &fenceInfo, NULL, &app->inFlightFences[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to create synchronization objects for frame %zu!\n", i);
            // Cleanup already created semaphores/fences
            for (size_t j = 0; j < i; j++) {
                vkDestroySemaphore(app->device, app->imageAvailableSemaphores[j], NULL);
                vkDestroySemaphore(app->device, app->renderFinishedSemaphores[j], NULL);
                vkDestroyFence(app->device, app->inFlightFences[j], NULL);
            }
            free(app->imageAvailableSemaphores);
            free(app->renderFinishedSemaphores);
            free(app->inFlightFences);
            app_destroy_command_buffers(app);
            app_destroy_vertex_buffer(app);
            vkDestroyCommandPool(app->device, app->commandPool, NULL);
            app_destroy_framebuffers(app);
            app_destroy_pipeline(app);
            app_destroy_render_pass(app);
            app_destroy_swapchain(app);
            app_destroy_device(app);
            app_destroy_window_surface(app);
            app_destroy_instance(app);
            return -1;
        }
    }

    app->currentFrame = 0;

    return 0;
}

#define FRAME_TARGET_FPS 60.0
#define FRAME_TARGET_TIME_NS 1000000000.0 / FRAME_TARGET_FPS

void app_run(App *app) {
    struct timespec last;
    clock_gettime(CLOCK_MONOTONIC, &last);

    while (!glfwWindowShouldClose(app->window)) {
        glfwPollEvents();
        app_draw_frame(app);

        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        long long elapsed = (now.tv_sec - last.tv_sec) * 1000000000LL + (now.tv_nsec - last.tv_nsec);
        long long remaining = (long long)FRAME_TARGET_TIME_NS - elapsed;
        if (remaining > 0) {
            struct timespec sleep = {
                .tv_sec = remaining / 1000000000LL,
                .tv_nsec = remaining % 1000000000LL,
            };
            nanosleep(&sleep, NULL);
        }

        clock_gettime(CLOCK_MONOTONIC, &now);
        last = now;
    }

    vkDeviceWaitIdle(app->device);
}

void app_cleanup(App *app) {
    // Cleanup synchronization objects
    for (size_t i = 0; i < APP_MAX_FRAMES_IN_FLIGHT; i++) {
        vkDestroySemaphore(app->device, app->renderFinishedSemaphores[i], NULL);
        vkDestroySemaphore(app->device, app->imageAvailableSemaphores[i], NULL);
        vkDestroyFence(app->device, app->inFlightFences[i], NULL);
    }
    free(app->imageAvailableSemaphores);
    free(app->renderFinishedSemaphores);
    free(app->inFlightFences);

    // Cleanup command buffers
    app_destroy_command_buffers(app);

    // Cleanup vertex buffer
    app_destroy_vertex_buffer(app);

    // Cleanup command pool
    vkDestroyCommandPool(app->device, app->commandPool, NULL);

    // Cleanup framebuffers
    app_destroy_framebuffers(app);

    // Cleanup pipeline
    app_destroy_pipeline(app);

    // Cleanup swapchain
    app_destroy_swapchain(app);

    // Cleanup device
    app_destroy_device(app);

    // Cleanup surface and window
    app_destroy_window_surface(app);

    // Cleanup instance
    app_destroy_instance(app);
}

int main() {
    App app = {0};

    if (app_init(&app) != 0) {
        fprintf(stderr, "Failed to initialize app!\n");
        return 1;
    }

    app_run(&app);
    app_cleanup(&app);

    return 0;
}