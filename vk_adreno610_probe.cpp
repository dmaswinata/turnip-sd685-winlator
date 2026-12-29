#include <vulkan/vulkan.h>

#include <cstdint>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

// Diagnostic tool to verify Adreno 610 (Snapdragon 685) Turnip Vulkan properties.
// Pemakaian: turnip_probe [--json]

namespace {

struct FlagName {
    uint32_t flag;
    const char* name;
};

const FlagName kSubgroupOps[] = {
    {VK_SUBGROUP_FEATURE_BASIC_BIT, "basic"},
    {VK_SUBGROUP_FEATURE_VOTE_BIT, "vote"},
    {VK_SUBGROUP_FEATURE_ARITHMETIC_BIT, "arithmetic"},
    {VK_SUBGROUP_FEATURE_BALLOT_BIT, "ballot"},
    {VK_SUBGROUP_FEATURE_SHUFFLE_BIT, "shuffle"},
    {VK_SUBGROUP_FEATURE_SHUFFLE_RELATIVE_BIT, "shuffle-relative"},
    {VK_SUBGROUP_FEATURE_CLUSTERED_BIT, "clustered"},
    {VK_SUBGROUP_FEATURE_QUAD_BIT, "quad"},
};

const FlagName kQueueFlags[] = {
    {VK_QUEUE_GRAPHICS_BIT, "graphics"},
    {VK_QUEUE_COMPUTE_BIT, "compute"},
    {VK_QUEUE_TRANSFER_BIT, "transfer"},
    {VK_QUEUE_SPARSE_BINDING_BIT, "sparse-binding"},
    {VK_QUEUE_PROTECTED_BIT, "protected"},
};

const FlagName kHeapFlags[] = {
    {VK_MEMORY_HEAP_DEVICE_LOCAL_BIT, "device-local"},
    {VK_MEMORY_HEAP_MULTI_INSTANCE_BIT, "multi-instance"},
};

const FlagName kMemoryFlags[] = {
    {VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT, "device-local"},
    {VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT, "host-visible"},
    {VK_MEMORY_PROPERTY_HOST_COHERENT_BIT, "host-coherent"},
    {VK_MEMORY_PROPERTY_HOST_CACHED_BIT, "host-cached"},
    {VK_MEMORY_PROPERTY_LAZILY_ALLOCATED_BIT, "lazily-allocated"},
    {VK_MEMORY_PROPERTY_PROTECTED_BIT, "protected"},
};

template <size_t N>
std::vector<std::string> flagNames(uint32_t flags, const FlagName (&table)[N]) {
    std::vector<std::string> names;
    for (const auto& entry : table) {
        if ((flags & entry.flag) == entry.flag) {
            names.emplace_back(entry.name);
        }
    }
    return names;
}

std::vector<std::string> stageNames(VkShaderStageFlags flags) {
    std::vector<std::string> names;
    if (flags & VK_SHADER_STAGE_VERTEX_BIT) names.emplace_back("vertex");
    if (flags & VK_SHADER_STAGE_TESSELLATION_CONTROL_BIT) names.emplace_back("tess-control");
    if (flags & VK_SHADER_STAGE_TESSELLATION_EVALUATION_BIT) names.emplace_back("tess-eval");
    if (flags & VK_SHADER_STAGE_GEOMETRY_BIT) names.emplace_back("geometry");
    if (flags & VK_SHADER_STAGE_FRAGMENT_BIT) names.emplace_back("fragment");
    if (flags & VK_SHADER_STAGE_COMPUTE_BIT) names.emplace_back("compute");
    return names;
}

template <size_t N>
std::string joinFlags(uint32_t flags, const FlagName (&table)[N], const char* separator = "|") {
    const auto names = flagNames(flags, table);
    if (names.empty()) return "none";
    std::ostringstream out;
    for (size_t i = 0; i < names.size(); ++i) {
        if (i) out << separator;
        out << names[i];
    }
    return out.str();
}

std::string joinNames(const std::vector<std::string>& names, const char* separator = "|") {
    if (names.empty()) return "none";
    std::ostringstream out;
    for (size_t i = 0; i < names.size(); ++i) {
        if (i) out << separator;
        out << names[i];
    }
    return out.str();
}

const char* deviceTypeName(VkPhysicalDeviceType type) {
    switch (type) {
        case VK_PHYSICAL_DEVICE_TYPE_INTEGRATED_GPU: return "integrated-gpu";
        case VK_PHYSICAL_DEVICE_TYPE_DISCRETE_GPU: return "discrete-gpu";
        case VK_PHYSICAL_DEVICE_TYPE_VIRTUAL_GPU: return "virtual-gpu";
        case VK_PHYSICAL_DEVICE_TYPE_CPU: return "cpu";
        default: return "other";
    }
}

std::string versionString(uint32_t version) {
    std::ostringstream out;
    out << VK_VERSION_MAJOR(version) << '.'
        << VK_VERSION_MINOR(version) << '.'
        << VK_VERSION_PATCH(version);
    return out.str();
}

std::string hexVersion(uint32_t version) {
    std::ostringstream out;
    out << "0x" << std::hex << std::setw(8) << std::setfill('0') << version;
    return out.str();
}

std::string jsonEscape(const std::string& text) {
    std::ostringstream out;
    for (unsigned char c : text) {
        switch (c) {
            case '"': out << "\\\""; break;
            case '\\': out << "\\\\"; break;
            case '\b': out << "\\b"; break;
            case '\f': out << "\\f"; break;
            case '\n': out << "\\n"; break;
            case '\r': out << "\\r"; break;
            case '\t': out << "\\t"; break;
            default:
                if (c < 0x20) {
                    out << "\\u" << std::hex << std::setw(4) << std::setfill('0')
                        << static_cast<unsigned int>(c);
                } else {
                    out << static_cast<char>(c);
                }
        }
    }
    return out.str();
}

std::string jsonStringArray(const std::vector<std::string>& items) {
    std::ostringstream out;
    out << '[';
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) out << ", ";
        out << '"' << jsonEscape(items[i]) << '"';
    }
    out << ']';
    return out.str();
}

