#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"  //  библиотека для загрузки изображений

#include "application.hpp"
//заменить сплошной цвет (альбедо) из прошлой лабы на картинку, загруженную с диска. 
//А также по требованию задания перевели вершинные и индексные буферы из оперативной памяти (RAM) в видеопамять (VRAM).
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <functional> 
#include <iostream>
#include <vector>

#include <imgui.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace application {
namespace {

// ============================================================================
// БЛОК 1: ГЕОМЕТРИЯ (Добавлены UV-координаты)
// ============================================================================
struct Vertex {
    float position[3];
    float normal[3];
    float uv[2];       // Текстурные координаты (u, v)
};

constexpr float W = 1.6f, H = 1.0f, D = 0.7f;

constexpr uint32_t CUBE_INDEX_COUNT = 36;
constexpr uint32_t FLOOR_FIRST_INDEX = 36;
constexpr uint32_t FLOOR_INDEX_COUNT = 6;
constexpr uint32_t FLOOR_VERTEX_BASE = 24;

constexpr float FLOOR_HALF_SIZE = 6.0f;

std::vector<Vertex> generateVertices() {
    std::vector<Vertex> v;
    const float hw = W * 0.5f, hh = H * 0.5f, hd = D * 0.5f;
    constexpr float FLOOR_Y = -H * 0.5f - 0.01f;    

    // Лямбда для добавления вершины (добавлен аргумент u, vv)
    auto add = [&](float x, float y, float z, float nx, float ny, float nz, float u, float vv) {
        v.push_back({{x, y, z}, {nx, ny, nz}, {u, vv}});
    };

    // Для каждой грани задаем UV-координаты (0,0 - левый верх, 1,1 - правый низ)
    // +Z
    add(-hw, -hh,  hd, 0, 0, 1, 0.0f, 1.0f);
    add( hw, -hh,  hd, 0, 0, 1, 1.0f, 1.0f);
    add( hw,  hh,  hd, 0, 0, 1, 1.0f, 0.0f);
    add(-hw,  hh,  hd, 0, 0, 1, 0.0f, 0.0f);
    // -Z
    add( hw, -hh, -hd, 0, 0, -1, 0.0f, 1.0f);
    add(-hw, -hh, -hd, 0, 0, -1, 1.0f, 1.0f);
    add(-hw,  hh, -hd, 0, 0, -1, 1.0f, 0.0f);
    add( hw,  hh, -hd, 0, 0, -1, 0.0f, 0.0f);
    // +X
    add( hw, -hh,  hd, 1, 0, 0, 0.0f, 1.0f);
    add( hw, -hh, -hd, 1, 0, 0, 1.0f, 1.0f);
    add( hw,  hh, -hd, 1, 0, 0, 1.0f, 0.0f);
    add( hw,  hh,  hd, 1, 0, 0, 0.0f, 0.0f);
    // -X
    add(-hw, -hh, -hd, -1, 0, 0, 0.0f, 1.0f);
    add(-hw, -hh,  hd, -1, 0, 0, 1.0f, 1.0f);
    add(-hw,  hh,  hd, -1, 0, 0, 1.0f, 0.0f);
    add(-hw,  hh, -hd, -1, 0, 0, 0.0f, 0.0f);
    // +Y
    add(-hw,  hh,  hd, 0, 1, 0, 0.0f, 1.0f);
    add( hw,  hh,  hd, 0, 1, 0, 1.0f, 1.0f);
    add( hw,  hh, -hd, 0, 1, 0, 1.0f, 0.0f);
    add(-hw,  hh, -hd, 0, 1, 0, 0.0f, 0.0f);
    // -Y
    add(-hw, -hh, -hd, 0, -1, 0, 0.0f, 1.0f);
    add( hw, -hh, -hd, 0, -1, 0, 1.0f, 1.0f);
    add( hw, -hh,  hd, 0, -1, 0, 1.0f, 0.0f);
    add(-hw, -hh,  hd, 0, -1, 0, 0.0f, 0.0f);
    
    // FLOOR: четыре вершины большой горизонтальной плоскости

    add(-FLOOR_HALF_SIZE, FLOOR_Y, -FLOOR_HALF_SIZE,
        0, 1, 0, 0.5f, 0.5f);

    add(-FLOOR_HALF_SIZE, FLOOR_Y, FLOOR_HALF_SIZE,
        0, 1, 0, 0.5f, 0.5f);

    add(FLOOR_HALF_SIZE, FLOOR_Y, FLOOR_HALF_SIZE,
        0, 1, 0, 0.5f, 0.5f);

    add(FLOOR_HALF_SIZE, FLOOR_Y, -FLOOR_HALF_SIZE,
        0, 1, 0, 0.5f, 0.5f);

    return v;
}

std::vector<uint32_t> generateIndices() {
    std::vector<uint32_t> idx;
    for (uint32_t face = 0; face < 6; ++face) {
        uint32_t b = face * 4;
        idx.push_back(b + 0); idx.push_back(b + 1); idx.push_back(b + 2);
        idx.push_back(b + 0); idx.push_back(b + 2); idx.push_back(b + 3);
    }
        // Два треугольника пола
    idx.push_back(FLOOR_VERTEX_BASE + 0);
    idx.push_back(FLOOR_VERTEX_BASE + 1);
    idx.push_back(FLOOR_VERTEX_BASE + 2);

    idx.push_back(FLOOR_VERTEX_BASE + 0);
    idx.push_back(FLOOR_VERTEX_BASE + 2);
    idx.push_back(FLOOR_VERTEX_BASE + 3);
    return idx;
}

std::vector<Vertex> vertices = generateVertices();
std::vector<uint32_t> indices = generateIndices();

// ============================================================================
// БЛОК 2: СОСТОЯНИЕ UI (Убрали ui_albedo, так как цвет теперь из текстуры)
// ============================================================================
glm::vec3 ui_position = { 0.0f, 0.0f, 0.0f };
glm::vec3 ui_rotation = { 0.0f, 0.0f, 0.0f };
glm::vec3 ui_scale    = { 1.0f, 1.0f, 1.0f };
int ui_use_perspective = 1;
glm::vec3 ui_camera_position = { 0.0f, 2.0f, 5.0f };
glm::vec3 ui_camera_target   = { 0.0f, 0.0f, 0.0f };
float ui_camera_fov = 45.0f;
glm::vec3 ui_ambient_color = { 0.1f, 0.1f, 0.1f };
glm::vec3 ui_dir_direction = { 3.0f, -1.0f, -1.0f };
glm::vec3 ui_dir_color     = {  1.0f,  1.0f,  1.0f };
float ui_dir_intensity = 1.0f;
float ui_shadow_area = 9.0f;
float ui_depth_bias_constant = 1.25f;
float ui_depth_bias_slope = 1.75f;
glm::vec3 ui_specular_color = { 1.0f, 1.0f, 1.0f };
float ui_shininess = 32.0f;

struct PointLightCPU { glm::vec3 position = {2,2,2}; glm::vec3 color = {1,1,1}; float intensity = 10.0f; float radius = 10.0f; };
struct SpotLightCPU { glm::vec3 position = {0,3,2}; glm::vec3 direction = {0,-1,-1}; glm::vec3 color = {1,1,1}; float intensity = 15.0f; float radius = 15.0f; float inner_deg = 15.0f; float outer_deg = 30.0f; };
std::vector<PointLightCPU> point_lights;
std::vector<SpotLightCPU> spot_lights;

struct alignas(16) SceneUniforms {
    glm::mat4 view_projection;
    glm::mat4 light_view_projection;

