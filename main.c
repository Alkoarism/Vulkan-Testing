// SKIPPED: 
// --> Validation layers (Message Callback chapter)

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vulkan/vulkan.h>
#include <GLFW/glfw3.h>

#define MAX_GPU_INFODATA_SIZE 1024

#define WINDOW_HEIGHT   600
#define WINDOW_WIDTH    800

char varWINDOW_NAME[] = "Vulkan - 1000 line triangle";
char varAPP_NAME[] = "Hello Triangle";

// GLFW
void error_callback(int error, const char* description);

// VULKAN
#define EXTENSION_NAMES 1

// -> VK INITIALIZATION
VkResult createInstance(const VkApplicationInfo* applicationInfo, VkInstance* instance);
VkResult pickPhysicalDevice(
    const uint32_t apiVersion, const VkInstance instance, const VkSurfaceKHR surface,           // Needed for execution
    const uint32_t rQueueFlags, const char* const* rExtensionNames, uint8_t rExtensionNamesCnt, // Required by the application for execution
    VkPhysicalDevice* pDevice, uint32_t* pDeviceQueueFamily);                                   // Returned to the calling application

// -> VK DEVICE CHECKS
uint8_t checkDeviceVersion(VkPhysicalDevice physicalDevice, uint32_t rVersion);
uint8_t checkDeviceQueueFamily(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, uint32_t rQueueFlags, uint32_t* foundQueueFamily);
uint8_t checkDeviceExtensions(VkPhysicalDevice physicalDevice, const char* const* rExtensionNames, uint8_t extensionArraySize);

