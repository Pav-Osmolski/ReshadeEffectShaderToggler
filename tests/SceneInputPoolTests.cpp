#include "SceneInputPoolPolicy.h"
#include "SceneInputSync.h"
#include <array>
#include <cstdio>
#include <stdexcept>

using namespace Rendering;
static void Check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
static void TestBackBufferLifetime() {
    SceneBackBuffers buffers;
    int chainA{}, chainB{};
    buffers.Replace(&chainA, {10, 11, 12});
    buffers.Replace(&chainB, {13});
    std::array<SceneImageLifetime, 3> images;
    std::array<int, 32> recordings{};
    for (size_t i = 0; i < recordings.size(); ++i) {
        const auto index = i % images.size();
        const auto handle = 10 + index;
        auto token = buffers.Match(buffers.Find(handle), handle);
        Check(token != nullptr, "Back buffer not recognised");
        auto& image = images[index];
        if (i < images.size()) image.destination = token;
        Check(image.Matches(token) && image.CanAcquire(&recordings[i]), "Matching recording refused");
        image.Acquire(&recordings[i], &recordings[i]);
        Check(!image.Matches({}) && !image.Matches(buffers.Find(13)), "Unverified target shared storage");
        Check(!image.Matches(buffers.Find(10 + ((index + 1) % 3))), "Different swap index shared storage");
    }
    auto bound = buffers.Find(10);
    Check(!buffers.Match(bound, 11) && !buffers.Match({}, 10), "Changed or absent RTV accepted");
    buffers.Replace(&chainA, {});
    Check(!buffers.Find(10) && buffers.Find(13), "Swap-chain removal leaked across devices or chains");
    buffers.Replace(&chainA, {10, 11, 12});
    Check(!buffers.Match(bound, 10) && !images[0].Matches(buffers.Find(10)), "Resize reused stale handle");
    buffers.Replace(&chainB, {10});
    Check(!buffers.Find(10), "Ambiguous identity accepted");
    images[0].Retire(&recordings[0], false, {});
    images[0].Retire(&recordings[3], true, {});
    Check(!images[0].CanAcquire(&recordings[6]), "Failed retirement quarantine lost");
    SceneImageLifetime fallback;
    fallback.Acquire(&chainA, &chainA);
    Check(!fallback.CanAcquire(&chainB) && !fallback.Matches(bound), "Exclusive fallback was shared");
    fallback.Retire(&chainA, true, {});
    Check(fallback.CanAcquire(&chainB), "Exclusive retirement failed");
    std::puts("Back-buffer policy passed: 32 recordings, three pairs, changed RTV, resize, ambiguous handles, quarantine and fallback.");
}

int main() {
    try {
        TestBackBufferLifetime();
        const uint64_t pair = 3818ull * 1600 * 20; // Reported resolution's texel payload; production queries native heap sizes.
        const SceneMemoryBudget roomy{8ull * 1024 * SceneMiB, 3ull * 1024 * SceneMiB, true};
        const auto limit = ScenePoolByteLimit(true, pair, roomy);
        Check(limit >= pair * 8, "Reported resolution cannot support eight active images");
        std::array<SceneInputOwnership, 8> images;
        std::array<int, 9> recordings{};
        uint64_t used = 0;
        for (size_t i = 0; i < images.size(); ++i) {
            for (size_t j = 0; j < i; ++j)
                Check(!images[j].CanAcquire(&recordings[i]), "Another active recording's image was shared");
            Check(!SceneAllocationRejection(true, i, used, pair, limit, roomy), "Allocation rejected before eighth recording");
            images[i].Acquire(&recordings[i], &recordings[i]);
            used += pair;
        }
        Check(SceneAllocationRejection(true, 8, used, pair, limit, roomy) != nullptr, "Ninth active image exceeds count bound");
        for (const auto& image : images)
            Check(!image.CanAcquire(&recordings[8]), "Ninth recording stole a live image");
        images[3].Retire(&recordings[3], true, {});
        Check(images[3].CanAcquire(&recordings[8]), "Retired image cannot satisfy ninth recording");
        images[3].Acquire(&recordings[8], &recordings[8]);
        Check(!images[3].CanAcquire(&recordings[3]), "Old owner can take image back");

        Check(ScenePoolByteLimit(true, pair, {}) == 512 * SceneMiB, "Unknown budget enabled unchecked growth");
        Check(SceneAllocationRejection(true, 4, 4 * pair, pair, 512 * SceneMiB, {}) != nullptr,
              "Baseline test does not reproduce Preview 5 exhaustion");
        Check(ScenePoolByteLimit(false, pair, roomy) == 256 * SceneMiB, "Regular scene budget changed");
        Check(ScenePoolByteLimit(true, UINT64_MAX, roomy) == 1536 * SceneMiB, "Large target overflowed the hard cap");
        const SceneMemoryBudget smallBudget{1024 * SceneMiB, 0, true};
        Check(ScenePoolByteLimit(true, pair, smallBudget) == 256 * SceneMiB, "Quarter-budget cap ignored");
        const SceneMemoryBudget tight{8ull * 1024 * SceneMiB, 8ull * 1024 * SceneMiB - pair, true};
        Check(SceneAllocationRejection(true, 4, 4 * pair, pair, limit, tight) != nullptr, "Half-headroom reserve ignored");
        const SceneMemoryBudget over{1024 * SceneMiB, 1024 * SceneMiB + 1, true};
        Check(SceneAllocationRejection(true, 0, 0, 1, limit, over) != nullptr, "Over-budget usage underflowed");
        Check(SceneAllocationRejection(false, 0, UINT64_MAX, pair, limit, roomy) != nullptr, "Pool byte overflow accepted");

        Check(ClassifySceneImage(true, true, false, false) == SceneImageAvailability::available, "Idle compatible image unavailable");
        Check(ClassifySceneImage(true, true, true, true) == SceneImageAvailability::available, "Sequential reuse blocked");
        Check(ClassifySceneImage(true, true, true, false) == SceneImageAvailability::active, "Active ownership misclassified");
        Check(ClassifySceneImage(false, true, false, false) == SceneImageAvailability::incompatible, "Old format/size image misclassified");
        Check(ClassifySceneImage(true, false, false, false) == SceneImageAvailability::unsafe, "Failed retirement treated as available");
        std::puts("Eight simultaneously active recordings, Preview 5 exhaustion, safe retirement, memory bounds and image classification passed.");
        return 0;
    } catch (const std::exception& error) {
        std::fprintf(stderr, "%s\n", error.what()); return 1;
    }
}