    glm::vec4 camera_position;
    glm::vec4 ambient_color;
    glm::vec4 directional_direction;
    glm::vec4 directional_color;
    glm::vec4 counts;
};
struct alignas(16) ModelUniforms {
    glm::mat4 model; glm::vec4 specular_color; // Альбедо убрано (теперь в текстуре)
};
struct alignas(16) PointLightGPU { glm::vec4 position; glm::vec4 color; glm::vec4 params; };
struct alignas(16) SpotLightGPU { glm::vec4 position; glm::vec4 direction; glm::vec4 color; glm::vec4 params; };
constexpr size_t MAX_LIGHTS = 32;

// ============================================================================
// БЛОК 3: VULKAN ОБЪЕКТЫ
// ============================================================================
VkBuffer vk_vertex_buffer = VK_NULL_HANDLE; VmaAllocation vma_vertex_buffer_alloc = VK_NULL_HANDLE;
VkBuffer vk_index_buffer = VK_NULL_HANDLE; VmaAllocation vma_index_buffer_alloc = VK_NULL_HANDLE;
VkBuffer vk_scene_uniform_buffer = VK_NULL_HANDLE; VmaAllocation vma_scene_uniform_alloc = VK_NULL_HANDLE; SceneUniforms* scene_uniform_mapped = nullptr;
VkBuffer vk_model_uniform_buffer = VK_NULL_HANDLE; VmaAllocation vma_model_uniform_alloc = VK_NULL_HANDLE; ModelUniforms* model_uniform_mapped = nullptr;
VkBuffer vk_point_storage_buffer = VK_NULL_HANDLE; VmaAllocation vma_point_storage_alloc = VK_NULL_HANDLE; PointLightGPU* point_storage_mapped = nullptr;
VkBuffer vk_spot_storage_buffer = VK_NULL_HANDLE; VmaAllocation vma_spot_storage_alloc = VK_NULL_HANDLE; SpotLightGPU* spot_storage_mapped = nullptr;

// --- НОВОЕ: Объекты для текстуры ---
VkImage vk_texture_image = VK_NULL_HANDLE; 
VmaAllocation vma_texture_alloc = VK_NULL_HANDLE;
VkImageView vk_texture_view = VK_NULL_HANDLE; 
VkSampler vk_texture_sampler = VK_NULL_HANDLE;


// ============================================================================
// SHADOW MAPPING: Ресурсы карты теней
// ============================================================================

constexpr uint32_t SHADOW_MAP_SIZE = 2048;

// Изображение глубины
VkImage vk_shadow_image = VK_NULL_HANDLE;
VmaAllocation vma_shadow_alloc = VK_NULL_HANDLE;

// Представление изображения
VkImageView vk_shadow_view = VK_NULL_HANDLE;

// Сэмплер со сравнением глубины
VkSampler vk_shadow_sampler = VK_NULL_HANDLE;

// Формат изображения глубины
VkFormat vk_shadow_format = VK_FORMAT_UNDEFINED;
bool shadow_map_initialized = false;

VkDescriptorSetLayout vk_scene_set_layout = VK_NULL_HANDLE;
VkDescriptorSetLayout vk_model_set_layout = VK_NULL_HANDLE;
VkDescriptorPool vk_descriptor_pool = VK_NULL_HANDLE;
VkDescriptorSet vk_scene_descriptor = VK_NULL_HANDLE;
VkDescriptorSet vk_model_descriptor = VK_NULL_HANDLE;
VkPipelineLayout vk_pipeline_layout = VK_NULL_HANDLE;
VkPipeline vk_pipeline = VK_NULL_HANDLE;
VkPipeline vk_shadow_pipeline = VK_NULL_HANDLE;

VkShaderModule loadShaderModule(const char* path) {
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) return VK_NULL_HANDLE;
    const size_t size = static_cast<size_t>(file.tellg());
    std::vector<char> buf(size); file.seekg(0); file.read(buf.data(), size); file.close();
    VkShaderModuleCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO; info.codeSize = size; info.pCode = reinterpret_cast<const uint32_t*>(buf.data());
    VkShaderModule m; if (vkCreateShaderModule(graphics::internal::context.device, &info, nullptr, &m) != VK_SUCCESS) return VK_NULL_HANDLE;
    return m;
}

// ============================================================================
// БЛОК 4: ХЕЛПЕР ДЛЯ ОДНОРАЗОВЫХ КОМАНД (Для Staging буферов)
// ============================================================================
void executeOneTimeCommands(std::function<void(VkCommandBuffer)> action) {
    auto& ctx = graphics::internal::context;
    VkCommandPool pool; VkCommandPoolCreateInfo pool_info{}; pool_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO; pool_info.queueFamilyIndex = ctx.graphics_queue_index;
    vkCreateCommandPool(ctx.device, &pool_info, nullptr, &pool);
    VkCommandBuffer cmd; VkCommandBufferAllocateInfo alloc_info{}; alloc_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO; alloc_info.commandPool = pool; alloc_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY; alloc_info.commandBufferCount = 1;
    vkAllocateCommandBuffers(ctx.device, &alloc_info, &cmd);
    VkCommandBufferBeginInfo begin{}; begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO; begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
    vkBeginCommandBuffer(cmd, &begin);
    action(cmd); // Выполняем переданную команду
    vkEndCommandBuffer(cmd);
    VkSubmitInfo submit{}; submit.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO; submit.commandBufferCount = 1; submit.pCommandBuffers = &cmd;
    vkQueueSubmit(ctx.graphics_queue, 1, &submit, VK_NULL_HANDLE); vkQueueWaitIdle(ctx.graphics_queue); // Ждем завершения
    vkDestroyCommandPool(ctx.device, pool, nullptr);
}

// ============================================================================
// БЛОК 5: СОЗДАНИЕ ТЕКСТУРЫ (Загрузка из файла в VRAM)
// ============================================================================
void createTexture(const char* path) { //Шаг 1. Инициализация: Загрузка текстуры и перенос в VRAM
    auto& ctx = graphics::internal::context;
    int tex_width, tex_height, tex_channels;
    
    // 1. Загружаем картинку и переворачиваем по Y (OpenGL/Vulkan читают UV с левого нижнего угла)
    // The projection already flips Y, so keep the source texture orientation.
    stbi_set_flip_vertically_on_load(false);
    stbi_uc* pixels = stbi_load(path, &tex_width, &tex_height, &tex_channels, STBI_rgb_alpha);
    if (!pixels) { std::cerr << "Failed to load texture: " << path << "\n"; return; }
    VkDeviceSize image_size = tex_width * tex_height * 4;

    // 2. Создаем Staging буфер в RAM
    VkBuffer staging_buffer; VmaAllocation staging_alloc;
    VkBufferCreateInfo buffer_info{}; buffer_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; buffer_info.size = image_size; buffer_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    VmaAllocationCreateInfo alloc_info{}; alloc_info.usage = VMA_MEMORY_USAGE_AUTO; alloc_info.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    VmaAllocationInfo map_info{};
    vmaCreateBuffer(ctx.allocator, &buffer_info, &alloc_info, &staging_buffer, &staging_alloc, &map_info);
    memcpy(map_info.pMappedData, pixels, image_size); // Копируем пиксели
    stbi_image_free(pixels);

    // 3. Создаем VkImage в VRAM (GPU only)
    VkImageCreateInfo image_info{}; image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO; image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent = { (uint32_t)tex_width, (uint32_t)tex_height, 1 }; image_info.mipLevels = 1; image_info.arrayLayers = 1;
    image_info.format = VK_FORMAT_R8G8B8A8_SRGB; image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED; image_info.usage = VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_SAMPLED_BIT; // Будет целью копирования и источником для шейдера
    image_info.samples = VK_SAMPLE_COUNT_1_BIT; image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VmaAllocationCreateInfo img_alloc{}; img_alloc.usage = VMA_MEMORY_USAGE_AUTO; // Выделит в VRAM
    vmaCreateImage(ctx.allocator, &image_info, &img_alloc, &vk_texture_image, &vma_texture_alloc, nullptr);

    // 4. Копируем данные из Staging в VRAM и меняем Layout
    executeOneTimeCommands([&](VkCommandBuffer cmd) {
        // Барьер: переводим изображение в режим "Готов к копированию"
        VkImageMemoryBarrier barrier{}; barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED; barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; //UNDEFINED -> TRANSFER_DST_OPTIMAL
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED; barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = vk_texture_image; barrier.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
        barrier.srcAccessMask = 0; barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);

        // Копируем из буфера в изображение
        VkBufferImageCopy region{}; region.imageSubresource = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 0, 1 };
        region.imageExtent = { (uint32_t)tex_width, (uint32_t)tex_height, 1 };
        vkCmdCopyBufferToImage(cmd, staging_buffer, vk_texture_image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);

        // Барьер: переводим изображение в режим "Готов к чтению шейдером"
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL; barrier.newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL;
        barrier.srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT; barrier.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;
        vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    });

    vmaDestroyBuffer(ctx.allocator, staging_buffer, staging_alloc); // Staging больше не нужен

    // 5. Создаем ImageView (говорит Vulkan, как читать Image)
    VkImageViewCreateInfo view_info{}; view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO; view_info.image = vk_texture_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D; view_info.format = VK_FORMAT_R8G8B8A8_SRGB; view_info.subresourceRange = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    vkCreateImageView(ctx.device, &view_info, nullptr, &vk_texture_view);

    // 6. Создаем Sampler (фильтрация и режим адресации)
    VkSamplerCreateInfo sampler_info{}; sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;
    sampler_info.magFilter = VK_FILTER_LINEAR; sampler_info.minFilter = VK_FILTER_LINEAR; // Линейное сглаживание
    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_REPEAT; sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_REPEAT; sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_REPEAT;
    vkCreateSampler(ctx.device, &sampler_info, nullptr, &vk_texture_sampler);
}

