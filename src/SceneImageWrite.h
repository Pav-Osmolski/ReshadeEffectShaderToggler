#pragma once
#include <reshade_api.hpp>

namespace Rendering {
// A closed D3D12 list can run zero, one or many times. Both freshly allocated
// and previously used images must enter and leave each write in the same state.
inline constexpr auto SceneImageIdle = reshade::api::resource_usage::shader_resource;

template<class CommandList>
class SceneImageWrite {
    CommandList& commands;
    reshade::api::resource image;
  public:
    SceneImageWrite(CommandList& cmd, reshade::api::resource target) : commands(cmd), image(target) {
        commands.barrier(image, SceneImageIdle, reshade::api::resource_usage::render_target);
    }
    SceneImageWrite(const SceneImageWrite&) = delete;
    SceneImageWrite& operator=(const SceneImageWrite&) = delete;
    ~SceneImageWrite() {
        commands.barrier(image, reshade::api::resource_usage::render_target, SceneImageIdle);
    }
};
}