template <size_t N>
std::string jsonFlagArray(uint32_t flags, const FlagName (&table)[N]) {
    return jsonStringArray(flagNames(flags, table));
}

struct DeviceInfo {
    VkPhysicalDeviceProperties props{};
    VkPhysicalDeviceSubgroupProperties subgroup{};
    std::vector<VkQueueFamilyProperties> queues;
    VkPhysicalDeviceMemoryProperties memory{};
    std::vector<std::string> extensions;
};

void printUsage(const char* argv0) {
    std::cout << "Pemakaian: " << argv0 << " [--json]\n"
              << "  --json   cetak hasil dalam format JSON\n"
              << "  --help   tampilkan bantuan ini\n";
}

void printHuman(const DeviceInfo& info, uint32_t index, uint32_t instanceApiVersion) {
    const auto& p = info.props;
    const auto& s = info.subgroup;
    std::cout << "Device " << index << ":\n";
    std::cout << "  GPU: " << p.deviceName << "\n";
    std::cout << "  Type: " << deviceTypeName(p.deviceType) << "\n";
    std::cout << "  API version: " << versionString(p.apiVersion)
              << " (diminta " << versionString(instanceApiVersion) << ")\n";
    std::cout << "  Driver version: " << hexVersion(p.driverVersion) << "\n";
    std::cout << "  Subgroup size: " << s.subgroupSize << "\n";
    std::cout << "  Subgroup stages: " << joinNames(stageNames(s.supportedStages)) << "\n";
    std::cout << "  Subgroup operations: " << joinFlags(s.supportedOperations, kSubgroupOps) << "\n";
    std::cout << "  Buffer image granularity: " << p.limits.bufferImageGranularity << "\n";
    std::cout << "  Queue families: " << info.queues.size() << "\n";
    for (size_t i = 0; i < info.queues.size(); ++i) {
        const auto& q = info.queues[i];
        std::cout << "    [" << i << "] count=" << q.queueCount
                  << " flags=" << joinFlags(q.queueFlags, kQueueFlags)
                  << " timestampBits=" << q.timestampValidBits << "\n";
    }
    std::cout << "  Memory heaps: " << info.memory.memoryHeapCount << "\n";
    for (uint32_t i = 0; i < info.memory.memoryHeapCount; ++i) {
        const auto& heap = info.memory.memoryHeaps[i];
        std::cout << "    heap[" << i << "] size="
                  << (static_cast<double>(heap.size) / (1024.0 * 1024.0))
                  << " MiB flags=" << joinFlags(heap.flags, kHeapFlags) << "\n";
    }
    std::cout << "  Memory types: " << info.memory.memoryTypeCount << "\n";
    for (uint32_t i = 0; i < info.memory.memoryTypeCount; ++i) {
        const auto& type = info.memory.memoryTypes[i];
        std::cout << "    type[" << i << "] heap=" << type.heapIndex
                  << " flags=" << joinFlags(type.propertyFlags, kMemoryFlags) << "\n";
    }
    std::cout << "  Extensions: " << info.extensions.size() << "\n";
}