int main (void){
    // ------------------------------------------ GLFW STUFF ------------------------------------------
    // -------------------- Initialization window --------------------
    glfwSetErrorCallback(error_callback);
    
    if (!glfwInit()){
        // Initialization failed
        fprintf(stderr, "ERROR::GLFW::glfwInit(GLFW initialization failed!)\n");
        return 1;
    }

    glfwInitVulkanLoader(vkGetInstanceProcAddr);
    if (!glfwVulkanSupported()){
        fprintf(stderr, "ERROR::GLFW::glfwVulkanSupported(The GPU does not support vulkan...)\n");
        return 1;
    }
    
    // Enable API without OpenGL context so Vulkan (or this program) can do it by itself
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

    // Disable resize function (for now)
    glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, varWINDOW_NAME, NULL, NULL);
    if (!window){
        // Window or OpenGL / Vulkan context creation failed
        fprintf(stderr, "ERROR::GLFW::GLFWwindow(Window creation failed!)\n");
        return 1;
    }

    // ------------------------------------------ VULKAN STUFF ------------------------------------------
    // -------------------- Versao Vk --------------------
    uint32_t vkRequiredVersion = VK_MAKE_API_VERSION(0, 1, 3, 0);
    printf("Required version: %u.%u.%u\n",
        VK_API_VERSION_MAJOR(vkRequiredVersion),
        VK_API_VERSION_MINOR(vkRequiredVersion),
        VK_API_VERSION_PATCH(vkRequiredVersion)
    );
    
    printf("Header version: %u.%u.%u\n",
        VK_API_VERSION_MAJOR(VK_HEADER_VERSION_COMPLETE),
        VK_API_VERSION_MINOR(VK_HEADER_VERSION_COMPLETE),
        VK_API_VERSION_PATCH(VK_HEADER_VERSION_COMPLETE)
    );

    uint32_t vkLoaderVersion = 0;
    VkResult error = vkEnumerateInstanceVersion(&vkLoaderVersion);
    if (error != VK_SUCCESS) {
        fprintf(stderr, "vkEnumerateInstanceVersion failed: %d\n", error);
        return 1;
    }

    printf("Loader version: %u.%u.%u\n",
        VK_API_VERSION_MAJOR(vkLoaderVersion),
        VK_API_VERSION_MINOR(vkLoaderVersion),
        VK_API_VERSION_PATCH(vkLoaderVersion)
    );

    // -------------------- API Instance Creation and Extension Search --------------------
    VkApplicationInfo appInfo = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = varAPP_NAME,
        .applicationVersion = VK_MAKE_VERSION(0, 0, 1),
        .pEngineName = "No Engine",
        .engineVersion = VK_MAKE_VERSION(0, 0, 1),
        .apiVersion = VK_API_VERSION_1_3
    };

    VkInstance appInstance = VK_NULL_HANDLE;
    error = createInstance(&appInfo, &appInstance);
    if (error != VK_SUCCESS){
        fprintf(stderr, "WARNING::VULKAN::createInstance(Error code: %d)\n", error);
        return 1;
    }

    // -------------------- Surface Creation (Device to Window Communication) --------------------
    VkSurfaceKHR appSurface = VK_NULL_HANDLE;
    error = glfwCreateWindowSurface(appInstance, window, NULL, &appSurface);
    if (error != VK_SUCCESS){
        fprintf(stderr, "ERROR::GLFW::glfwCreateWindowSurface(Window surface creation failed with error: %d)\n", error);
        return 1;
    }

    // -------------------- Device Search and Initialization --------------------
    VkPhysicalDevice selectedGPU = VK_NULL_HANDLE;
    uint32_t selectedQueueFamily = 0, rQueueFlags = 0;
    rQueueFlags |= VK_QUEUE_GRAPHICS_BIT;
    
    const char* rExtensionNames[EXTENSION_NAMES];
    rExtensionNames[0] = VK_KHR_SWAPCHAIN_EXTENSION_NAME;

    error = pickPhysicalDevice(
        appInfo.apiVersion, appInstance, appSurface,
        rQueueFlags, rExtensionNames, EXTENSION_NAMES,
        &selectedGPU, &selectedQueueFamily);
        
    if (error != VK_SUCCESS){
        fprintf(stderr, "ERROR::VULKAN(Could not find compatible GPU. Got error code: %d)\n", error);
        return 1;
    }

    // -------------------- Logical Device Creation --------------------
    // -> Device Queue Setup
    const float appQueuePriority = 0.5f;
    
    VkDeviceQueueCreateInfo appDeviceQueueCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueCount = 1,
        .queueFamilyIndex = selectedQueueFamily,
        .pQueuePriorities = &appQueuePriority
    };

    // -> Device Features and extension Setup
    VkPhysicalDeviceFeatures2 appPhysicalDevicesFeatures2 = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2
    };
    VkPhysicalDeviceVulkan11Features appPhysicalDeviceVulkan11Features = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES,
        .pNext = &appPhysicalDevicesFeatures2,
        .shaderDrawParameters = VK_TRUE
    };
    VkPhysicalDeviceVulkan13Features appPhysicalDeviceVulkan13Features = {
        .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES,
        .pNext = &appPhysicalDeviceVulkan11Features,
        .dynamicRendering = VK_TRUE
    };
    // Already Core feature from 1.3 onwards, not needed
    // VkPhysicalDeviceExtendedDynamicStateFeaturesEXT appPhysicalDeviceExtendedDynamicStateFeaturesEXT = {
    //     .sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_FEATURES_EXT,
    //     .pNext = &appPhysicalDeviceVulkan13Features,
    //     .extendedDynamicState = VK_TRUE
    // };
    
    VkDeviceCreateInfo appDeviceCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .pNext = &appPhysicalDeviceVulkan13Features,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &appDeviceQueueCreateInfo,
        .enabledExtensionCount = EXTENSION_NAMES,
        .ppEnabledExtensionNames = rExtensionNames
    };

    VkDevice appDevice = VK_NULL_HANDLE;
    error = vkCreateDevice(selectedGPU, &appDeviceCreateInfo, NULL, &appDevice);
    if (error != VK_SUCCESS ){
        fprintf(stderr, "ERROR::VULKAN::vkCreateDevice(Failed to create device with error: %d)\n", error);
        return 1;
    }

    VkQueue appQueue = VK_NULL_HANDLE;
    vkGetDeviceQueue(appDevice, selectedQueueFamily, 0, &appQueue);

    // ------------------------------------------ APPLICATION STUFF ------------------------------------------
    while (!glfwWindowShouldClose(window)){
        glfwPollEvents();
    }

    // ------------------------------------------ CLEANUP ------------------------------------------
    // -> Freeing Vulkan resources
    vkDestroyDevice(appDevice, NULL);
    vkDestroySurfaceKHR(appInstance , appSurface, NULL);
    vkDestroyInstance(appInstance, NULL);

    // -> Freeing GLFW resources
    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}

// ------------------------------------------ CALLBACKS ------------------------------------------
void error_callback(int error, const char* description){
    fprintf(stderr, "Error: %s\n - %d", description, error);
}

