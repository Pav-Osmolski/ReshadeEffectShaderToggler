#pragma once

#include "CDataFile.h"
#include "ProducerTrace.h"
#include "SceneBackBuffers.h"
#include "ControllerInput.h"
#include "VulkanBoundaryTrace.h"
#include "EffectData.h"
#include "ToggleGroup.h"
#include "reshade.hpp"
#include <chrono>
#include <shared_mutex>
#include <mutex>
#include <tuple>
#include <unordered_map>
#include <vector>
namespace Rendering { struct SceneInputLease; class SceneInputPool; struct WarframeSplitPipeline; }

struct __declspec(novtable) ResourceRenderData final {
    constexpr ResourceRenderData()
      : group(nullptr)
      , invocationLocation(0)
      , resource({ 0 })
      , format(reshade::api::format::unknown) {}
    constexpr ResourceRenderData(ShaderToggler::ToggleGroup* g, uint64_t i, reshade::api::resource r, reshade::api::format f)
      : group(g)
      , invocationLocation(i)
      , resource(r)
      , format(f) {}

    ShaderToggler::ToggleGroup* group;
    uint64_t invocationLocation;
    reshade::api::resource resource;
    reshade::api::format format;
};

using effect_queue = std::unordered_map<EffectData*, ResourceRenderData>;
using binding_queue = std::unordered_map<ShaderToggler::ToggleGroup*, ResourceRenderData>;

struct __declspec(novtable) ShaderData final {
    uint32_t activeShaderHash = -1;
    binding_queue bindingsToUpdate;
    std::unordered_set<ShaderToggler::ToggleGroup*> constantBuffersToUpdate;
    effect_queue techniquesToRender;
    std::unordered_set<ShaderToggler::ToggleGroup*> srvToUpdate;
    std::vector<ShaderToggler::ToggleGroup*> blockedShaderGroups;
    uint32_t id = 0;

    ShaderData(uint32_t _id)
      : id(_id) {}

    void Reset() {
        activeShaderHash = -1;
        bindingsToUpdate.clear();
        constantBuffersToUpdate.clear();
        techniquesToRender.clear();
        srvToUpdate.clear();
        blockedShaderGroups.clear();
    }
};

struct __declspec(uuid("222F7169-3C09-40DB-9BC9-EC53842CE537")) CommandListDataContainer {
    Rendering::ProducerTrace producerTrace;
    uint64_t commandQueue = 0;
    bool vulkanAutoInjectionActive = false;
    uint32_t vulkanTraceLastPixelHash = 0;
    bool vulkanInsideRenderPass = false;
    bool vulkanRenderPassEndPending = false;
    bool vulkanRenderPassSuspends = false;
    bool d3d12InsideRenderPass = false;
    std::vector<std::shared_ptr<Rendering::SceneInputLease>> sceneInputLeases;
    std::shared_ptr<Rendering::SceneInputLease> sceneInputPending;
    ShaderToggler::ToggleGroup* sceneInputGroup = nullptr; // Only until the immediate replacement draw.
    bool sceneInputPatched = false;
    bool sceneInputAllowed = false;
    Rendering::SceneDestination warframeTarget;
    bool warframeSplitDraw = false;
    uint32_t warframeFirstVertex = 0;
    uint32_t warframeFirstInstance = 0;
    bool sceneInputTainted = false;
    ShaderData ps{ 0 };
    ShaderData vs{ 1 };
    ShaderData cs{ 2 };

    void Reset() {
        sceneInputTainted = false;
        sceneInputAllowed = false;
        warframeTarget.reset();
        warframeSplitDraw = false;
        sceneInputGroup = nullptr;
        producerTrace.Reset();
        ps.Reset();
        vs.Reset();
        cs.Reset();

        commandQueue = 0;
        vulkanAutoInjectionActive = false;
        vulkanInsideRenderPass = false;
        vulkanRenderPassEndPending = false;
        vulkanRenderPassSuspends = false;
        d3d12InsideRenderPass = false;
    }
};

struct __declspec(novtable) TextureBindingData final {
    reshade::api::resource res;
    reshade::api::format format;
    reshade::api::resource_view srv;
    reshade::api::resource_view rtv;
    uint32_t width;
    uint32_t height;
    uint16_t levels;
    bool enabled_reset_on_miss;
    bool copy;
    bool reset = false;
};

struct __declspec(novtable) HuntPreview final {
    reshade::api::resource target = reshade::api::resource{ 0 };
    bool matched = false;
    uint64_t target_invocation_location = 0;
    uint32_t width = 0;
    uint32_t height = 0;
    reshade::api::format format = reshade::api::format::unknown;
    reshade::api::format view_format = reshade::api::format::unknown;
    reshade::api::resource_desc target_desc;
    bool recreate_preview = false;
    reshade::api::command_list* tracked_command_list = nullptr;

    // Vulkan hunting cannot copy from the target inside the active render pass.
    // Record the candidate at the suppressed draw and consume it at the next safe
    // render-pass boundary on the same command list.
    bool vulkan_capture_pending = false;
    reshade::api::command_list* vulkan_command_list = nullptr;
    uint32_t hunted_shader_hash = 0;
    uint32_t hunted_stage = 0;
    std::string status;
    std::string target_selection;
    std::string capture_timing;
    std::string capture_path;
    std::string bound_targets;
    std::string bound_inputs;
    size_t input_scan_remaining = 1024;

