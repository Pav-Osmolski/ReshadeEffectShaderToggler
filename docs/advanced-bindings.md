# Advanced targets and bindings

Start with [Automatic Scene Colour](automatic-scene-colour.md) for ordinary scene-effect placement on a supported backend. Manual destination, texture-binding and constant-binding controls are for configurations that need a specific game resource or effect input.

## Manual render targets and SRVs

With Auto disabled, a group can use its configured destination and target/SRV selection. The correct index, shader stage, slot or descriptor depends on the game's bindings at the matched draw. A resource that looks like scene colour may instead be a history surface, partial buffer or unrelated pass.

Auto retains these settings but ignores them while active. Turning Auto off does not make an unsafe target legal: manual Vulkan rendering skips active render passes and targets without the required transfer-source support. D3D12 also retains native-render-pass guards.

## Texture bindings

The **Texture bindings** tab can expose or copy a selected target/binding for effects that are designed to consume it. Configure the expected resource and required effect semantics together. Copying a texture is separate from selecting Auto's live scene target; an Auto test does not certify every manually copied binding path.

Topology, typed format, resource state and lifetime still matter. On Vulkan, copied bindings need their own safe-boundary validation. Do not infer universal support from a successful hunting preview.

### Warframe motion texture

In the saved 3824Ã—1600 D3D12 TAA capture, draw 5902 uses pixel shader `0x4ee80dd6`. Its pixel SRV table starts at heap index 3100 in root parameter 0. Entry 3103 points to the full-resolution `R16G16_FLOAT` texture 3020. The shader samples both channels, adjusts the vertical component by a signed 1/1024 bias and applies two scale factors before subtracting the result from the sample position. It can also fall back to matrix reprojection. The adjacent texture at binding 4 is sampled at the reprojected position.

To inspect this candidate on the experimental branch, enable **Track descriptors**, save and restart. Use a separate binding group for that shader. In **Texture bindings**, enable **Texture binding enabled**, choose **Shader Resource View**, **PIXEL**, **Slot 0**, **Binding 3** and the exact **Texture semantic** declared by the consuming effect. For example, `texture2D MotionTex : MOTION;` expects `MOTION`. Leave **Hide marked shaders** off. Keep the source shader and the later HDR compositor in separate groups.

This identifies a raw texture in one capture. Verify the resource is still readable when the effect runs and check vector directions and scaling during camera and object movement. REST does not decode the game-specific bias, reconstruct camera motion or convert units. Hashes and slots may change with game updates and upscalers. The D3D12 selector now leaves a missing SRV unmatched instead of clamping to a neighbour. Modern uses retained descriptor metadata. Legacy relies on the SDK view and lacks Modern's private scene-input path.

## Constant bindings

The **Constant bindings** controls select the shader stage and constant/push binding to extract. These are advanced game/effect-specific inputs, not automatic depth or camera detection. Choose a copy/hook method appropriate to the supported game path and verify it with the consuming effect.

The FFXIV constant-copy hook is x64-only. Legacy's older SDK has additional Vulkan buffer-descriptor limitations and retains conservative fallbacks where offsets cannot be restored reliably.

## Validate incrementally

Use a separate inactive cloned group, enable only the required effect chain, and change one destination/binding at a time. Check preview/diagnostic reasons, compare a moving scene, then test resizing and group toggles before saving. Keep a known-good config.

For source-level behaviour and test limits, see [technical reference](reference.md). For missing effects or crashes, use [troubleshooting](troubleshooting.md).
