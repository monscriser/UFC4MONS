/* What a shader pair costs on the Ally, without the Ally: compiles SPIR-V with RADV's null device
 * (RADV_FORCE_FAMILY=phoenix) and prints ACO's statistics.
 *   aco_stats [w32] [force32] [robust1] [norobust] [mask] [nodyn] [depth] VS.spv FS.spv     (or one compute CS.spv)
 * w32: no required subgroup size. norobust: robustness2 off. mask: static colour write mask.
 * Build: gcc -O1 -o aco_stats aco_stats.c -lvulkan */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vulkan/vulkan.h>
#define CHECK(x) do { VkResult r_ = (x); if (r_) { printf("%s: %d\n", #x, r_); exit(1); } } while (0)
typedef struct { uint32_t *w; size_t n; } Spv;
static Spv load(const char *p) {
    FILE *f = fopen(p, "rb"); if (!f) { perror(p); exit(1); }
    fseek(f, 0, SEEK_END); long n = ftell(f); rewind(f);
    Spv s = {malloc(n), n / 4}; if (fread(s.w, 1, n, f) != (size_t)n) exit(1); fclose(f); return s;
}
static VkDescriptorSetLayoutBinding binds[512]; static uint32_t nbinds, npush;
/* descriptor bindings from the module's decorations and types */
static void reflect(Spv s, VkShaderStageFlagBits stage) {
    uint32_t bound = s.w[3];
    struct { uint32_t op, a, b, c, binding, has; } *id = calloc(bound, sizeof *id);
    for (size_t i = 5; i < s.n; i += s.w[i] >> 16) {
        uint32_t op = s.w[i] & 0xffff, *w = &s.w[i];
        if (op == 71 && w[2] == 33) { id[w[1]].binding = w[3]; id[w[1]].has = 1; }
        if (op == 25) { id[w[1]].op = 25; id[w[1]].a = w[7]; }              /* image: sampled */
        if (op == 26) id[w[1]].op = 26;                                     /* sampler */
        if (op == 27) { id[w[1]].op = 27; }
        if (op == 30) id[w[1]].op = 30;                                     /* struct */
        if (op == 28) { id[w[1]].op = 28; id[w[1]].a = w[2]; id[w[1]].b = w[3]; } /* array */
        if (op == 43) id[w[2]].c = w[3];                                    /* constant */
        if (op == 32) { id[w[1]].op = 32; id[w[1]].a = w[3]; id[w[1]].b = w[2]; }
        if (op == 59) { id[w[2]].op = 59; id[w[2]].a = w[1]; id[w[2]].b = w[3]; }
    }
    for (uint32_t i = 0; i < bound; ++i) {
        if (id[i].op != 59 || !id[i].has) continue;
        uint32_t t = id[id[i].a].a, count = 1, k;
        if (id[t].op == 28) { count = id[id[t].b].c; t = id[t].a; }
        VkDescriptorType type = id[t].op == 26 ? VK_DESCRIPTOR_TYPE_SAMPLER
            : id[t].op == 27 ? VK_DESCRIPTOR_TYPE_COMBINED_IMAGE_SAMPLER
            : id[t].op == 25 ? (id[t].a == 2 ? VK_DESCRIPTOR_TYPE_STORAGE_IMAGE : VK_DESCRIPTOR_TYPE_SAMPLED_IMAGE)
            : id[i].b == 2 ? VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER : VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;
        for (k = 0; k < nbinds && binds[k].binding != id[i].binding; ++k) {}
        if (k == nbinds) ++nbinds;
        binds[k] = (VkDescriptorSetLayoutBinding){id[i].binding, type, count, stage | binds[k].stageFlags, 0};
        npush += count;
    }
    free(id);
}
int main(int argc, char **argv) {
    int r1 = 0, want32 = 0, w32 = 0, robust = 1, mask = 0, nodyn = 0, depth = 0, i = 1;
    for (; i < argc && !strchr(argv[i], '.'); ++i) {
        w32 |= !strcmp(argv[i], "w32"); robust &= !!strcmp(argv[i], "norobust"); r1 |= !strcmp(argv[i], "robust1");
        want32 |= !strcmp(argv[i], "force32");
        mask |= !strcmp(argv[i], "mask"); nodyn |= !strcmp(argv[i], "nodyn"); depth |= !strcmp(argv[i], "depth");
    }
    int n = argc - i; if (n < 1) return 2;
    Spv s[2]; for (int k = 0; k < n; ++k) s[k] = load(argv[i + k]);
    int cs = n == 1; reflect(s[0], cs ? VK_SHADER_STAGE_COMPUTE_BIT : VK_SHADER_STAGE_VERTEX_BIT);
    if (!cs) { /* a vertex shader variant's bindings follow the pixel shader's: skip the other variants */
        uint32_t vs = nbinds, low = 9999, end = 0;
        for (uint32_t k = 0; k < vs; ++k) if (binds[k].binding < low) low = binds[k].binding;
        reflect(s[1], VK_SHADER_STAGE_FRAGMENT_BIT);
        for (uint32_t k = 0; k < nbinds; ++k) if (binds[k].stageFlags & VK_SHADER_STAGE_FRAGMENT_BIT && binds[k].binding >= end) end = binds[k].binding + 1;
        if (vs && low < end) return 3;
    }
    VkApplicationInfo app = {VK_STRUCTURE_TYPE_APPLICATION_INFO, .apiVersion = VK_API_VERSION_1_3};
    VkInstance in; CHECK(vkCreateInstance(&(VkInstanceCreateInfo){VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO, .pApplicationInfo = &app}, 0, &in));
    uint32_t c = 1; VkPhysicalDevice pd; vkEnumeratePhysicalDevices(in, &c, &pd);
    VkExtensionProperties ex[512]; c = 512; vkEnumerateDeviceExtensionProperties(pd, 0, &c, ex);
    const char *want[] = {"VK_KHR_pipeline_executable_properties", "VK_EXT_robustness2", "VK_EXT_extended_dynamic_state3",
        "VK_EXT_vertex_input_dynamic_state", "VK_KHR_push_descriptor", "VK_EXT_depth_clip_control", "VK_EXT_depth_clip_enable",
        "VK_KHR_fragment_shader_barycentric", "VK_AMD_shader_explicit_vertex_parameter", "VK_AMD_gcn_shader",
        "VK_AMD_shader_trinary_minmax", "VK_AMD_shader_image_load_store_lod", "VK_EXT_shader_stencil_export",
        "VK_EXT_shader_atomic_float", "VK_EXT_shader_atomic_float2", "VK_EXT_shader_demote_to_helper_invocation", "VK_EXT_primitive_topology_list_restart", "VK_EXT_pipeline_robustness"};
    const char *on[64]; uint32_t non = 0;
    for (size_t k = 0; k < sizeof want / sizeof *want; ++k)
        for (uint32_t e = 0; e < c; ++e) if (!strcmp(want[k], ex[e].extensionName)) on[non++] = want[k];
    VkPhysicalDevicePipelineRobustnessFeaturesEXT prf = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_ROBUSTNESS_FEATURES_EXT};
    VkPhysicalDeviceVertexInputDynamicStateFeaturesEXT vi = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VERTEX_INPUT_DYNAMIC_STATE_FEATURES_EXT, &prf};
    VkPhysicalDeviceExtendedDynamicState3FeaturesEXT e3 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTENDED_DYNAMIC_STATE_3_FEATURES_EXT, &vi};
    VkPhysicalDevicePipelineExecutablePropertiesFeaturesKHR pe = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PIPELINE_EXECUTABLE_PROPERTIES_FEATURES_KHR, &e3};
    VkPhysicalDeviceRobustness2FeaturesEXT r2 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ROBUSTNESS_2_FEATURES_EXT, &pe};
    VkPhysicalDeviceVulkan13Features f13 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_3_FEATURES, &r2};
    VkPhysicalDeviceVulkan12Features f12 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_2_FEATURES, &f13};
    VkPhysicalDeviceVulkan11Features f11 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_VULKAN_1_1_FEATURES, &f12};
    VkPhysicalDeviceFeatures2 f2 = {VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2, &f11}; vkGetPhysicalDeviceFeatures2(pd, &f2);
    r2.robustBufferAccess2 = r2.robustImageAccess2 = robust; f2.features.robustBufferAccess = robust; f13.robustImageAccess = robust;
    float prio = 1;
    VkDeviceQueueCreateInfo q = {VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO, .queueCount = 1, .pQueuePriorities = &prio};
    VkDevice d; CHECK(vkCreateDevice(pd, &(VkDeviceCreateInfo){VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO, &f2, .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &q, .enabledExtensionCount = non, .ppEnabledExtensionNames = on}, 0, &d));
    VkDescriptorSetLayout dl; CHECK(vkCreateDescriptorSetLayout(d, &(VkDescriptorSetLayoutCreateInfo){VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO,
        .flags = npush < 32 ? VK_DESCRIPTOR_SET_LAYOUT_CREATE_PUSH_DESCRIPTOR_BIT_KHR : 0, .bindingCount = nbinds, .pBindings = binds}, 0, &dl));
    VkPushConstantRange pr = {cs ? VK_SHADER_STAGE_COMPUTE_BIT : VK_SHADER_STAGE_ALL_GRAPHICS, 0, 256};
    VkPipelineLayout pl; CHECK(vkCreatePipelineLayout(d, &(VkPipelineLayoutCreateInfo){VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = 1, .pSetLayouts = &dl, .pushConstantRangeCount = 1, .pPushConstantRanges = &pr}, 0, &pl));
    VkPipelineShaderStageRequiredSubgroupSizeCreateInfo sg = {VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_REQUIRED_SUBGROUP_SIZE_CREATE_INFO, .requiredSubgroupSize = want32 ? 32 : 64};
    /* robust1: only the chip's own bounds check for storage buffers, as the pipelines may ask for */
    VkPipelineRobustnessCreateInfoEXT prb = {VK_STRUCTURE_TYPE_PIPELINE_ROBUSTNESS_CREATE_INFO_EXT,
        .storageBuffers = VK_PIPELINE_ROBUSTNESS_BUFFER_BEHAVIOR_ROBUST_BUFFER_ACCESS_EXT};
    if (r1) sg.pNext = &prb;
    VkPipelineShaderStageCreateInfo st[2];
    for (int k = 0; k < n; ++k) {
        st[k] = (VkPipelineShaderStageCreateInfo){VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO, w32 ? 0 : &sg,
            .stage = cs ? VK_SHADER_STAGE_COMPUTE_BIT : k ? VK_SHADER_STAGE_FRAGMENT_BIT : VK_SHADER_STAGE_VERTEX_BIT, .pName = "main"};
        CHECK(vkCreateShaderModule(d, &(VkShaderModuleCreateInfo){VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO, .codeSize = s[k].n * 4, .pCode = s[k].w}, 0, &st[k].module));
    }
    VkPipeline p; VkPipelineCreateFlags fl = VK_PIPELINE_CREATE_CAPTURE_STATISTICS_BIT_KHR;
    if (cs) {
        CHECK(vkCreateComputePipelines(d, 0, 1, &(VkComputePipelineCreateInfo){VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO, .flags = fl, .stage = st[0], .layout = pl}, 0, &p));
    } else {
        VkFormat cf = VK_FORMAT_B10G11R11_UFLOAT_PACK32;
        VkPipelineRenderingCreateInfo rc = {VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO, .colorAttachmentCount = depth ? 0 : 1, .pColorAttachmentFormats = &cf, .depthAttachmentFormat = VK_FORMAT_D32_SFLOAT};
        VkPipelineInputAssemblyStateCreateInfo ia = {VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO, .topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST};
        VkPipelineViewportStateCreateInfo vp = {VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO};
        VkPipelineRasterizationStateCreateInfo rs = {VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO, .lineWidth = 1};
        VkPipelineMultisampleStateCreateInfo ms = {VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO, .rasterizationSamples = 1};
        VkPipelineColorBlendAttachmentState ba = {.colorWriteMask = mask ? 7 : 15};
        VkPipelineColorBlendStateCreateInfo cb = {VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO, .attachmentCount = depth ? 0 : 1, .pAttachments = &ba};
        VkDynamicState ds[32] = {VK_DYNAMIC_STATE_VIEWPORT_WITH_COUNT, VK_DYNAMIC_STATE_SCISSOR_WITH_COUNT, VK_DYNAMIC_STATE_BLEND_CONSTANTS,
            VK_DYNAMIC_STATE_DEPTH_TEST_ENABLE, VK_DYNAMIC_STATE_DEPTH_WRITE_ENABLE, VK_DYNAMIC_STATE_DEPTH_COMPARE_OP, VK_DYNAMIC_STATE_DEPTH_BIAS_ENABLE,
            VK_DYNAMIC_STATE_DEPTH_BIAS, VK_DYNAMIC_STATE_STENCIL_TEST_ENABLE, VK_DYNAMIC_STATE_STENCIL_REFERENCE, VK_DYNAMIC_STATE_STENCIL_COMPARE_MASK,
            VK_DYNAMIC_STATE_STENCIL_WRITE_MASK, VK_DYNAMIC_STATE_STENCIL_OP, VK_DYNAMIC_STATE_CULL_MODE, VK_DYNAMIC_STATE_FRONT_FACE,
            VK_DYNAMIC_STATE_RASTERIZER_DISCARD_ENABLE, VK_DYNAMIC_STATE_PRIMITIVE_RESTART_ENABLE, VK_DYNAMIC_STATE_DEPTH_BOUNDS_TEST_ENABLE,
            VK_DYNAMIC_STATE_DEPTH_BOUNDS, VK_DYNAMIC_STATE_VERTEX_INPUT_EXT};
        uint32_t nd = 20; if (!mask && !nodyn) ds[nd++] = VK_DYNAMIC_STATE_COLOR_WRITE_MASK_EXT;
        VkPipelineDynamicStateCreateInfo dy = {VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO, .dynamicStateCount = nd, .pDynamicStates = ds};
        VkPipelineDepthStencilStateCreateInfo dss = {VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO};
        CHECK(vkCreateGraphicsPipelines(d, 0, 1, &(VkGraphicsPipelineCreateInfo){VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO, &rc, .flags = fl, .stageCount = 2, .pStages = st,
            .pInputAssemblyState = &ia, .pViewportState = &vp, .pRasterizationState = &rs, .pMultisampleState = &ms, .pDepthStencilState = &dss, .pColorBlendState = &cb, .pDynamicState = &dy, .layout = pl}, 0, &p));
    }
    PFN_vkGetPipelineExecutablePropertiesKHR gp = (void *)vkGetDeviceProcAddr(d, "vkGetPipelineExecutablePropertiesKHR");
    PFN_vkGetPipelineExecutableStatisticsKHR gs = (void *)vkGetDeviceProcAddr(d, "vkGetPipelineExecutableStatisticsKHR");
    VkPipelineInfoKHR pi = {VK_STRUCTURE_TYPE_PIPELINE_INFO_KHR, .pipeline = p}; c = 0; gp(d, &pi, &c, 0);
    VkPipelineExecutablePropertiesKHR ep[8]; for (int k = 0; k < 8; ++k) ep[k] = (VkPipelineExecutablePropertiesKHR){VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_PROPERTIES_KHR};
    gp(d, &pi, &c, ep);
    for (uint32_t k = 0; k < c; ++k) {
        VkPipelineExecutableInfoKHR ei = {VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_INFO_KHR, .pipeline = p, .executableIndex = k};
        VkPipelineExecutableStatisticKHR es[64]; for (int m = 0; m < 64; ++m) es[m] = (VkPipelineExecutableStatisticKHR){VK_STRUCTURE_TYPE_PIPELINE_EXECUTABLE_STATISTIC_KHR};
        uint32_t m = 64; gs(d, &ei, &m, es); printf("%s sg%u", ep[k].name, ep[k].subgroupSize);
        for (uint32_t t = 0; t < m; ++t) printf("|%s=%llu", es[t].name, (unsigned long long)es[t].value.u64);
        puts("");
    }
    return 0;
}