// ------------------------------------------ VK INITIALIZATION ------------------------------------------
VkResult createInstance(const VkApplicationInfo* applicationInfo, VkInstance* instance){
    VkResult error = VK_RESULT_MAX_ENUM;

    // Get required instance extensions from GLFW
    uint32_t glfwExtensionCount = 0;
    const char **glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);
    if (glfwExtensions == NULL){
        fprintf(stderr, "ERROR::GLFW::glfwGetRequiredInstanceExtensions(Vulkan not supported)\n");
        return VK_ERROR_INITIALIZATION_FAILED;
    }

    uint32_t appExtensionCount = 0;
    error = vkEnumerateInstanceExtensionProperties(NULL, &appExtensionCount, NULL);
    if (error != VK_SUCCESS){
        fprintf(stderr, "ERROR::VULKAN::vkEnumerateInstanceExtensionProperties(Instance extension search failed with error code: %d)\n", error);
        return error;
    }

    VkExtensionProperties *appExtensionProperties = malloc(appExtensionCount * sizeof(*appExtensionProperties));
    if (appExtensionProperties == NULL){
        fprintf(stderr, "ERROR::MEMORY::malloc(Could not allocate memory to \'appExtensionProperties\' variable)\n");
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    }

    error = vkEnumerateInstanceExtensionProperties(NULL, &appExtensionCount, appExtensionProperties);
    if (error != VK_SUCCESS && error != VK_INCOMPLETE){
        fprintf(stderr, "ERROR::VULKAN::vkEnumerateInstanceExtensionProperties(Data acquisition failed with error code: %d)\n", error);
        free(appExtensionProperties);
        return error;
    }

    // Check that EVERY vulkan required extension is available in glfw
    uint8_t allExtensionsSupported = 1;
    for (uint32_t i = 0; i < glfwExtensionCount; i++){
        uint8_t found = 0;
        for (uint32_t j = 0; j < appExtensionCount; j++){
            if (strcmp(glfwExtensions[i], appExtensionProperties[j].extensionName) == 0){
                found = 1;
                break;
            }
        }

        if (!found){
            fprintf(stderr, "ERROR::VULKAN(Missing extension: %s)\n", glfwExtensions[i]);
            allExtensionsSupported = 0;
        }
    }

    free(appExtensionProperties);
    if (!allExtensionsSupported){
        return VK_ERROR_EXTENSION_NOT_PRESENT;
    }

    // In case of eErrorIncompatibleDriver when on a macOS - Use a flag bit explained in the tutorial to add the extension
    VkInstanceCreateInfo appCreateInfo = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = applicationInfo,
        .enabledExtensionCount = glfwExtensionCount,
        .ppEnabledExtensionNames = glfwExtensions,
    };
    
    error = vkCreateInstance(&appCreateInfo, NULL, instance);
    if (error != VK_SUCCESS){
        fprintf(stderr, "ERROR::VULKAN::vkCreateInstance(Error code: %d)\n", error);
        return error;
    }

    printf("Created App Instance with version %u.%u.%u\n",
        VK_API_VERSION_MAJOR(applicationInfo->apiVersion),
        VK_API_VERSION_MINOR(applicationInfo->apiVersion),
        VK_API_VERSION_PATCH(applicationInfo->apiVersion)
    );

    return VK_SUCCESS;
}

