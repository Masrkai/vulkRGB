#include "vulkRGB.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <math.h>

static VkSurfaceFormatKHR choose_swap_surface_format(const VkSurfaceFormatKHR* availableFormats, uint32_t availableFormatCount) {
    for (uint32_t i = 0; i < availableFormatCount; i++) {
        if (availableFormats[i].format == VK_FORMAT_B8G8R8A8_SRGB && 
            availableFormats[i].colorSpace == VK_COLOR_SPACE_SRGB_NONLINEAR_KHR) {
            return availableFormats[i];
        }
    }

    return availableFormats[0];
}

static VkPresentModeKHR choose_swap_present_mode(const VkPresentModeKHR* availablePresentModes, uint32_t availablePresentModeCount) {
    for (uint32_t i = 0; i < availablePresentModeCount; i++) {
        if (availablePresentModes[i] == VK_PRESENT_MODE_MAILBOX_KHR) {
            return availablePresentModes[i];
        }
    }

    return VK_PRESENT_MODE_FIFO_KHR;
}

static VkExtent2D choose_swap_extent(const VkSurfaceCapabilitiesKHR* capabilities, int width, int height) {
    if (capabilities->currentExtent.width != UINT32_MAX) {
        return capabilities->currentExtent;
    } else {
        VkExtent2D actualExtent = {
            .width = width,
            .height = height
        };

        actualExtent.width = fmax(capabilities->minImageExtent.width, 
                                  fmin(capabilities->maxImageExtent.width, actualExtent.width));
        actualExtent.height = fmax(capabilities->minImageExtent.height, 
                                   fmin(capabilities->maxImageExtent.height, actualExtent.height));

        return actualExtent;
    }
}

bool app_create_swapchain(App *app) {
    // Query swap chain support
    uint32_t formatCount;
    vkGetPhysicalDeviceSurfaceFormatsKHR(app->physicalDevice, app->surface, &formatCount, NULL);
    VkSurfaceFormatKHR* formats = malloc(sizeof(VkSurfaceFormatKHR) * formatCount);
    vkGetPhysicalDeviceSurfaceFormatsKHR(app->physicalDevice, app->surface, &formatCount, formats);

    uint32_t presentModeCount;
    vkGetPhysicalDeviceSurfacePresentModesKHR(app->physicalDevice, app->surface, &presentModeCount, NULL);
    VkPresentModeKHR* presentModes = malloc(sizeof(VkPresentModeKHR) * presentModeCount);
    vkGetPhysicalDeviceSurfacePresentModesKHR(app->physicalDevice, app->surface, &presentModeCount, presentModes);

    VkSurfaceCapabilitiesKHR capabilities;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(app->physicalDevice, app->surface, &capabilities);

    // Choose swap surface format
    VkSurfaceFormatKHR surfaceFormat = choose_swap_surface_format(formats, formatCount);
    app->swapchainImageFormat = surfaceFormat.format;

    // Choose present mode
    VkPresentModeKHR presentMode = choose_swap_present_mode(presentModes, presentModeCount);

    // Choose extent
    int width, height;
    glfwGetFramebufferSize(app->window, &width, &height);
    VkExtent2D extent = choose_swap_extent(&capabilities, width, height);
    app->swapchainExtent = extent;

    // Determine image count
    uint32_t imageCount = capabilities.minImageCount + 1;
    if (capabilities.maxImageCount > 0 && imageCount > capabilities.maxImageCount) {
        imageCount = capabilities.maxImageCount;
    }

    app->swapchainImageCount = imageCount;

    // Create swap chain
    VkSwapchainCreateInfoKHR createInfo = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = app->surface,
        .minImageCount = imageCount,
        .imageFormat = app->swapchainImageFormat,
        .imageColorSpace = surfaceFormat.colorSpace,
        .imageExtent = extent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT,
    };

    // Queue family indices
    uint32_t queueFamilyIndices[] = {app->graphicsQueueFamilyIndex, app->presentQueueFamilyIndex};
    if (app->graphicsQueueFamilyIndex != app->presentQueueFamilyIndex) {
        createInfo.imageSharingMode = VK_SHARING_MODE_CONCURRENT;
        createInfo.queueFamilyIndexCount = 2;
        createInfo.pQueueFamilyIndices = queueFamilyIndices;
    } else {
        createInfo.imageSharingMode = VK_SHARING_MODE_EXCLUSIVE;
    }

    createInfo.preTransform = capabilities.currentTransform;
    createInfo.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
    createInfo.presentMode = presentMode;
    createInfo.clipped = VK_TRUE;
    createInfo.oldSwapchain = VK_NULL_HANDLE;

    if (vkCreateSwapchainKHR(app->device, &createInfo, NULL, &app->swapchain) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create swap chain!\n");
        free(formats);
        free(presentModes);
        return false;
    }

    // Get swap chain images
    vkGetSwapchainImagesKHR(app->device, app->swapchain, &app->swapchainImageCount, NULL);
    app->swapchainImages = malloc(sizeof(VkImage) * app->swapchainImageCount);
    vkGetSwapchainImagesKHR(app->device, app->swapchain, &app->swapchainImageCount, app->swapchainImages);

    // Create image views
    app->swapchainImageViews = malloc(sizeof(VkImageView) * app->swapchainImageCount);
    for (uint32_t i = 0; i < app->swapchainImageCount; i++) {
        VkImageViewCreateInfo viewInfo = {
            .sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO,
            .image = app->swapchainImages[i],
            .viewType = VK_IMAGE_VIEW_TYPE_2D,
            .format = app->swapchainImageFormat,
            .components = {
                .r = VK_COMPONENT_SWIZZLE_IDENTITY,
                .g = VK_COMPONENT_SWIZZLE_IDENTITY,
                .b = VK_COMPONENT_SWIZZLE_IDENTITY,
                .a = VK_COMPONENT_SWIZZLE_IDENTITY,
            },
            .subresourceRange = {
                .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
                .baseMipLevel = 0,
                .levelCount = 1,
                .baseArrayLayer = 0,
                .layerCount = 1,
            },
        };

        if (vkCreateImageView(app->device, &viewInfo, NULL, &app->swapchainImageViews[i]) != VK_SUCCESS) {
            fprintf(stderr, "Failed to create image views!\n");
            free(formats);
            free(presentModes);
            return false;
        }
    }

    free(formats);
    free(presentModes);
    return true;
}

void app_destroy_swapchain(App *app) {
    for (uint32_t i = 0; i < app->swapchainImageCount; i++) {
        vkDestroyImageView(app->device, app->swapchainImageViews[i], NULL);
    }
    free(app->swapchainImageViews);
    free(app->swapchainImages);

    vkDestroySwapchainKHR(app->device, app->swapchain, NULL);
}