#include "vulkRGB.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool app_create_vertex_buffer(App *app) {
    // Define vertices: {x, y, r, g, b}
    // Equilateral triangle with base 1.0, apex sqrt(3)/2 above the base
    float vertices[] = {
         0.0f, -0.3660f, 1.0f, 0.0f, 0.0f, // Top (red)
        -0.5f,  0.5f,    0.0f, 1.0f, 0.0f, // Bottom left (green)
         0.5f,  0.5f,    0.0f, 0.0f, 1.0f  // Bottom right (blue)
    };

    VkDeviceSize bufferSize = sizeof(vertices);

    // Create staging buffer
    VkBuffer stagingBuffer;
    VkDeviceMemory stagingBufferMemory;
    VkBufferCreateInfo bufferInfo = {
        .sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO,
        .size = bufferSize,
        .usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT,
        .sharingMode = VK_SHARING_MODE_EXCLUSIVE,
    };

    if (vkCreateBuffer(app->device, &bufferInfo, NULL, &stagingBuffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create staging buffer!\n");
        return false;
    }

    VkMemoryRequirements memRequirements;
    vkGetBufferMemoryRequirements(app->device, stagingBuffer, &memRequirements);

    VkMemoryAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO,
        .allocationSize = memRequirements.size,
        .memoryTypeIndex = app_find_memory_type(app, memRequirements.memoryTypeBits, 
                                                VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT),
    };

    if (vkAllocateMemory(app->device, &allocInfo, NULL, &stagingBufferMemory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate staging buffer memory!\n");
        vkDestroyBuffer(app->device, stagingBuffer, NULL);
        return false;
    }

    vkBindBufferMemory(app->device, stagingBuffer, stagingBufferMemory, 0);

    // Copy data to staging buffer
    void* data;
    vkMapMemory(app->device, stagingBufferMemory, 0, bufferSize, 0, &data);
    memcpy(data, vertices, (size_t)bufferSize);
    vkUnmapMemory(app->device, stagingBufferMemory);

    // Create vertex buffer
    bufferInfo.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
    if (vkCreateBuffer(app->device, &bufferInfo, NULL, &app->vertexBuffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create vertex buffer!\n");
        vkFreeMemory(app->device, stagingBufferMemory, NULL);
        vkDestroyBuffer(app->device, stagingBuffer, NULL);
        return false;
    }

    vkGetBufferMemoryRequirements(app->device, app->vertexBuffer, &memRequirements);
    allocInfo.allocationSize = memRequirements.size;
    allocInfo.memoryTypeIndex = app_find_memory_type(app, memRequirements.memoryTypeBits, 
                                                     VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (vkAllocateMemory(app->device, &allocInfo, NULL, &app->vertexBufferMemory) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate vertex buffer memory!\n");
        vkDestroyBuffer(app->device, app->vertexBuffer, NULL);
        vkFreeMemory(app->device, stagingBufferMemory, NULL);
        vkDestroyBuffer(app->device, stagingBuffer, NULL);
        return false;
    }

    vkBindBufferMemory(app->device, app->vertexBuffer, app->vertexBufferMemory, 0);

    // Copy from staging to vertex buffer
    VkCommandBuffer commandBuffer = app->commandBuffers[0]; // Use first command buffer temporarily
    
    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };

    vkBeginCommandBuffer(commandBuffer, &beginInfo);

    VkBufferCopy copyRegion = {
        .srcOffset = 0,
        .dstOffset = 0,
        .size = bufferSize,
    };
    vkCmdCopyBuffer(commandBuffer, stagingBuffer, app->vertexBuffer, 1, &copyRegion);

    vkEndCommandBuffer(commandBuffer);

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .commandBufferCount = 1,
        .pCommandBuffers = &commandBuffer,
    };

    vkQueueSubmit(app->graphicsQueue, 1, &submitInfo, VK_NULL_HANDLE);
    vkQueueWaitIdle(app->graphicsQueue);

    // Cleanup staging buffer
    vkFreeMemory(app->device, stagingBufferMemory, NULL);
    vkDestroyBuffer(app->device, stagingBuffer, NULL);

    return true;
}

bool app_create_command_buffers(App *app) {
    VkCommandBufferAllocateInfo allocInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = app->commandPool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = APP_MAX_FRAMES_IN_FLIGHT,
    };

    if (vkAllocateCommandBuffers(app->device, &allocInfo, app->commandBuffers) != VK_SUCCESS) {
        fprintf(stderr, "Failed to allocate command buffers!\n");
        return false;
    }

    return true;
}

void app_destroy_command_buffers(App *app) {
    vkFreeCommandBuffers(app->device, app->commandPool, APP_MAX_FRAMES_IN_FLIGHT, app->commandBuffers);
}