// Хелпер для копирования буфера в VRAM
void copyBufferToVRAM(VkBuffer src, VkBuffer dst, VkDeviceSize size) {
    executeOneTimeCommands([&](VkCommandBuffer cmd) {
        VkBufferCopy copy_region{}; copy_region.size = size;
        vkCmdCopyBuffer(cmd, src, dst, 1, &copy_region);
    });
}


bool createShadowResources() {
    auto& ctx = graphics::internal::context;

    // 1. Выбираем формат изображения глубины
    const VkFormat candidates[] = {
        VK_FORMAT_D32_SFLOAT,
        VK_FORMAT_D24_UNORM_S8_UINT,
        VK_FORMAT_D16_UNORM
    };

    bool linear_filter_supported = false;

    for (VkFormat format : candidates) {
        VkFormatProperties properties{};

        vkGetPhysicalDeviceFormatProperties(
            ctx.physical_device,
            format,
            &properties
        );

        VkFormatFeatureFlags required =
            VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT |
            VK_FORMAT_FEATURE_SAMPLED_IMAGE_BIT;

        if ((properties.optimalTilingFeatures & required) == required) {
            vk_shadow_format = format;

            linear_filter_supported =
                (properties.optimalTilingFeatures &
                 VK_FORMAT_FEATURE_SAMPLED_IMAGE_FILTER_LINEAR_BIT) != 0;

            break;
        }
    }

    if (vk_shadow_format == VK_FORMAT_UNDEFINED) {
        std::cerr << "No supported shadow map format!\n";
        return false;
    }

    // 2. Создаем изображение глубины
    VkImageCreateInfo image_info{};
    image_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    image_info.imageType = VK_IMAGE_TYPE_2D;
    image_info.extent = {
        SHADOW_MAP_SIZE,
        SHADOW_MAP_SIZE,
        1
    };

    image_info.mipLevels = 1;
    image_info.arrayLayers = 1;
    image_info.format = vk_shadow_format;
    image_info.tiling = VK_IMAGE_TILING_OPTIMAL;
    image_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    image_info.usage =
        VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT |
        VK_IMAGE_USAGE_SAMPLED_BIT;

    image_info.samples = VK_SAMPLE_COUNT_1_BIT;
    image_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VmaAllocationCreateInfo allocation_info{};
    allocation_info.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;

    if (vmaCreateImage(
        ctx.allocator,
        &image_info,
        &allocation_info,
        &vk_shadow_image,
        &vma_shadow_alloc,
        nullptr
    ) != VK_SUCCESS) {
        std::cerr << "Failed to create shadow image!\n";
        return false;
    }

    // 3. Создаем ImageView
    VkImageViewCreateInfo view_info{};
    view_info.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    view_info.image = vk_shadow_image;
    view_info.viewType = VK_IMAGE_VIEW_TYPE_2D;
    view_info.format = vk_shadow_format;

    view_info.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    view_info.subresourceRange.baseMipLevel = 0;
    view_info.subresourceRange.levelCount = 1;
    view_info.subresourceRange.baseArrayLayer = 0;
    view_info.subresourceRange.layerCount = 1;

    if (vkCreateImageView(
        ctx.device,
        &view_info,
        nullptr,
        &vk_shadow_view
    ) != VK_SUCCESS) {
        std::cerr << "Failed to create shadow image view!\n";

        vmaDestroyImage(ctx.allocator, vk_shadow_image, vma_shadow_alloc);
        vk_shadow_image = VK_NULL_HANDLE;
        vma_shadow_alloc = VK_NULL_HANDLE;

        return false;
    }

    // 4. Создаем Sampler с сравнением глубины
    VkSamplerCreateInfo sampler_info{};
    sampler_info.sType = VK_STRUCTURE_TYPE_SAMPLER_CREATE_INFO;

    sampler_info.magFilter =
        linear_filter_supported ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;

    sampler_info.minFilter =
        linear_filter_supported ? VK_FILTER_LINEAR : VK_FILTER_NEAREST;

    sampler_info.mipmapMode = VK_SAMPLER_MIPMAP_MODE_NEAREST;

    sampler_info.addressModeU = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    sampler_info.addressModeV = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;
    sampler_info.addressModeW = VK_SAMPLER_ADDRESS_MODE_CLAMP_TO_BORDER;

    sampler_info.borderColor = VK_BORDER_COLOR_FLOAT_OPAQUE_WHITE;

    sampler_info.compareEnable = VK_TRUE;
    sampler_info.compareOp = VK_COMPARE_OP_LESS;

    sampler_info.minLod = 0.0f;
    sampler_info.maxLod = 0.0f;

    if (vkCreateSampler(
        ctx.device,
        &sampler_info,
        nullptr,
        &vk_shadow_sampler
    ) != VK_SUCCESS) {
        std::cerr << "Failed to create shadow sampler!\n";

        vkDestroyImageView(ctx.device, vk_shadow_view, nullptr);
        vmaDestroyImage(ctx.allocator, vk_shadow_image, vma_shadow_alloc);

        vk_shadow_view = VK_NULL_HANDLE;
        vk_shadow_image = VK_NULL_HANDLE;
        vma_shadow_alloc = VK_NULL_HANDLE;

        return false;
    }

    std::cout << "Shadow resources created successfully!\n";
    std::cout << "Shadow map size: "
              << SHADOW_MAP_SIZE << "x" << SHADOW_MAP_SIZE << "\n";

    return true;
}