void printJson(const std::vector<DeviceInfo>& devices, uint32_t instanceApiVersion) {
    std::cout << "[\n";
    for (size_t i = 0; i < devices.size(); ++i) {
        const auto& info = devices[i];
        const auto& p = info.props;
        const auto& s = info.subgroup;
        std::cout << "  {\n";
        std::cout << "    \"deviceName\": \"" << jsonEscape(p.deviceName) << "\",\n";
        std::cout << "    \"deviceType\": \"" << deviceTypeName(p.deviceType) << "\",\n";
        std::cout << "    \"apiVersion\": \"" << versionString(p.apiVersion) << "\",\n";
        std::cout << "    \"instanceApiVersion\": \"" << versionString(instanceApiVersion) << "\",\n";
        std::cout << "    \"driverVersion\": \"" << hexVersion(p.driverVersion) << "\",\n";
        std::cout << "    \"subgroupSize\": " << s.subgroupSize << ",\n";
        std::cout << "    \"subgroupStages\": " << jsonStringArray(stageNames(s.supportedStages)) << ",\n";
        std::cout << "    \"subgroupOperations\": "
                  << jsonFlagArray(s.supportedOperations, kSubgroupOps) << ",\n";
        std::cout << "    \"bufferImageGranularity\": " << p.limits.bufferImageGranularity << ",\n";
        std::cout << "    \"queueFamilies\": [\n";
        for (size_t j = 0; j < info.queues.size(); ++j) {
            const auto& q = info.queues[j];
            std::cout << "      {\"queueCount\": " << q.queueCount
                      << ", \"flags\": " << jsonFlagArray(q.queueFlags, kQueueFlags)
                      << ", \"timestampValidBits\": " << q.timestampValidBits
                      << ", \"minImageTransferGranularity\": ["
                      << q.minImageTransferGranularity.width << ", "
                      << q.minImageTransferGranularity.height << ", "
                      << q.minImageTransferGranularity.depth << "]}"
                      << (j + 1 < info.queues.size() ? "," : "") << "\n";
        }
        std::cout << "    ],\n";
        std::cout << "    \"memoryHeaps\": [\n";
        for (uint32_t j = 0; j < info.memory.memoryHeapCount; ++j) {
            const auto& heap = info.memory.memoryHeaps[j];
            std::cout << "      {\"sizeBytes\": " << heap.size
                      << ", \"flags\": " << jsonFlagArray(heap.flags, kHeapFlags) << "}"
                      << (j + 1 < info.memory.memoryHeapCount ? "," : "") << "\n";
        }
        std::cout << "    ],\n";
        std::cout << "    \"memoryTypes\": [\n";
        for (uint32_t j = 0; j < info.memory.memoryTypeCount; ++j) {
            const auto& type = info.memory.memoryTypes[j];
            std::cout << "      {\"heapIndex\": " << type.heapIndex
                      << ", \"flags\": " << jsonFlagArray(type.propertyFlags, kMemoryFlags) << "}"
                      << (j + 1 < info.memory.memoryTypeCount ? "," : "") << "\n";
        }
        std::cout << "    ],\n";
        std::cout << "    \"extensions\": " << jsonStringArray(info.extensions) << "\n";
        std::cout << "  }" << (i + 1 < devices.size() ? "," : "") << "\n";
    }
    std::cout << "]\n";
}

}  // namespace