void app_record_command_buffer(App *app, VkCommandBuffer commandBuffer, uint32_t imageIndex) {
    VkCommandBufferBeginInfo beginInfo = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = 0,
        .pInheritanceInfo = NULL,
    };

    if (vkBeginCommandBuffer(commandBuffer, &beginInfo) != VK_SUCCESS) {
        fprintf(stderr, "Failed to begin recording command buffer!\n");
        return;
    }

    VkRenderPassBeginInfo renderPassInfo = {
        .sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO,
        .renderPass = app->renderPass,
        .framebuffer = app->framebuffers[imageIndex],
        .renderArea = {
            .offset = {0, 0},
            .extent = app->swapchainExtent,
        },
        .clearValueCount = 1,
        .pClearValues = &(VkClearValue){.color = {{0.0f, 0.0f, 0.0f, 1.0f}}},
    };

    vkCmdBeginRenderPass(commandBuffer, &renderPassInfo, VK_SUBPASS_CONTENTS_INLINE);

    vkCmdBindPipeline(commandBuffer, VK_PIPELINE_BIND_POINT_GRAPHICS, app->graphicsPipeline);

    float aspect = (float)app->swapchainExtent.height / (float)app->swapchainExtent.width;
    vkCmdPushConstants(commandBuffer, app->pipelineLayout, VK_SHADER_STAGE_VERTEX_BIT, 0, sizeof(float), &aspect);

    VkDeviceSize offsets[] = {0};
    vkCmdBindVertexBuffers(commandBuffer, 0, 1, &app->vertexBuffer, offsets);
    vkCmdDraw(commandBuffer, 3, 1, 0, 0); // 3 vertices, 1 instance, first vertex 0, first instance 0

    vkCmdEndRenderPass(commandBuffer);

    if (vkEndCommandBuffer(commandBuffer) != VK_SUCCESS) {
        fprintf(stderr, "Failed to record command buffer!\n");
    }
}

bool app_create_framebuffers(App *app) {
    app->framebuffers = malloc(sizeof(VkFramebuffer) * app->swapchainImageCount);
    if (!app->framebuffers) {
        fprintf(stderr, "Failed to allocate framebuffers array!\n");
        return false;
    }

    for (uint32_t i = 0; i < app->swapchainImageCount; i++) {
        VkImageView attachments[] = {
            app->swapchainImageViews[i]
        };

        VkFramebufferCreateInfo framebufferInfo = {
            .sType = VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO,
            .renderPass = app->renderPass,
            .attachmentCount = 1,
            .pAttachments = attachments,
            .width = app->swapchainExtent.width,
            .height = app->swapchainExtent.height,
            .layers = 1,
        };

        if (vkCreateFramebuffer(app->device, &framebufferInfo, NULL, &app->framebuffers[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to create framebuffer %d!\n", i);
            return false;
        }
    }

    return true;
}

void app_destroy_framebuffers(App *app) {
    for (uint32_t i = 0; i < app->swapchainImageCount; i++) {
        vkDestroyFramebuffer(app->device, app->framebuffers[i], NULL);
    }
    free(app->framebuffers);
}

void app_draw_frame(App *app) {
    vkWaitForFences(app->device, 1, &app->inFlightFences[app->currentFrame], VK_TRUE, UINT64_MAX);

    uint32_t imageIndex;
    VkResult result = vkAcquireNextImageKHR(app->device, app->swapchain, UINT64_MAX,
                                          app->imageAvailableSemaphores[app->currentFrame],
                                          VK_NULL_HANDLE, &imageIndex);

    if (result == VK_ERROR_OUT_OF_DATE_KHR) {
        app_recreate_swapchain(app);
        return;
    } else if (result != VK_SUCCESS && result != VK_SUBOPTIMAL_KHR) {
        fprintf(stderr, "Failed to acquire swap chain image!\n");
        return;
    }

    vkResetFences(app->device, 1, &app->inFlightFences[app->currentFrame]);

    vkResetCommandBuffer(app->commandBuffers[app->currentFrame], 0);
    app_record_command_buffer(app, app->commandBuffers[app->currentFrame], imageIndex);

    VkSemaphore waitSemaphores[] = {app->imageAvailableSemaphores[app->currentFrame]};
    VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
    VkSemaphore signalSemaphores[] = {app->renderFinishedSemaphores[app->currentFrame]};

    VkSubmitInfo submitInfo = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = waitSemaphores,
        .pWaitDstStageMask = waitStages,
        .commandBufferCount = 1,
        .pCommandBuffers = &app->commandBuffers[app->currentFrame],
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = signalSemaphores,
    };

    if (vkQueueSubmit(app->graphicsQueue, 1, &submitInfo, app->inFlightFences[app->currentFrame]) != VK_SUCCESS) {
        fprintf(stderr, "Failed to submit draw command buffer!\n");
        return;
    }

    VkSwapchainKHR swapChains[] = {app->swapchain};
    VkPresentInfoKHR presentInfo = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = signalSemaphores,
        .swapchainCount = 1,
        .pSwapchains = swapChains,
        .pImageIndices = &imageIndex,
    };

    result = vkQueuePresentKHR(app->presentQueue, &presentInfo);

    if (result == VK_ERROR_OUT_OF_DATE_KHR || result == VK_SUBOPTIMAL_KHR || glfwWindowShouldClose(app->window)) {
        app_recreate_swapchain(app);
    } else if (result != VK_SUCCESS) {
        fprintf(stderr, "Failed to present swap chain image!\n");
        return;
    }

    app->currentFrame = (app->currentFrame + 1) % APP_MAX_FRAMES_IN_FLIGHT;
}

void app_recreate_swapchain(App *app) {
    int width = 0, height = 0;
    glfwGetFramebufferSize(app->window, &width, &height);
    while (width == 0 || height == 0) {
        glfwGetFramebufferSize(app->window, &width, &height);
        glfwWaitEvents();
    }

    vkDeviceWaitIdle(app->device);

    app_destroy_swapchain(app);
    app_destroy_framebuffers(app);

    app_create_swapchain(app);
    app_create_framebuffers(app);
}

void app_destroy_vertex_buffer(App *app) {
    vkDestroyBuffer(app->device, app->vertexBuffer, NULL);
    vkFreeMemory(app->device, app->vertexBufferMemory, NULL);
}