VkResult pickPhysicalDevice(
    const uint32_t apiVersion, const VkInstance instance, const VkSurfaceKHR surface,
    const uint32_t rQueueFlags, const char* const* rExtensionNames, uint8_t rExtensionNamesCnt,
    VkPhysicalDevice* pDevice, uint32_t* pDeviceQueueFamily)
{
    VkResult error = VK_RESULT_MAX_ENUM;

    uint32_t appPhysicalDevicesCount = 0;
    error = vkEnumeratePhysicalDevices(instance, &appPhysicalDevicesCount, NULL);
    if (error != VK_SUCCESS){
        fprintf(stderr, "ERROR::VULKAN::vkEnumeratePhysicalDevices(Physical device search failed with error code: %d)\n", error);
        return error;
    } else if (appPhysicalDevicesCount == 0) {
        fprintf(stderr, "ERROR::VULKAN::Physical_Device_Count(No GPU with vulkan support found!)\n");
        return VK_ERROR_INCOMPATIBLE_DRIVER;
    }

    VkPhysicalDevice *appPhysicalDevices = malloc(appPhysicalDevicesCount * sizeof(*appPhysicalDevices));
    if (appPhysicalDevices == NULL){
        fprintf(stderr, "ERROR::MEMORY::malloc(Could not allocate memory to \'appPhysicalDevice\' variable)\n");
        return VK_ERROR_OUT_OF_HOST_MEMORY;
    }

    error = vkEnumeratePhysicalDevices(instance, &appPhysicalDevicesCount, appPhysicalDevices);
    if (error != VK_SUCCESS && error != VK_INCOMPLETE){
        fprintf(stderr, "ERROR::VULKAN::vkEnumeratePhysicalDevices(Data acquisition failed with error code: %d)\n", error);
        free(appPhysicalDevices);
        return error;
    }

    uint32_t selectedWeightGPU = 0;

    for (uint32_t i = 0; i < appPhysicalDevicesCount; i++){
        printf("Checking device compatibility:\n");

        uint32_t  currentWeightGPU = 0, currentQueueFamily = 0;
        
        if (!checkDeviceVersion(appPhysicalDevices[i], apiVersion)){
            printf("\tWARNING::VULKAN(Incompatible device version!)\n");
            continue;
        }
        
        if (!checkDeviceQueueFamily(appPhysicalDevices[i], surface, rQueueFlags, &currentQueueFamily)){
            printf("\tWARNING::VULKAN(Incompatible device queueFamily!)\n");
            continue;
        }
        
        if (!checkDeviceExtensions(appPhysicalDevices[i], rExtensionNames, rExtensionNamesCnt)){
            printf("\tWARNING::VULKAN(Incompatible device device extensions!)\n");
            continue;
        }
        
        VkPhysicalDeviceProperties appPhysicalDeviceProperties;
        vkGetPhysicalDeviceProperties(appPhysicalDevices[i], &appPhysicalDeviceProperties);
        switch (appPhysicalDeviceProperties.deviceType){
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU:
            currentWeightGPU += 3;
            break;
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU:
            currentWeightGPU += 2;
            break;
        default:
            currentWeightGPU += 1;
            break;
        }

        if (currentWeightGPU > selectedWeightGPU){
            selectedWeightGPU = currentWeightGPU;
            *pDeviceQueueFamily = currentQueueFamily;
            *pDevice = appPhysicalDevices[i];

            // Simple Debug print to know which device was selected last
            printf("-- SELECTED NEW DEVICE : %s --\n", appPhysicalDeviceProperties.deviceName);
        }
    }

    free(appPhysicalDevices);
    if (pDevice == VK_NULL_HANDLE){
        return VK_ERROR_UNKNOWN;
    }

    return VK_SUCCESS;
}

// ------------------------------------------ VK DEVICE CHECKS ------------------------------------------

uint8_t checkDeviceVersion(VkPhysicalDevice physicalDevice, uint32_t rVersion){
    // Check API Version
    VkPhysicalDeviceProperties appPhysicalDeviceProperties;
    vkGetPhysicalDeviceProperties(physicalDevice, &appPhysicalDeviceProperties);
    
    printf("\tName: %s\n\tInternal VK version: %u.%u.%u\n",
        appPhysicalDeviceProperties.deviceName,
        VK_API_VERSION_MAJOR(appPhysicalDeviceProperties.apiVersion),
        VK_API_VERSION_MINOR(appPhysicalDeviceProperties.apiVersion),
        VK_API_VERSION_PATCH(appPhysicalDeviceProperties.apiVersion)
    );
    
    if (VK_API_VERSION_MAJOR(appPhysicalDeviceProperties.apiVersion) > VK_API_VERSION_MAJOR(rVersion) &&
        VK_API_VERSION_MINOR(appPhysicalDeviceProperties.apiVersion) > VK_API_VERSION_MINOR(rVersion) &&
        VK_API_VERSION_PATCH(appPhysicalDeviceProperties.apiVersion) > VK_API_VERSION_PATCH(rVersion))
    {
        return 0;
    }

    return 1;
}