// ============================================================================
// БЛОК 6: СОЗДАНИЕ БУФЕРОВ (Перевод вершин в VRAM)
// ============================================================================
bool createBuffers() {
    auto& ctx = graphics::internal::context;

    // 1. Вершинный буфер: Staging (RAM) -> VRAM
    {
        VkDeviceSize size = vertices.size() * sizeof(Vertex);
        VkBuffer staging; VmaAllocation staging_alloc;
        VkBufferCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; info.size = size; info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        VmaAllocationCreateInfo alloc{}; alloc.usage = VMA_MEMORY_USAGE_AUTO; alloc.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
        VmaAllocationInfo map_info{}; vmaCreateBuffer(ctx.allocator, &info, &alloc, &staging, &staging_alloc, &map_info);
        memcpy(map_info.pMappedData, vertices.data(), size);

        // Создаем буфер в VRAM (PREFER_DEVICE)
        info.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_VERTEX_BUFFER_BIT;
        alloc.flags = 0; alloc.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE; 
        vmaCreateBuffer(ctx.allocator, &info, &alloc, &vk_vertex_buffer, &vma_vertex_buffer_alloc, nullptr);
        
        // Копируем из RAM в VRAM
        copyBufferToVRAM(staging, vk_vertex_buffer, size);
        vmaDestroyBuffer(ctx.allocator, staging, staging_alloc);
    }

    // 2. Индексный буфер: Staging (RAM) -> VRAM
    {
        VkDeviceSize size = indices.size() * sizeof(uint32_t);
        VkBuffer staging; VmaAllocation staging_alloc;
        VkBufferCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; info.size = size; info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
        VmaAllocationCreateInfo alloc{}; alloc.usage = VMA_MEMORY_USAGE_AUTO; alloc.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
        VmaAllocationInfo map_info{}; vmaCreateBuffer(ctx.allocator, &info, &alloc, &staging, &staging_alloc, &map_info);
        memcpy(map_info.pMappedData, indices.data(), size);

        info.usage = VK_BUFFER_USAGE_TRANSFER_DST_BIT | VK_BUFFER_USAGE_INDEX_BUFFER_BIT;
        alloc.flags = 0; alloc.usage = VMA_MEMORY_USAGE_AUTO_PREFER_DEVICE;
        vmaCreateBuffer(ctx.allocator, &info, &alloc, &vk_index_buffer, &vma_index_buffer_alloc, nullptr);
        
        copyBufferToVRAM(staging, vk_index_buffer, size);
        vmaDestroyBuffer(ctx.allocator, staging, staging_alloc);
    }

    // 3. Uniform и Storage буферы (остаются в RAM, так как обновляются каждый кадр)
    auto create_mapped = [&](size_t size, VkBufferUsageFlags usage, VkBuffer* out_buf, VmaAllocation* out_alloc, void** out_mapped) {
        VkBufferCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO; info.size = size; info.usage = usage;
        VmaAllocationCreateInfo alloc{}; alloc.flags = VMA_ALLOCATION_CREATE_MAPPED_BIT | VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT; alloc.usage = VMA_MEMORY_USAGE_AUTO;
        VmaAllocationInfo vma_info{}; vmaCreateBuffer(ctx.allocator, &info, &alloc, out_buf, out_alloc, &vma_info);
        *out_mapped = vma_info.pMappedData; return true;
    };

    create_mapped(sizeof(SceneUniforms), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, &vk_scene_uniform_buffer, &vma_scene_uniform_alloc, (void**)&scene_uniform_mapped);
    create_mapped(sizeof(ModelUniforms), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT, &vk_model_uniform_buffer, &vma_model_uniform_alloc, (void**)&model_uniform_mapped);
    create_mapped(MAX_LIGHTS * sizeof(PointLightGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &vk_point_storage_buffer, &vma_point_storage_alloc, (void**)&point_storage_mapped);
    create_mapped(MAX_LIGHTS * sizeof(SpotLightGPU), VK_BUFFER_USAGE_STORAGE_BUFFER_BIT, &vk_spot_storage_buffer, &vma_spot_storage_alloc, (void**)&spot_storage_mapped);

    createTexture("texture.jpg");

    if (!createShadowResources()) {
        return false;
    }

    return true;
}

// ============================================================================
// БЛОК 7: ДЕСКРИПТОРЫ (Добавлен Sampler в Set 1)
// ============================================================================
bool createDescriptors() {
    auto& ctx = graphics::internal::context;

    // Set 0: Scene
    {
        VkDescriptorSetLayoutBinding bindings[3] = {};
        bindings[0].binding = 0; bindings[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; bindings[0].descriptorCount = 1; bindings[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
        bindings[1].binding = 1; bindings[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; bindings[1].descriptorCount = 1; bindings[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        bindings[2].binding = 2; bindings[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; bindings[2].descriptorCount = 1; bindings[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;
        VkDescriptorSetLayoutCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO; info.bindingCount = 3; info.pBindings = bindings;
        vkCreateDescriptorSetLayout(ctx.device, &info, nullptr, &vk_scene_set_layout);
    }

    // Set 1: Model (Uniform + Sampler)
    {
        VkDescriptorSetLayoutBinding b[3] = {};
        b[0].binding = 0;
        b[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        b[0].descriptorCount = 1;
        b[0].stageFlags = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

        b[1].binding = 1;
        b[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        b[1].descriptorCount = 1;
        b[1].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        // Карта теней с sampler2DShadow.
        b[2].binding = 2;
        b[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        b[2].descriptorCount = 1;
        b[2].stageFlags = VK_SHADER_STAGE_FRAGMENT_BIT;

        VkDescriptorSetLayoutCreateInfo info{};
        info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
        info.bindingCount = 3;
        info.pBindings = b;
        vkCreateDescriptorSetLayout(ctx.device, &info, nullptr, &vk_model_set_layout);
    }

    // Пул дескрипторов
    {
        VkDescriptorPoolSize sizes[3] = {};
        sizes[0].type = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; sizes[0].descriptorCount = 2;
        sizes[1].type = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; sizes[1].descriptorCount = 2;
        sizes[2].type = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER; sizes[2].descriptorCount = 2;
        VkDescriptorPoolCreateInfo info{}; info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO; info.maxSets = 2; info.poolSizeCount = 3; info.pPoolSizes = sizes;
        vkCreateDescriptorPool(ctx.device, &info, nullptr, &vk_descriptor_pool);
    }

    // Выделение и привязка Set 0
    {
        VkDescriptorSetAllocateInfo info{}; info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO; info.descriptorPool = vk_descriptor_pool; info.descriptorSetCount = 1; info.pSetLayouts = &vk_scene_set_layout;
        vkAllocateDescriptorSets(ctx.device, &info, &vk_scene_descriptor);
        VkDescriptorBufferInfo buf_scene{ vk_scene_uniform_buffer, 0, sizeof(SceneUniforms) };
        VkDescriptorBufferInfo buf_pts{ vk_point_storage_buffer, 0, MAX_LIGHTS * sizeof(PointLightGPU) };
        VkDescriptorBufferInfo buf_spt{ vk_spot_storage_buffer, 0, MAX_LIGHTS * sizeof(SpotLightGPU) };
        VkWriteDescriptorSet w[3] = {};
        w[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[0].dstSet = vk_scene_descriptor; w[0].dstBinding = 0; w[0].descriptorCount = 1; w[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER; w[0].pBufferInfo = &buf_scene;
        w[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[1].dstSet = vk_scene_descriptor; w[1].dstBinding = 1; w[1].descriptorCount = 1; w[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[1].pBufferInfo = &buf_pts;
        w[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET; w[2].dstSet = vk_scene_descriptor; w[2].dstBinding = 2; w[2].descriptorCount = 1; w[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_BUFFER; w[2].pBufferInfo = &buf_spt;
        vkUpdateDescriptorSets(ctx.device, 3, w, 0, nullptr);
    }

    // Выделение и привязка Set 1 (Добавлен Sampler)
    {
        VkDescriptorSetAllocateInfo info{}; info.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO; info.descriptorPool = vk_descriptor_pool; info.descriptorSetCount = 1; info.pSetLayouts = &vk_model_set_layout;
        vkAllocateDescriptorSets(ctx.device, &info, &vk_model_descriptor);
        VkDescriptorBufferInfo buf{
            vk_model_uniform_buffer, 0, sizeof(ModelUniforms)
        };

        VkDescriptorImageInfo texture_info{
            vk_texture_sampler,
            vk_texture_view,
            VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
        };

        VkDescriptorImageInfo shadow_info{
            vk_shadow_sampler,
            vk_shadow_view,
            VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
        };

        VkWriteDescriptorSet w[3] = {};

        w[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[0].dstSet = vk_model_descriptor;
        w[0].dstBinding = 0;
        w[0].descriptorCount = 1;
        w[0].descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
        w[0].pBufferInfo = &buf;

        w[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[1].dstSet = vk_model_descriptor;
        w[1].dstBinding = 1;
        w[1].descriptorCount = 1;
        w[1].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w[1].pImageInfo = &texture_info;

        w[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        w[2].dstSet = vk_model_descriptor;
        w[2].dstBinding = 2;
        w[2].descriptorCount = 1;
        w[2].descriptorType = VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER;
        w[2].pImageInfo = &shadow_info;

        vkUpdateDescriptorSets(ctx.device, 3, w, 0, nullptr);
    }

    return true;
}

// ============================================================================
// БЛОК 8: PIPELINE (Добавлен UV-атрибут в Vertex Input)
// ============================================================================
bool createPipeline() {
    auto& ctx = graphics::internal::context;
    VkShaderModule vert = loadShaderModule(SHADER_DIR "/lab3.vert.spv");
    VkShaderModule frag = loadShaderModule(SHADER_DIR "/lab3.frag.spv");

    if (!vert || !frag) {
        if (vert) vkDestroyShaderModule(ctx.device, vert, nullptr);
        if (frag) vkDestroyShaderModule(ctx.device, frag, nullptr);
        std::cerr << "Failed to load main pipeline shaders!\n";
        return false;
    }

    VkPipelineShaderStageCreateInfo stages[2] = {};
    stages[0].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; stages[0].stage = VK_SHADER_STAGE_VERTEX_BIT; stages[0].module = vert; stages[0].pName = "main";
    stages[1].sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO; stages[1].stage = VK_SHADER_STAGE_FRAGMENT_BIT; stages[1].module = frag; stages[1].pName = "main";

    VkVertexInputBindingDescription binding{}; binding.binding = 0; binding.stride = sizeof(Vertex); binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;
    std::array<VkVertexInputAttributeDescription, 3> attrs = {}; // 3 атрибута
    attrs[0].location = 0; attrs[0].binding = 0; attrs[0].format = VK_FORMAT_R32G32B32_SFLOAT; attrs[0].offset = offsetof(Vertex, position);
    attrs[1].location = 1; attrs[1].binding = 0; attrs[1].format = VK_FORMAT_R32G32B32_SFLOAT; attrs[1].offset = offsetof(Vertex, normal);
    attrs[2].location = 2; attrs[2].binding = 0; attrs[2].format = VK_FORMAT_R32G32_SFLOAT; attrs[2].offset = offsetof(Vertex, uv); // UV

    VkPipelineVertexInputStateCreateInfo vin{}; vin.sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO; vin.vertexBindingDescriptionCount = 1; vin.pVertexBindingDescriptions = &binding; vin.vertexAttributeDescriptionCount = (uint32_t)attrs.size(); vin.pVertexAttributeDescriptions = attrs.data();
    VkPipelineInputAssemblyStateCreateInfo ia{}; ia.sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO; ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    VkPipelineViewportStateCreateInfo vp{}; vp.sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO; vp.viewportCount = 1; vp.scissorCount = 1;
    VkPipelineRasterizationStateCreateInfo rast{}; rast.sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO; rast.polygonMode = VK_POLYGON_MODE_FILL; rast.cullMode = VK_CULL_MODE_NONE; rast.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE; rast.lineWidth = 1.0f;
    VkPipelineMultisampleStateCreateInfo ms{}; ms.sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO; ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;
    VkPipelineDepthStencilStateCreateInfo ds{}; ds.sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO; ds.depthTestEnable = VK_TRUE; ds.depthWriteEnable = VK_TRUE; ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;
    VkPipelineColorBlendAttachmentState cb_att{}; cb_att.colorWriteMask = VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT; cb_att.blendEnable = VK_FALSE;
    VkPipelineColorBlendStateCreateInfo cb{}; cb.sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO; cb.attachmentCount = 1; cb.pAttachments = &cb_att;
    VkDynamicState dyn_states[] = { VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR }; VkPipelineDynamicStateCreateInfo dyn{}; dyn.sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO; dyn.dynamicStateCount = 2; dyn.pDynamicStates = dyn_states;

    VkDescriptorSetLayout set_layouts[2] = {
        vk_scene_set_layout,
        vk_model_set_layout
    };

    VkPipelineLayoutCreateInfo pli{};
    pli.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    pli.setLayoutCount = 2;
    pli.pSetLayouts = set_layouts;

    VkResult result = vkCreatePipelineLayout(
        ctx.device,
        &pli,
        nullptr,
        &vk_pipeline_layout
    );

    if (result != VK_SUCCESS) {
        vkDestroyShaderModule(ctx.device, vert, nullptr);
        vkDestroyShaderModule(ctx.device, frag, nullptr);
        std::cerr << "Failed to create pipeline layout: " << result << "\n";
        return false;
    }

    VkGraphicsPipelineCreateInfo pi{};
    pi.sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pi.stageCount = 2;
    pi.pStages = stages;
    pi.pVertexInputState = &vin;
    pi.pInputAssemblyState = &ia;
    pi.pViewportState = &vp;
    pi.pRasterizationState = &rast;
    pi.pMultisampleState = &ms;
    pi.pDepthStencilState = &ds;
    pi.pColorBlendState = &cb;
    pi.pDynamicState = &dyn;
    pi.layout = vk_pipeline_layout;
    pi.renderPass = ctx.render_pass;
    pi.subpass = 0;

    result = vkCreateGraphicsPipelines(
        ctx.device,
        VK_NULL_HANDLE,
        1,
        &pi,
        nullptr,
        &vk_pipeline
    );

    vkDestroyShaderModule(ctx.device, vert, nullptr);
    vkDestroyShaderModule(ctx.device, frag, nullptr);

    if (result != VK_SUCCESS) {
        std::cerr << "Failed to create main graphics pipeline: "
                  << result << "\n";
        return false;
    }

    return true;
}

bool createShadowPipeline() {
    auto& ctx = graphics::internal::context;

    // Загружаем только вершинный шейдер
    VkShaderModule vert =
        loadShaderModule(SHADER_DIR "/shadow.vert.spv");

    if (!vert) {
        std::cerr << "Failed to load shadow vertex shader!\n";
        return false;
    }

    VkPipelineShaderStageCreateInfo stage{};
    stage.sType =
        VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    stage.stage = VK_SHADER_STAGE_VERTEX_BIT;
    stage.module = vert;
    stage.pName = "main";

    // Vertex Input: используем только position
    VkVertexInputBindingDescription binding{};
    binding.binding = 0;
    binding.stride = sizeof(Vertex);
    binding.inputRate = VK_VERTEX_INPUT_RATE_VERTEX;

    VkVertexInputAttributeDescription attr{};
    attr.location = 0;
    attr.binding = 0;
    attr.format = VK_FORMAT_R32G32B32_SFLOAT;
    attr.offset = offsetof(Vertex, position);

    VkPipelineVertexInputStateCreateInfo vin{};
    vin.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO;
    vin.vertexBindingDescriptionCount = 1;
    vin.pVertexBindingDescriptions = &binding;
    vin.vertexAttributeDescriptionCount = 1;
    vin.pVertexAttributeDescriptions = &attr;

    // Primitive Assembly
    VkPipelineInputAssemblyStateCreateInfo ia{};
    ia.sType =
        VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO;
    ia.topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;

    // Viewport и Scissor
    VkPipelineViewportStateCreateInfo vp{};
    vp.sType =
        VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO;
    vp.viewportCount = 1;
    vp.scissorCount = 1;

    // Rasterization
    VkPipelineRasterizationStateCreateInfo rast{};
    rast.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO;
    rast.polygonMode = VK_POLYGON_MODE_FILL;
    rast.cullMode = VK_CULL_MODE_NONE;
    rast.frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE;
    rast.lineWidth = 1.0f;

    // Включаем Depth Bias
    rast.depthBiasEnable = VK_TRUE;

    // Multisampling
    VkPipelineMultisampleStateCreateInfo ms{};
    ms.sType =
        VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO;
    ms.rasterizationSamples = VK_SAMPLE_COUNT_1_BIT;

    // Depth Testing
    VkPipelineDepthStencilStateCreateInfo ds{};
    ds.sType =
        VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO;
    ds.depthTestEnable = VK_TRUE;
    ds.depthWriteEnable = VK_TRUE;
    ds.depthCompareOp = VK_COMPARE_OP_LESS_OR_EQUAL;

    // Цветовые attachment отсутствуют
    VkPipelineColorBlendStateCreateInfo cb{};
    cb.sType =
        VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO;
    cb.attachmentCount = 0;
    cb.pAttachments = nullptr;

    // Динамические параметры
    VkDynamicState dyn_states[] = {
        VK_DYNAMIC_STATE_VIEWPORT,
        VK_DYNAMIC_STATE_SCISSOR,
        VK_DYNAMIC_STATE_DEPTH_BIAS
    };

    VkPipelineDynamicStateCreateInfo dyn{};
    dyn.sType =
        VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO;
    dyn.dynamicStateCount = 3;
    dyn.pDynamicStates = dyn_states;

    // Настройка Dynamic Rendering
    VkPipelineRenderingCreateInfo rendering{};
    rendering.sType =
        VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO;
    rendering.colorAttachmentCount = 0;
    rendering.depthAttachmentFormat = vk_shadow_format;
    rendering.stencilAttachmentFormat = VK_FORMAT_UNDEFINED;

    // Pipeline Layout создаётся основным конвейером.
    if (vk_pipeline_layout == VK_NULL_HANDLE) {
        vkDestroyShaderModule(ctx.device, vert, nullptr);
        std::cerr << "Shadow pipeline has no pipeline layout!\n";
        return false;
    }

    // Создание Pipeline
    VkGraphicsPipelineCreateInfo pi{};
    pi.sType =
        VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO;
    pi.pNext = &rendering;

    pi.stageCount = 1;
    pi.pStages = &stage;

    pi.pVertexInputState = &vin;
    pi.pInputAssemblyState = &ia;
    pi.pViewportState = &vp;
    pi.pRasterizationState = &rast;
    pi.pMultisampleState = &ms;
    pi.pDepthStencilState = &ds;
    pi.pColorBlendState = &cb;
    pi.pDynamicState = &dyn;

    pi.layout = vk_pipeline_layout;

    // Dynamic Rendering: RenderPass не используется
    pi.renderPass = VK_NULL_HANDLE;

    VkResult result = vkCreateGraphicsPipelines(
        ctx.device,
        VK_NULL_HANDLE,
        1,
        &pi,
        nullptr,
        &vk_shadow_pipeline
    );

    vkDestroyShaderModule(ctx.device, vert, nullptr);

    if (result != VK_SUCCESS) {
        std::cerr << "Failed to create shadow pipeline: "
                  << result << "\n";
        return false;
    }

    std::cout << "Shadow pipeline created successfully!\n";

    return true;
}

} // namespace

bool initialize() {
    return createBuffers() &&
           createDescriptors() &&
           createPipeline() &&
           createShadowPipeline();
}

void shutdown() {
    auto& ctx = graphics::internal::context;
    vkQueueWaitIdle(ctx.graphics_queue);
    // Уничтожаем текстуру
    vkDestroySampler(ctx.device, vk_texture_sampler, nullptr);
    vkDestroyImageView(ctx.device, vk_texture_view, nullptr);
    vmaDestroyImage(ctx.allocator, vk_texture_image, vma_texture_alloc);

        // Освобождение ресурсов Shadow Mapping
    vkDestroySampler(ctx.device, vk_shadow_sampler, nullptr);
    vkDestroyImageView(ctx.device, vk_shadow_view, nullptr);

    vmaDestroyImage(
        ctx.allocator,
        vk_shadow_image,
        vma_shadow_alloc
    );
    
    vkDestroyPipeline(ctx.device, vk_pipeline, nullptr); vkDestroyPipeline(ctx.device, vk_shadow_pipeline, nullptr);vkDestroyPipelineLayout(ctx.device, vk_pipeline_layout, nullptr);
    vkDestroyDescriptorPool(ctx.device, vk_descriptor_pool, nullptr); vkDestroyDescriptorSetLayout(ctx.device, vk_scene_set_layout, nullptr); vkDestroyDescriptorSetLayout(ctx.device, vk_model_set_layout, nullptr);
    vmaDestroyBuffer(ctx.allocator, vk_spot_storage_buffer, vma_spot_storage_alloc); vmaDestroyBuffer(ctx.allocator, vk_point_storage_buffer, vma_point_storage_alloc);
    vmaDestroyBuffer(ctx.allocator, vk_model_uniform_buffer, vma_model_uniform_alloc); vmaDestroyBuffer(ctx.allocator, vk_scene_uniform_buffer, vma_scene_uniform_alloc);
    vmaDestroyBuffer(ctx.allocator, vk_index_buffer, vma_index_buffer_alloc); vmaDestroyBuffer(ctx.allocator, vk_vertex_buffer, vma_vertex_buffer_alloc);
}

void update([[maybe_unused]] double time) {
    auto& ctx = graphics::internal::context;
    ImGui::Begin("Lab 4 - Shadow Mapping");
    // (Интерфейс ImGUI остается практически таким же, как в Лабе 2, убран только выбор цвета альбедо)
    if (ImGui::CollapsingHeader("Camera", ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::PushID("Cam"); ImGui::DragFloat3("Position", &ui_camera_position.x); ImGui::DragFloat3("Target", &ui_camera_target.x); ImGui::SliderFloat("FOV", &ui_camera_fov, 15, 120); ImGui::PopID(); }
    if (ImGui::CollapsingHeader("Transform", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::PushID("Trans"); ImGui::Text("Projection"); ImGui::RadioButton("Perspective", &ui_use_perspective, 1); ImGui::SameLine(); ImGui::RadioButton("Orthographic", &ui_use_perspective, 0);
        ImGui::SliderFloat3("Position", &ui_position.x, -5, 5); ImGui::SliderFloat3("Rotation", &ui_rotation.x, -180, 180); ImGui::SliderFloat3("Scale", &ui_scale.x, 0.1f, 3.0f); ImGui::PopID();
    }
    if (ImGui::CollapsingHeader("Environment", ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::PushID("Env"); ImGui::ColorEdit3("Ambient", &ui_ambient_color.x); ImGui::PopID(); }
    if (ImGui::CollapsingHeader("Directional Light", ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::PushID("Dir"); ImGui::DragFloat3("Direction", &ui_dir_direction.x); ImGui::ColorEdit3("Color", &ui_dir_color.x); ImGui::SliderFloat("Intensity", &ui_dir_intensity, 0, 5); ImGui::PopID(); }
    if (ImGui::CollapsingHeader("Shadows",
                                ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::SliderFloat(
            "Orthographic half-size",
            &ui_shadow_area,
            3.0f,
            15.0f
        );
        ImGui::SliderFloat(
            "Depth bias",
            &ui_depth_bias_constant,
            0.0f,
            5.0f
        );
        ImGui::SliderFloat(
            "Slope bias",
            &ui_depth_bias_slope,
            0.0f,
            5.0f
        );
    }
    if (ImGui::CollapsingHeader("Material", ImGuiTreeNodeFlags_DefaultOpen)) { ImGui::PushID("Mat"); ImGui::ColorEdit3("Specular", &ui_specular_color.x); ImGui::SliderFloat("Shininess", &ui_shininess, 1, 256); ImGui::PopID(); }
    if (ImGui::CollapsingHeader("Point Lights")) {
        ImGui::Text("Count: %zu", point_lights.size());
        for (size_t i = 0; i < point_lights.size(); ++i) { ImGui::PushID((int)i); ImGui::DragFloat3("Pos", &point_lights[i].position.x); ImGui::ColorEdit3("Col", &point_lights[i].color.x); ImGui::SliderFloat("Int", &point_lights[i].intensity, 0, 50); ImGui::SliderFloat("Rad", &point_lights[i].radius, 0.5f, 30.0f); if (ImGui::Button("Remove")) { point_lights.erase(point_lights.begin() + i); ImGui::PopID(); break; } ImGui::PopID(); }
        if (point_lights.size() < MAX_LIGHTS && ImGui::Button("Add Point Light")) point_lights.push_back(PointLightCPU{});
    }
    if (ImGui::CollapsingHeader("Spot Lights")) {
        ImGui::Text("Count: %zu", spot_lights.size());
        for (size_t i = 0; i < spot_lights.size(); ++i) { ImGui::PushID((int)(i + 1000)); ImGui::DragFloat3("Pos", &spot_lights[i].position.x); ImGui::DragFloat3("Dir", &spot_lights[i].direction.x); ImGui::ColorEdit3("Col", &spot_lights[i].color.x); ImGui::SliderFloat("Int", &spot_lights[i].intensity, 0, 100); ImGui::SliderFloat("Rad", &spot_lights[i].radius, 0.5f, 50.0f); ImGui::SliderFloat("InAngle", &spot_lights[i].inner_deg, 1, 89); ImGui::SliderFloat("OutAngle", &spot_lights[i].outer_deg, 1, 89); if (ImGui::Button("Remove")) { spot_lights.erase(spot_lights.begin() + i); ImGui::PopID(); break; } ImGui::PopID(); }
        if (spot_lights.size() < MAX_LIGHTS && ImGui::Button("Add Spot Light")) spot_lights.push_back(SpotLightCPU{});
    }
    ImGui::End();

    float aspect = (float)ctx.swapchain_extent.width / (float)ctx.swapchain_extent.height;
    glm::mat4 view = glm::lookAt(ui_camera_position, ui_camera_target, glm::vec3(0, 1, 0));
    glm::mat4 proj = (ui_use_perspective == 1) ? glm::perspective(glm::radians(ui_camera_fov), aspect, 0.1f, 100.0f) : glm::ortho(-2.0f * aspect, 2.0f * aspect, -2.0f, 2.0f, 0.1f, 100.0f);
    // Vulkan: positive-height viewport requires flipping clip-space Y.
    glm::mat4 vulkan_clip(1,0,0,0, 0,-1,0,0, 0,0,0.5f,0, 0,0,0.5f,1);
    glm::mat4 view_projection = vulkan_clip * proj * view;
    // Направление от сцены к источнику света.
    // В основном шейдере освещение использует -directional_direction.
    glm::vec3 directional_vector = ui_dir_direction;

    if (glm::length(directional_vector) < 0.001f) {
        directional_vector = glm::vec3(-1.0f, -1.0f, -1.0f);
    }

    directional_vector = glm::normalize(directional_vector);

    // Направление от сцены к источнику света.
    glm::vec3 light_direction = -directional_vector;

    // Точка, на которую смотрит камера источника света.
    glm::vec3 light_target = ui_position;

    // Положение камеры источника света.
    glm::vec3 light_position =
        light_target + light_direction * 15.0f;

    // Вектор вверх.
    glm::vec3 light_up(0.0f, 1.0f, 0.0f);

    if (std::abs(glm::dot(light_direction, light_up)) > 0.99f) {
        light_up = glm::vec3(0.0f, 0.0f, 1.0f);
    }

    // Матрица вида источника света.
    glm::mat4 light_view = glm::lookAt(
        light_position,
        light_target,
        light_up
    );

    // Ортографическая проекция.
    glm::mat4 light_projection = glm::ortho(
        -ui_shadow_area,
        ui_shadow_area,
        -ui_shadow_area,
        ui_shadow_area,
        0.1f,
        40.0f
    );

    // Итоговая матрица.
    glm::mat4 light_view_projection =
        vulkan_clip * light_projection * light_view;

    glm::mat4 model = glm::mat4(1.0f);
    model = glm::translate(model, ui_position);
    model = glm::rotate(model, glm::radians(ui_rotation.x), glm::vec3(1, 0, 0));
    model = glm::rotate(model, glm::radians(ui_rotation.y), glm::vec3(0, 1, 0));
    model = glm::rotate(model, glm::radians(ui_rotation.z), glm::vec3(0, 0, 1));
    model = glm::scale(model, ui_scale);

    if (scene_uniform_mapped) {
        scene_uniform_mapped->view_projection =
            view_projection;

        scene_uniform_mapped->light_view_projection =
            light_view_projection;

        scene_uniform_mapped->camera_position =
            glm::vec4(ui_camera_position, 1.0f);

        scene_uniform_mapped->ambient_color =
            glm::vec4(ui_ambient_color, 0.0f);

        scene_uniform_mapped->directional_direction =
            glm::vec4(directional_vector, 0.0f);

        scene_uniform_mapped->directional_color =
            glm::vec4(ui_dir_color, ui_dir_intensity);

        scene_uniform_mapped->counts =
            glm::vec4(
                (float)point_lights.size(),
                (float)spot_lights.size(),
                0, 0
            );
    }
    if (model_uniform_mapped) { model_uniform_mapped->model = model; model_uniform_mapped->specular_color = glm::vec4(ui_specular_color, ui_shininess); }
    
    if (point_storage_mapped) { for (size_t i = 0; i < point_lights.size(); ++i) { auto& L = point_lights[i]; point_storage_mapped[i].position = glm::vec4(L.position, 0.0f); point_storage_mapped[i].color = glm::vec4(L.color, L.intensity); point_storage_mapped[i].params = glm::vec4(L.radius, 0, 0, 0); } }
    if (spot_storage_mapped) { for (size_t i = 0; i < spot_lights.size(); ++i) { auto& L = spot_lights[i]; spot_storage_mapped[i].position = glm::vec4(L.position, 0.0f); spot_storage_mapped[i].direction = glm::vec4(glm::normalize(L.direction), 0.0f); spot_storage_mapped[i].color = glm::vec4(L.color, L.intensity); spot_storage_mapped[i].params = glm::vec4(L.radius, (float)std::cos(glm::radians(L.inner_deg)), (float)std::cos(glm::radians(L.outer_deg)), 0.0f); } }
}

void render(const graphics::internal::FrameData& fd) {
    auto& ctx = graphics::internal::context;

    vkResetCommandBuffer(fd.command_buffer, 0);

    VkCommandBufferBeginInfo begin{};
    begin.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    begin.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    if (vkBeginCommandBuffer(fd.command_buffer, &begin) != VK_SUCCESS) {
        std::cerr << "Failed to begin frame command buffer!\n";
        return;
    }

    // ---------------------------------------------------------------------
    // PASS 1: Генерация Shadow Map с помощью Dynamic Rendering.
    // ---------------------------------------------------------------------

    VkImageMemoryBarrier shadow_to_depth{};
    shadow_to_depth.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    shadow_to_depth.oldLayout = shadow_map_initialized
        ? VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL
        : VK_IMAGE_LAYOUT_UNDEFINED;
    shadow_to_depth.newLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadow_to_depth.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadow_to_depth.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadow_to_depth.image = vk_shadow_image;
    shadow_to_depth.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    shadow_to_depth.subresourceRange.baseMipLevel = 0;
    shadow_to_depth.subresourceRange.levelCount = 1;
    shadow_to_depth.subresourceRange.baseArrayLayer = 0;
    shadow_to_depth.subresourceRange.layerCount = 1;
    shadow_to_depth.srcAccessMask = shadow_map_initialized
        ? VK_ACCESS_SHADER_READ_BIT
        : 0;
    shadow_to_depth.dstAccessMask =
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT |
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;

    const VkPipelineStageFlags shadow_src_stage = shadow_map_initialized
        ? VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT
        : VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT;

    vkCmdPipelineBarrier(
        fd.command_buffer,
        shadow_src_stage,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        0,
        0, nullptr,
        0, nullptr,
        1, &shadow_to_depth
    );

    VkRenderingAttachmentInfo shadow_depth_attachment{};
    shadow_depth_attachment.sType =
        VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO;
    shadow_depth_attachment.imageView = vk_shadow_view;
    shadow_depth_attachment.imageLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadow_depth_attachment.loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
    shadow_depth_attachment.storeOp = VK_ATTACHMENT_STORE_OP_STORE;
    shadow_depth_attachment.clearValue.depthStencil = { 1.0f, 0 };

    VkRenderingInfo shadow_rendering{};
    shadow_rendering.sType = VK_STRUCTURE_TYPE_RENDERING_INFO;
    shadow_rendering.renderArea.offset = { 0, 0 };
    shadow_rendering.renderArea.extent = {
        SHADOW_MAP_SIZE,
        SHADOW_MAP_SIZE
    };
    shadow_rendering.layerCount = 1;
    shadow_rendering.colorAttachmentCount = 0;
    shadow_rendering.pColorAttachments = nullptr;
    shadow_rendering.pDepthAttachment = &shadow_depth_attachment;

    vkCmdBeginRendering(fd.command_buffer, &shadow_rendering);

    VkViewport shadow_viewport{};
    shadow_viewport.x = 0.0f;
    shadow_viewport.y = 0.0f;
    shadow_viewport.width = static_cast<float>(SHADOW_MAP_SIZE);
    shadow_viewport.height = static_cast<float>(SHADOW_MAP_SIZE);
    shadow_viewport.minDepth = 0.0f;
    shadow_viewport.maxDepth = 1.0f;

    VkRect2D shadow_scissor{};
    shadow_scissor.offset = { 0, 0 };
    shadow_scissor.extent = {
        SHADOW_MAP_SIZE,
        SHADOW_MAP_SIZE
    };

    vkCmdSetViewport(fd.command_buffer, 0, 1, &shadow_viewport);
    vkCmdSetScissor(fd.command_buffer, 0, 1, &shadow_scissor);

    vkCmdBindPipeline(
        fd.command_buffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        vk_shadow_pipeline
    );

    // Depth Bias задаётся динамически и меняется через ImGui.
    vkCmdSetDepthBias(
        fd.command_buffer,
        ui_depth_bias_constant,
        0.0f,
        ui_depth_bias_slope
    );

    VkDeviceSize vertex_offset = 0;
    vkCmdBindVertexBuffers(
        fd.command_buffer,
        0,
        1,
        &vk_vertex_buffer,
        &vertex_offset
    );

    vkCmdBindIndexBuffer(
        fd.command_buffer,
        vk_index_buffer,
        0,
        VK_INDEX_TYPE_UINT32
    );

    VkDescriptorSet descriptor_sets[2] = {
        vk_scene_descriptor,
        vk_model_descriptor
    };

    vkCmdBindDescriptorSets(
        fd.command_buffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        vk_pipeline_layout,
        0,
        2,
        descriptor_sets,
        0,
        nullptr
    );

    // Та же геометрия, что и в основном проходе: куб и пол.
    vkCmdDrawIndexed(
        fd.command_buffer,
        static_cast<uint32_t>(indices.size()),
        1,
        0,
        0,
        0
    );

    vkCmdEndRendering(fd.command_buffer);

    // После генерации переводим depth image в layout для sampler2DShadow.
    VkImageMemoryBarrier shadow_to_sample{};
    shadow_to_sample.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    shadow_to_sample.oldLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL;
    shadow_to_sample.newLayout =
        VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL;
    shadow_to_sample.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadow_to_sample.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    shadow_to_sample.image = vk_shadow_image;
    shadow_to_sample.subresourceRange.aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT;
    shadow_to_sample.subresourceRange.baseMipLevel = 0;
    shadow_to_sample.subresourceRange.levelCount = 1;
    shadow_to_sample.subresourceRange.baseArrayLayer = 0;
    shadow_to_sample.subresourceRange.layerCount = 1;
    shadow_to_sample.srcAccessMask =
        VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT;
    shadow_to_sample.dstAccessMask = VK_ACCESS_SHADER_READ_BIT;

    vkCmdPipelineBarrier(
        fd.command_buffer,
        VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT |
            VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
        VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
        0,
        0, nullptr,
        0, nullptr,
        1, &shadow_to_sample
    );

    shadow_map_initialized = true;

    // ---------------------------------------------------------------------
    // PASS 2: Основная отрисовка сцены с использованием карты теней.
    // ---------------------------------------------------------------------

    VkClearValue clears[2] = {};
    clears[0].color = {{ 0.05f, 0.05f, 0.05f, 1.0f }};
    clears[1].depthStencil = { 1.0f, 0 };

    VkRenderPassBeginInfo render_pass_begin{};
    render_pass_begin.sType = VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO;
    render_pass_begin.renderPass = ctx.render_pass;
    render_pass_begin.framebuffer = fd.framebuffer;
    render_pass_begin.renderArea.offset = { 0, 0 };
    render_pass_begin.renderArea.extent = ctx.swapchain_extent;
    render_pass_begin.clearValueCount = 2;
    render_pass_begin.pClearValues = clears;

    vkCmdBeginRenderPass(
        fd.command_buffer,
        &render_pass_begin,
        VK_SUBPASS_CONTENTS_INLINE
    );

    VkViewport viewport{};
    viewport.x = 0.0f;
    viewport.y = 0.0f;
    viewport.width = static_cast<float>(ctx.swapchain_extent.width);
    viewport.height = static_cast<float>(ctx.swapchain_extent.height);
    viewport.minDepth = 0.0f;
    viewport.maxDepth = 1.0f;

    VkRect2D scissor{};
    scissor.offset = { 0, 0 };
    scissor.extent = ctx.swapchain_extent;

    vkCmdSetViewport(fd.command_buffer, 0, 1, &viewport);
    vkCmdSetScissor(fd.command_buffer, 0, 1, &scissor);

    vkCmdBindPipeline(
        fd.command_buffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        vk_pipeline
    );

    vkCmdBindVertexBuffers(
        fd.command_buffer,
        0,
        1,
        &vk_vertex_buffer,
        &vertex_offset
    );

    vkCmdBindIndexBuffer(
        fd.command_buffer,
        vk_index_buffer,
        0,
        VK_INDEX_TYPE_UINT32
    );

    vkCmdBindDescriptorSets(
        fd.command_buffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        vk_pipeline_layout,
        0,
        2,
        descriptor_sets,
        0,
        nullptr
    );

    vkCmdDrawIndexed(
        fd.command_buffer,
        static_cast<uint32_t>(indices.size()),
        1,
        0,
        0,
        0
    );

    vkCmdEndRenderPass(fd.command_buffer);

    if (vkEndCommandBuffer(fd.command_buffer) != VK_SUCCESS) {
        std::cerr << "Failed to record frame command buffer!\n";
    }
}
} // namespace application