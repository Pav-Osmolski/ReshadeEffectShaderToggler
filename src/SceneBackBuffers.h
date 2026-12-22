#pragma once

#include <algorithm>
#include <cstdint>
#include <memory>
#include <mutex>
#include <shared_mutex>
#include <vector>

namespace Rendering {
// One identity per back buffer per swap-chain generation. This is deliberately
// not a COM reference: retained recordings must not prevent ResizeBuffers.
struct SceneBackBuffer {
    const void* chain;
    uint64_t resource;
};
using SceneDestination = std::shared_ptr<const SceneBackBuffer>;

class SceneBackBuffers {
    mutable std::shared_mutex mutex;
    std::vector<SceneDestination> live;
  public:
    void Replace(const void* chain, const std::vector<uint64_t>& resources) {
        std::unique_lock lock(mutex);
        live.erase(std::remove_if(live.begin(), live.end(), [chain](const auto& b) {
            return b->chain == chain;
        }), live.end());
        for (auto handle : resources)
            if (chain && handle)
                live.push_back(std::make_shared<SceneBackBuffer>(SceneBackBuffer{chain, handle}));
    }

    SceneDestination Find(uint64_t resource) const {
        std::shared_lock lock(mutex);
        SceneDestination found;
        for (const auto& b : live) {
            if (b->resource != resource) continue;
            if (found) return {}; // Ambiguous ownership.
            found = b;
        }
        return found;
    }

    SceneDestination Match(const SceneDestination& bound, uint64_t current) const {
        return bound && bound->resource == current && Find(current) == bound ? bound : nullptr;
    }
};
}
