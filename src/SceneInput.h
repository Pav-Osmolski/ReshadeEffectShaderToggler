#pragma once
#include "GlobalResourceView.h"
#include "SceneInputSync.h"
#include "SceneImageWrite.h"
#include <memory>
#include <string>
#include <vector>

namespace Rendering {
struct WarframeSplitPipeline;
struct SceneInputStorage;
struct SceneInputLease {
    reshade::api::device* device = nullptr;
    reshade::api::resource texture = { 0 };
    std::shared_ptr<GlobalResourceView> views;
    reshade::api::resource alpha = {0};
    std::shared_ptr<GlobalResourceView> alphaViews;
    std::shared_ptr<WarframeSplitPipeline> split;
    std::shared_ptr<SceneInputStorage> storage;
    std::vector<SceneTicket> dependencies;
    std::vector<reshade::api::descriptor_table> tables;
    uint32_t width = 0, height = 0;
    reshade::api::format format = reshade::api::format::unknown;
    void Dispose();
    ~SceneInputLease() { Dispose(); }
};
class SceneInputPool;
void TrackSceneBackBuffers(reshade::api::swapchain*, bool initialize);
void RefreshSceneInputDescriptors(reshade::api::command_list*);

// These functions operate only on D3D12. They do not transition or write the
// game's input, and never update a descriptor in a game-owned heap.
std::shared_ptr<SceneInputLease> PrepareSceneInput(reshade::api::command_list*,
                                                   uint32_t slot,
                                                   uint32_t index,
                                                   reshade::api::resource_view& source,
                                                   const char*& status);
void BindSceneInput(reshade::api::command_list*);
void RecordWarframeSplitScene(reshade::api::command_list*, SceneInputLease&);
void RestoreSceneInput(reshade::api::command_list*);
void RetireSceneInputs(reshade::api::command_list*);
void WaitForSceneInputs(reshade::api::command_queue*, reshade::api::command_list*);
void ForgetSceneInputQueue(reshade::api::command_queue*);
std::string SceneInputPoolDiagnostics(reshade::api::device*);
void DisposeSceneInputs(reshade::api::device*);
void SceneInputSecondary(reshade::api::command_list*, reshade::api::command_list*);
}
