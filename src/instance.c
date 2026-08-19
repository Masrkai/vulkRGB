#include "vulkRGB.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <GLFW/glfw3.h>

#if defined(__linux__)
    #define VK_USE_PLATFORM_XLIB_KHR
    #define VK_USE_PLATFORM_XCB_KHR
#elif defined(_WIN32)
    #define VK_USE_PLATFORM_WIN32_KHR
#endif

const char *VALIDATION_LAYERS[] = {
    "VK_LAYER_KHRONOS_validation"
};

const uint32_t VALIDATION_LAYER_COUNT = 1;

static VKAPI_ATTR VkBool32 VKAPI_CALL debugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT messageSeverity,
    VkDebugUtilsMessageTypeFlagsEXT messageType,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void* pUserData) {

    (void)messageSeverity;
    (void)messageType;
    (void)pUserData;

    fprintf(stderr, "Validation layer: %s\n", pCallbackData->pMessage);
    return VK_FALSE;
}

static bool validation_layer_available(void) {
    uint32_t layerCount;
    vkEnumerateInstanceLayerProperties(&layerCount, NULL);

    VkLayerProperties *availableLayers = malloc(sizeof(VkLayerProperties) * layerCount);
    if (!availableLayers) {
        return false;
    }
    vkEnumerateInstanceLayerProperties(&layerCount, availableLayers);

    bool available = false;
    for (uint32_t i = 0; i < layerCount; i++) {
        if (strcmp(availableLayers[i].layerName, VALIDATION_LAYERS[0]) == 0) {
            available = true;
            break;
        }
    }

    free(availableLayers);
    return available;
}

bool app_create_instance(App *app) {
    uint32_t glfwExtensionCount = 0;
    const char** glfwExtensions;
    
    glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    if (!glfwExtensions) {
        fprintf(stderr, "Failed to get GLFW required instance extensions!\n");
        return false;
    }

    // Application info
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "vulkRGB",
        .applicationVersion = VK_MAKE_VERSION(1, 0, 0),
        .pEngineName = "No Engine",
        .engineVersion = VK_MAKE_VERSION(1, 0, 0),
        .apiVersion = VK_API_VERSION_1_0,
    };

    // Instance extensions
    uint32_t extensionCount = glfwExtensionCount;
    const char** extensions = malloc(sizeof(char*) * (extensionCount + 1));
    if (!extensions) {
        fprintf(stderr, "Failed to allocate memory for extensions!\n");
        return false;
    }
    
    for (uint32_t i = 0; i < glfwExtensionCount; i++) {
        extensions[i] = glfwExtensions[i];
    }
    extensions[extensionCount] = VK_EXT_DEBUG_UTILS_EXTENSION_NAME;
    extensionCount++;

    // Instance create info
    VkInstanceCreateInfo createInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &appInfo,
        .enabledExtensionCount = extensionCount,
        .ppEnabledExtensionNames = extensions,
    };

    // Validation layers
#ifdef NDEBUG
    const bool enableValidationLayers = false;
#else
    const bool enableValidationLayers = validation_layer_available();
#endif

    if (enableValidationLayers) {
        createInfo.enabledLayerCount = VALIDATION_LAYER_COUNT;
        createInfo.ppEnabledLayerNames = VALIDATION_LAYERS;
        createInfo.pNext = NULL;
    } else {
        createInfo.enabledLayerCount = 0;
        createInfo.pNext = NULL;
    }

    // Create instance
    VkResult result = vkCreateInstance(&createInfo, NULL, &app->instance);
    if (result != VK_SUCCESS) {
        fprintf(stderr, "Failed to create instance! Error code: %d\n", result);
        free(extensions);
        return false;
    }

    // Setup debug messenger if validation layers enabled
    if (enableValidationLayers) {
        PFN_vkCreateDebugUtilsMessengerEXT func = (PFN_vkCreateDebugUtilsMessengerEXT)
            vkGetInstanceProcAddr(app->instance, "vkCreateDebugUtilsMessengerEXT");
        if (func != NULL) {
            VkDebugUtilsMessengerCreateInfoEXT debugCreateInfo = {
                .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT,
                .messageSeverity = VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
                                 VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT,
                .messageType = VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
                             VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT,
                .pfnUserCallback = debugCallback,
            };
            
            // We don't actually store the messenger for simplicity
            VkDebugUtilsMessengerEXT debugMessenger;
            func(app->instance, &debugCreateInfo, NULL, &debugMessenger);
        }
    }

    free(extensions);
    return true;
}

void app_destroy_instance(App *app) {
    vkDestroyInstance(app->instance, NULL);
}

bool app_create_window_surface(App *app, const char *title, int width, int height) {
    if (!glfwInit()) {
        fprintf(stderr, "Failed to initialize GLFW!\n");
        return false;
    }

    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);

    app->window = glfwCreateWindow(width, height, title, NULL, NULL);
    if (!app->window) {
        fprintf(stderr, "Failed to create GLFW window!\n");
        glfwTerminate();
        return false;
    }

    if (glfwCreateWindowSurface(app->instance, app->window, NULL, &app->surface) != VK_SUCCESS) {
        fprintf(stderr, "Failed to create window surface!\n");
        glfwDestroyWindow(app->window);
        glfwTerminate();
        return false;
    }

    return true;
}

void app_destroy_window_surface(App *app) {
    vkDestroySurfaceKHR(app->instance, app->surface, NULL);
    glfwDestroyWindow(app->window);
    glfwTerminate();
}