uint8_t checkDeviceQueueFamily(VkPhysicalDevice physicalDevice, VkSurfaceKHR surface, uint32_t rQueueFlags, uint32_t* foundQueueFamily){
    uint32_t appQueueFamilyPropertiesCount = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &appQueueFamilyPropertiesCount, NULL);
    if (appQueueFamilyPropertiesCount == 0) {
        return 0;
    }

    // Check GPU Queue support (what the device is capable of)
    VkQueueFamilyProperties *appQueueFamilyProperties = NULL;
    appQueueFamilyProperties = malloc(appQueueFamilyPropertiesCount * sizeof(*appQueueFamilyProperties));
    if (appQueueFamilyProperties == NULL){
        fprintf(stderr, "ERROR::MEMORY::malloc(Could not allocate memory to \'appQueueFamilyProperties\' variable)\n");
        return 0;
    }

    // Select appropriate queue family for vkDevice creation
    uint32_t queueFamilyNumber = 0;
    uint8_t foundAppropriateQueueFamily = 0;
    
    // It might be the case that a GPU does support a graphics and a presentation (window rendering) on different queue families
    // Thus, it might be the case that a loop over all queue families might be needed to get both values with very scant physical devices
    vkGetPhysicalDeviceQueueFamilyProperties(physicalDevice, &appQueueFamilyPropertiesCount, appQueueFamilyProperties);
    for (uint32_t j = 0; j < appQueueFamilyPropertiesCount; j++){
        printf("\tDevice Flags (HEX): 0x%08X\n", appQueueFamilyProperties[j].queueFlags);
    
        if (!foundAppropriateQueueFamily){
            // If there is support for graphics, then searches for surface support
            if ((appQueueFamilyProperties[j].queueFlags & rQueueFlags) == rQueueFlags){
                VkBool32 familySupportsSurface = VK_FALSE;
                VkResult error = vkGetPhysicalDeviceSurfaceSupportKHR(physicalDevice, j, surface, &familySupportsSurface);
                if (error != VK_SUCCESS){
                    fprintf(stderr, "ERROR::VULKAN::vkGetPhysicalDeviceSurfaceSupportKHR(Failed to check for surface support on device with error: %d)\n", error);
                    free(appQueueFamilyProperties);
                    return 0;
                }
                
                if (familySupportsSurface){
                    queueFamilyNumber = j;
                    foundAppropriateQueueFamily = 1;
                }
            }
        }
    }

    free(appQueueFamilyProperties);
    if (!foundAppropriateQueueFamily){
        return 0;
    }

    *foundQueueFamily = queueFamilyNumber;
    return 1;
}

uint8_t checkDeviceExtensions(VkPhysicalDevice physicalDevice, const char* const* rExtensionNames, uint8_t extensionArraySize){  
    // Checking if device supports the appropriate extensions
    VkResult result = VK_RESULT_MAX_ENUM;
    uint32_t appExtensionPropertiesCount = 0;
    result = vkEnumerateDeviceExtensionProperties(physicalDevice, NULL, &appExtensionPropertiesCount, NULL);
    if (result != VK_SUCCESS){
        fprintf(stderr, "WARNING::VULKAN::vkEnumerateDeviceExtensionProperties(Could not find extensions supported by device: %d)\n", result);
        return 0;
    }

    VkExtensionProperties *appExtensionProperties = malloc(appExtensionPropertiesCount * sizeof(*appExtensionProperties));
    if (appExtensionProperties == NULL){
        fprintf(stderr, "ERROR::MEMORY::malloc(Could not allocate memory to \'appExtensionProperties\' variable)\n");
        return 0;
    }

    result = vkEnumerateDeviceExtensionProperties(physicalDevice, NULL, &appExtensionPropertiesCount, appExtensionProperties);
    if (result != VK_SUCCESS && result != VK_INCOMPLETE){
        fprintf(stderr, "ERROR::VULKAN::vkEnumerateDeviceExtensionProperties(Data acquisition failed with error code: %d)\n", result);
        free(appExtensionProperties);
        return 0;
    }

    uint8_t allExtensionsSupported = 0;
    for (uint8_t i = 0; i < extensionArraySize; i++){
        if (rExtensionNames[i][0] == '\0')
            break;
        printf("\tRequired Device Extensions: %s", rExtensionNames[i]);
    }

    for (uint32_t i = 0; i < appExtensionPropertiesCount; i++){
        if (strcmp(rExtensionNames[0], appExtensionProperties[i].extensionName) == 0){
            printf(" - found!\n");
            allExtensionsSupported = 1;
            break;
        }
    }

    free(appExtensionProperties);
    if (!allExtensionsSupported){
        printf(" - not found!\n");
        return 0;
    }
    
    return 1;
}
