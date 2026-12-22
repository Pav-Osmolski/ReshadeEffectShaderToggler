# Warframe HDR development

This feature branch contains experimental issue #22 work. It is not a stable release or a confirmed fix for the remaining flicker.

## Branches

- Modern: `feature/scene-input-and-backend-support`, synchronized with `main`.
- Legacy: `feature/legacy-scene-input-and-backend-support`, synchronized with `main` through the matching maintained `legacy/reshade-5.x` implementation. Keep its ReShade 5.8 SDK, compatibility adapters and Legacy release routing.
- The full histories of `diagnose/hdr-preview-22` and `diagnose/legacy-hdr-preview-22` are already ancestors of the corresponding feature branches. Those diagnostic branches are retired; continue development only on these two feature branches.

The November 2026 consolidation includes the stable D3D9 lifecycle fixes, Vulkan safety and scene-transfer preference, documentation site, and explicit release-archive naming. It preserves descriptor tracking and producer tracing on both lines, plus the Modern-only private scene-input images, compositor split and native scene-input regressions. Legacy remains the diagnostic counterpart; it does not gain Modern scene-input processing through this synchronization. Stable Vulkan behaviour and experimental D3D12 resource ownership remain separate paths.

## Modern HDR back-buffer test

The experimental Modern add-on now reuses one private scene/alpha pair per verified HDR10 back buffer. This targets the eight-active-pair failure without increasing memory limits. It requires the existing opt-in Warframe split. Legacy remains a diagnostic build.

1. Back up the current add-on and INI, then exit Warframe. Sign in to GitHub, download the Modern Actions artifact and extract the inner REST-test ZIP. Replace just `ReshadeEffectShaderToggler.addon64`. Keep the existing `REST-DXC` files, [split settings and shader selection](scene-input-preview-4.md#test).
2. Start with native HDR, D3D12 and the resolution and AA mode where flicker was easiest to reproduce. Leave RenoDX off. Enable only **REST_SceneBoundaryCheck** in ReShade and the group. Finish hunting, close the overlays, move the camera with motion blur enabled and open and close the ESC menu.
3. Check for a stable tint behind the HUD. Open **Copy preview diagnostics** and check **Warframe back-buffer pairs**, **back-buffer reuses**, **unverified target fallbacks**, **pool pressure skips** and **Last pool skip** if present. Reuses should increase as the same buffers return. Zero reuses with increasing fallbacks means the new path could not verify the destination.
4. If stable, try a normal technique on its own. A diagnostics snapshot with the resolution and AA mode is useful even on success. No new RenderDoc capture is needed. To revert, exit the game and restore the backed-up add-on and INI.

## Original blocker and investigation

The reporter's captured failure is `Scene input: active image capacity reached`. A local native D3D12 test reproduces exhaustion even after GPU completion: valid closed recordings still own their image pairs and may legally be submitted again. Red entries in a shader-hunting collection do not establish the cause of this captured capacity failure.

Do not increase the pool again or release recording-owned resources merely because a fence completed. Neither resolves safe resubmission. The [lifetime investigation](scene-input-lifetime-investigation.md) records the reproduction and replacement acceptance criteria.

The December 2026 sync includes Modern v1.7.8.680 and Legacy v1.6.12.580, including controller bindings and shutdown tracking fixes. Modern creates its private scene and alpha images shader-readable and restores that state after every write, including failed attempts. No state now depends on whether a previous list ran. The eight-image limit remains in the live renderer.

The [standalone tests](scene-submission-prototype.md) now cover intact batches and independent queues. The new [destination-based path](scene-input-lifetime-investigation.md#warframe-back-buffer-reuse) avoids queue selection for verified Warframe draws. Live validation with actual ReShade effects is pending. See also the [motion texture investigation](advanced-bindings.md#warframe-motion-texture).

No additional reporter capture is needed for the established capacity failure. Do not publish a new testing build solely for this branch synchronization.

## Validation

Run `scripts/test-rendering-safety.ps1` (including scene-input SDK/native tests and maintained-backend regressions), the Python packaging/routing tests, workflow validation and complete x64/x86 CI builds on both feature branches. Use `workflow_dispatch` on each feature branch; do not tag or merge this experimental work into a stable branch.

## Sharing a future reporter candidate

Use a successful Actions build from the appropriate feature branch, not a GitHub pre-release or a stable tag. The workflow uploads `REST-Experimental-Modern-<full-commit>` / `REST-Experimental-Legacy-<full-commit>` and includes a direct artifact link and installation notes in its run summary. Artifacts are retained for up to 90 days. They remain accessible to signed-in GitHub users who can read this public repository; they are not private downloads, but do not appear on the Releases page.

Link the exact successful run and its specific artifact in issue #22, with the commit, the intended behavioural change, focused test steps, and a rollback to the previously tested build. The artifact is an outer ZIP containing the `REST-test-<version>-<commit>.zip` and checksum files. Extract both levels. Do not link a moving branch/latest download or a temporary storage URL. Reruns/replacements need a new link; do not overwrite existing evidence.

Only ask for testing when a change reaches the live add-on. The back-buffer policy is integrated in Modern. The standalone queue submission bridge remains separate.