    void Reset() {
        matched = false;
        target = reshade::api::resource{ 0 };
        target_invocation_location = 0;
        width = 0;
        height = 0;
        format = reshade::api::format::unknown;
        view_format = reshade::api::format::unknown;
        recreate_preview = false;
        tracked_command_list = nullptr;
        vulkan_capture_pending = false;
        vulkan_command_list = nullptr;
        hunted_shader_hash = 0;
        hunted_stage = 0;
        status.clear();
        target_selection.clear();
        capture_timing.clear();
        capture_path.clear();
        bound_targets.clear();
        bound_inputs.clear();
        input_scan_remaining = 1024;
    }
};

struct TechniqueUIEntry {
    std::string name;
    std::string upperName;
    EffectData* effect = nullptr;
};

struct __declspec(novtable) SpecialEffect final {
    std::string name;
    reshade::api::effect_technique technique;
};

enum SpecialEffects : uint32_t { REST_TONEMAP_TO_SDR = 0, REST_TONEMAP_TO_HDR, REST_FLIP, REST_NOOP, REST_EFFECTS_COUNT };

struct __declspec(novtable) CustomShaderInstance final {
    reshade::api::pipeline pipeline = { 0 };
    reshade::api::pipeline_layout pipelineLayout = { 0 };
    reshade::api::sampler pipelineSampler = { 0 };
};

struct __declspec(novtable) CustomShader final {
    CustomShaderInstance copyPipeline;
    CustomShaderInstance alphaPreservingCopyPipeline;
    std::unordered_map<uint32_t, CustomShaderInstance> sceneFormatPipelines;
    std::unordered_map<uint32_t, CustomShaderInstance> copyFormatPipelines;
    std::unordered_map<uint32_t, CustomShaderInstance> alphaFormatPipelines;
    std::mutex pipelineMutex;

    reshade::api::resource fullscreenQuadVertexBuffer = { 0 };
};

struct __declspec(novtable) ResouceManagerData final {
    reshade::api::resource preview_res[2] = { { 0 }, { 0 } };
    reshade::api::resource_view preview_rtv[2] = { { 0 }, { 0 } };
    reshade::api::resource_view preview_srv[2] = { { 0 }, { 0 } };

    reshade::api::resource dummy_res = { 0 };
    reshade::api::resource_view dummy_rtv = { 0 };
};

struct __declspec(novtable) BindingManagerData final {
    reshade::api::resource empty_res = { 0 };
    reshade::api::resource_view empty_srv = { 0 };
    reshade::api::resource_view empty_rtv = { 0 };
};

struct __declspec(uuid("C63E95B1-4E2F-46D6-A276-E8B4612C069A")) DeviceDataContainer {
    Rendering::SceneBackBuffers warframeBuffers;
    std::shared_ptr<Rendering::SceneInputPool> sceneInputPool;
    std::atomic_bool sceneInputAttempted{false};
    std::mutex scenePipelineMutex;
    std::unordered_set<uint64_t> supportedSceneInputPipelines;
    std::unordered_map<uint64_t, std::shared_ptr<Rendering::WarframeSplitPipeline>> warframePipelines;
    reshade::api::effect_runtime* current_runtime = nullptr;
    std::atomic_bool rendered_effects = false;
    std::shared_mutex binding_mutex;
    std::shared_mutex render_mutex;
    std::unordered_set<const ShaderToggler::ToggleGroup*> bindingsUpdated;
    std::unordered_set<const ShaderToggler::ToggleGroup*> constantsUpdated;
    std::unordered_set<const ShaderToggler::ToggleGroup*> srvUpdated;
    VulkanBoundaryTrace vulkanBoundaryTrace;
    effect_queue vulkanAutoPendingEffects;
    std::atomic_bool vulkanAutoWorkPending{ false };
    std::atomic_bool vulkanPreviewWorkPending{ false };
    std::mutex queueMutex;
    std::vector<reshade::api::command_queue*> queues;
    std::recursive_mutex previewMutex;
    std::atomic_bool traceProducers{false};
    std::atomic<uint64_t> producerGeneration{1};
    HuntPreview huntPreview;
    CustomShader customShader;
    ResouceManagerData resourceManagerData;
    BindingManagerData bindingManagerData;
};

struct __declspec(uuid("838BAF1D-95C0-4A7E-A517-052642879986")) RuntimeDataContainer {
    ShaderToggler::ControllerInput controllers;
    std::shared_mutex technique_mutex;
    std::unordered_map<std::string, EffectData> allTechniques;
    std::unordered_set<EffectData*> allEnabledTechniques;
    std::vector<EffectData*> allSortedTechniques;
    std::vector<TechniqueUIEntry> techniqueUiCache;

    SpecialEffect specialEffects[4] = {
        SpecialEffect{ "REST_TONEMAP_TO_SDR", reshade::api::effect_technique{ 0 } },
        SpecialEffect{ "REST_TONEMAP_TO_HDR", reshade::api::effect_technique{ 0 } },
        SpecialEffect{ "REST_FLIP", reshade::api::effect_technique{ 0 } },
        SpecialEffect{ "REST_NOOP", reshade::api::effect_technique{ 0 } },
    };
    int32_t previousEnableCount = 0;
};