int main(int argc, char** argv) {
    bool json = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--json") {
            json = true;
        } else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            return 0;
        } else {
            std::cerr << "Argumen tidak dikenal: " << arg << "\n";
            printUsage(argv[0]);
            return 2;
        }
    }

    const uint32_t instanceApiVersion = VK_API_VERSION_1_1;
    VkApplicationInfo appInfo{};
    appInfo.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
    appInfo.pApplicationName = "Turnip-SD685-Probe";
    appInfo.pEngineName = "none";
    appInfo.apiVersion = instanceApiVersion;

    VkInstanceCreateInfo createInfo{};
    createInfo.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
    createInfo.pApplicationInfo = &appInfo;

    VkInstance instance = VK_NULL_HANDLE;
    VkResult result = vkCreateInstance(&createInfo, nullptr, &instance);
    if (result != VK_SUCCESS) {
        std::cerr << "Gagal membuat Vulkan instance (VkResult " << result << ")\n";
        return 1;
    }

    uint32_t deviceCount = 0;
    result = vkEnumeratePhysicalDevices(instance, &deviceCount, nullptr);
    if (result != VK_SUCCESS || deviceCount == 0) {
        std::cerr << "Tidak ada perangkat Vulkan yang ditemukan (VkResult " << result << ")\n";
        vkDestroyInstance(instance, nullptr);
        return 1;
    }

    std::vector<VkPhysicalDevice> devices(deviceCount);
    result = vkEnumeratePhysicalDevices(instance, &deviceCount, devices.data());
    if (result != VK_SUCCESS && result != VK_INCOMPLETE) {
        std::cerr << "Gagal mengenumerasi perangkat Vulkan (VkResult " << result << ")\n";
        vkDestroyInstance(instance, nullptr);
        return 1;
    }
    devices.resize(deviceCount);

    std::vector<DeviceInfo> infos;
    infos.reserve(devices.size());
    for (VkPhysicalDevice device : devices) {
        DeviceInfo info{};
        info.subgroup.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_SUBGROUP_PROPERTIES;

        VkPhysicalDeviceProperties2 props2{};
        props2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
        props2.pNext = &info.subgroup;
        vkGetPhysicalDeviceProperties2(device, &props2);
        info.props = props2.properties;

        uint32_t queueCount = 0;
        vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, nullptr);
        info.queues.resize(queueCount);
        if (queueCount > 0) {
            vkGetPhysicalDeviceQueueFamilyProperties(device, &queueCount, info.queues.data());
            info.queues.resize(queueCount);
        }

        vkGetPhysicalDeviceMemoryProperties(device, &info.memory);

        uint32_t extensionCount = 0;
        vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, nullptr);
        std::vector<VkExtensionProperties> extensions(extensionCount);
        if (extensionCount > 0) {
            result = vkEnumerateDeviceExtensionProperties(device, nullptr, &extensionCount, extensions.data());
            if (result != VK_SUCCESS && result != VK_INCOMPLETE) {
                std::cerr << "Gagal membaca extension perangkat (VkResult " << result << ")\n";
                vkDestroyInstance(instance, nullptr);
                return 1;
            }
            extensions.resize(extensionCount);
        }
        info.extensions.reserve(extensions.size());
        for (const auto& ext : extensions) {
            info.extensions.emplace_back(ext.extensionName);
        }
        infos.push_back(std::move(info));
    }

    if (json) {
        printJson(infos, instanceApiVersion);
    } else {
        for (size_t i = 0; i < infos.size(); ++i) {
            printHuman(infos[i], static_cast<uint32_t>(i), instanceApiVersion);
        }
    }

    vkDestroyInstance(instance, nullptr);
    return 0;
}
