# Old 2DS software-video port investigation

Status: source-level feasibility study. No Old 2DS binary is produced by this document.

## New evidence: software H.264 is possible, but only at a much smaller stream size

The public GPL-3.0 project [PotatoStream](https://github.com/PainDe0Mie/PotatoStream) supports Old 3DS/2DS by using a software FFmpeg H.264 decoder, ARMv6/VFP optimizations, frame skipping, and the 3DS Y2R unit for YUV-to-RGB conversion. Its documented default Old-model profile is 320x192 at 20 FPS; it also documents lower-performance tradeoffs for larger profiles. This disproves the earlier broad assumption that software H.264 is inherently impossible on Old 2DS.

The relevant reference implementation files inspected on its `n3ds-main` branch are:

- `src/video/potato_sw_video.cpp`: FFmpeg decode-unit handling, output queueing, frame timing, and asynchronous presentation.
- `src/video/n3ds_video_soft.cpp`: software decoder and Y2R conversion path.
- `3ds/build-ffmpeg.sh`: ARMv6/VFP FFmpeg build configuration.
- `src/video/n3ds_video_mvd.cpp`: New-model MVD path and explicit New 3DS hardware check.

Kasumi is also GPL-3.0, so a port may be license-compatible, provided the required notices, corresponding source, and third-party licence obligations are preserved. Do not copy code without carrying its notices and checking the exact files' licences.

## The more serious Kasumi-specific blocker: the stream resolution

Kasumi's current `source/stream_profile.c` requests 960x544 (the server has been observed to send 960x540). Its own comments record that requesting 800x480 caused NVIDIA to substitute 1280x800. The current GFN path therefore does not have evidence that it can obtain PotatoStream's small 320x192 / 20 FPS profile.

This matters more than simply having an H.264 decoder: 960x540 contains about 8.4 times as many pixels per frame as 320x192, and Kasumi currently targets 30 FPS. A software decoder that works for PotatoStream's small Sunshine stream cannot be assumed to keep up with Kasumi's larger GFN stream. The server-side resolution negotiation must be proven first.

Kasumi already has a diagnostic resolution-probe mechanism in `source/main.c`: it reads `sdmc:/3ds/kasumi/probe.txt`, requests each listed size, and records the actual dimensions reported by the stream in `probe-results.txt`. This is the safest next experiment because it can establish whether GFN honours a small requested size before any large decoder port is attempted.

## Port architecture if the server accepts a small stream

1. **Keep the New 3DS MVD backend unchanged.** Do not remove the New-model guard from `plat_model_supported()` until a separate old-model backend is selected safely.
2. **Separate the video API from its MVD implementation.** The current public interface is named `mvd_video_*` in `include/mvd_video.h`, but is consumed by transport and rendering code. Introduce a backend-neutral interface or a carefully isolated compile-time dispatch so render/transport do not depend on MVD internals.
3. **Add an Old-model FFmpeg backend.** Port the minimum required H.264 decoder configuration from the PotatoStream approach, built for ARMv6K/VFP rather than NEON. Keep all FFmpeg configuration, patches, and licence notices in source control.
4. **Use Y2R for colour conversion.** The Old 2DS has the Y2R conversion service even though it lacks New-model MVD. Confirm alignment, stride, cache flushes, and BT.601/BT.709 colour handling against real output.
5. **Use an Old-model stream profile only if GFN supports it.** Start conservatively around 320x192 / 20 FPS; do not silently claim 960x540 is viable.
6. **Rework thread placement.** Kasumi currently defines `PLAT_CORE_MEDIA = 2`, which is a New-model scheduling assumption. Old hardware needs a valid core assignment and careful CPU budgeting for decode, networking, audio, and presentation.
7. **Measure on physical Old 2DS.** Record decode time, frame drops, queue age, audio delay, and stability over a sustained session. An emulator or a successful compile is not proof of usable performance.

## Decision gate

- If GFN can be made to send a small stream and the decoder stays within the frame budget, continue the Old 2DS backend.
- If GFN insists on 960x540 or larger, stop the full-streaming port rather than shipping a build that opens but cannot play. A separate menu-only build would not meet the goal of cloud gaming.

## Additional Old-model packaging and runtime gates

A diagnostic CIA cannot be made by merely removing the model check:

- `resources/app.rsf` currently requests the New-model extended memory mode (124 MB), 804 MHz CPU speed, L2 cache, and the MVD service dependency. An Old 2DS diagnostic package needs a separate RSF profile that stays within the Old-model memory/CPU limits and does not request MVD.
- `Makefile` currently marks the CIA SMDH as `new3ds`; the diagnostic target must omit that flag and use its own product code/title ID so it cannot overwrite the normal Kasumi installation.
- `include/platform.h` pins the media thread to core 2. Old 2DS only has the main core plus one additional application core, so the diagnostic build needs an Old-model core assignment (core 1), then the final decoder port must budget both cores carefully.
- `source/webrtc_transport.c` treats the absence of decoded frames for 10 seconds as a decoder failure. A resolution-only diagnostic backend must explicitly bypass that timeout while still recording the SPS dimensions; otherwise it will reconnect before a useful measurement is complete.
- The existing `probe.txt` mode can automatically launch a game from the library. A user-facing diagnostic build should not start a paid/queued game without an explicit action. The test should begin only after the player manually launches a game.

## Build automation status

The experimental branch has a GitHub Actions workflow for a baseline New 3DS build, and the dependency build scripts/toolchain no longer contain fixed Windows or single-installation devkitPro paths. On 2026-12-06, workflow run 7 (commit `22dfa92fe3816d9304ec96f8e6df12462655cfd4`) successfully built the transport/audio dependencies, compiled Kasumi, and uploaded the `kasumi-new3ds-ci-build` artifact. The workflow initially failed because GitHub Actions used `sh` while the steps invoked the Bash-only `source` command; explicitly selecting `shell: bash` fixed that CI issue.

This successful artifact is a baseline New 3DS build only. It does not contain an Old 2DS backend and must not be presented as an Old 2DS installable. A successful compile is build-infrastructure validation, not evidence of Old 2DS support.

## Current safe status

The existing New 3DS model check and MVD-only release packaging remain in place. No Old 2DS CIA, QR, or compatibility claim is made by this branch.

## Source integration findings (2026-12-06)

A closer call-site inspection shows that replacing the decoder alone is not enough:

- `include/mvd_video.h` exposes a broad MVD-shaped API: initialization, submit/resync, decoder health, frame queues, decode timing, wide-frame GPU surfaces, zoom/crop, and HD-specific controls.
- `source/webrtc_transport.c` directly owns decoder lifecycle and invokes MVD-specific configuration (`mvd_video_set_hd_mode`, `mvd_video_set_big_work`) as well as submit, health, resync, queue, and timing calls. The transport layer therefore needs a backend-neutral lifecycle/configuration contract before a software decoder can be selected safely.
- `source/3ds/render.c` has a normal framebuffer presentation path plus a separate wide-video path that consumes MVD's GPU surface and MVD queue/age/size metrics. The Old 2DS backend should initially use the classic framebuffer path; it must not enter the wide GPU-surface path until a software backend can supply the exact surface contract.
- `source/main.c` uses MVD-only statistics and zoom/pan controls in multiple UI paths, and its developer resolution probe automatically launches a configured game. That probe is not suitable as-is for a user-facing Old 2DS diagnostic package.
- `include/platform.h` hardcodes `PLAT_CORE_MEDIA = 2`; `source/3ds/platform.c` forwards that value to libctru `threadCreate`. The current platform header also labels the model family as New 3DS. These must become model-profile properties, not global assumptions.
- The Makefile's CIA recipe unconditionally adds the `new3ds` SMDH flag and uses the New 3DS RSF profile. Merely changing the runtime model check would leave packaging incompatible.

### Safe implementation order

1. Introduce a backend-neutral video interface while keeping the current MVD implementation and New 3DS behavior unchanged.
2. Separate optional capabilities (wide GPU surface, hardware HD controls, zoom) from mandatory operations (init, submit, close, decoded-frame count, failure/status, resync).
3. Keep the existing MVD-only render path selected for New 3DS; make Old 2DS explicitly use the classic framebuffer renderer.
4. Add a dedicated Old 2DS platform/build profile with its own RSF, SMDH flags, product code, title ID, and valid core placement. Do not share the release CIA identity.
5. Add a manual-start diagnostic path that records stream SPS dimensions and negotiated resolution without auto-launching a game.
6. Only after the diagnostic proves GFN accepts a small stream, integrate and benchmark a licensed ARMv6 software decoder and Y2R conversion on physical hardware.

No runtime/backend code has been switched by this investigation. This is intentionally a source-contract inventory, not a compatibility patch.

## Backend-neutral transport seam (2026-12-06)

The first low-risk code step is now committed:

- Added `include/video_backend.h` with the transport's backend-neutral operations: configure, initialize, submit Annex-B data, query active/failed state and decoded-frame count, request resync, set visible crop, retrieve status, and close.
- Added `source/3ds/video_backend_mvd.c` as the initial adapter. It delegates to the existing MVD implementation and preserves the existing HD mode choices.
- Migrated `source/webrtc_transport.c` to this interface. The WebRTC transport no longer includes `mvd_video.h` or names MVD-specific modes/services.
- The Makefile already discovers all C files under `source/3ds`, so the adapter is included by the existing build without a build-list change.

This is deliberately only the transport seam. The renderer and user interface still use MVD-specific queue, GPU-surface, zoom, and performance APIs; those remain the next separation boundary. The adapter is currently MVD-only, so this commit does not add Old 2DS runtime support or change the model gate/package profile. CI is being used to verify that New 3DS behavior still compiles.


## Renderer backend seam (2026-12-06)

The presentation code now uses the backend-neutral interface for the operations it needs:
- wide-surface capability and frame queue depth;
- frame age/size and queue trimming;
- optional GPU-surface acquire/release;
- wide output dimensions and crop.

The MVD adapter implements these operations by forwarding to the existing MVD functions, so the New 3DS path retains its current behavior. `source/3ds/render.c` no longer includes `mvd_video.h` or calls MVD symbols directly.

This is an architectural separation only. It does not provide a software decoder, Old 2DS platform profile, or Old 2DS package. The main application/UI now routes session, zoom, decode-statistics and frame-state calls through the backend interface. The MVD-specific calls are confined to the New 3DS adapter. The platform/model gate and release RSF remain New-3DS-only. A future old-model renderer must select the classic framebuffer path and must never call the optional wide-surface methods.


## Old 2DS readiness gate and diagnostic plan

The Makefile now exposes `make old2ds-check`. It intentionally exits non-zero and produces no CIA while the Old 2DS implementation is incomplete. This prevents a New 3DS build from being mislabeled as an Old 2DS package.

### Remaining blockers verified in source
- `plat_model_supported()` in `source/3ds/system.c` currently accepts only `APT_CheckNew3DS()`.
- `Makefile` builds an SMDH with the `new3ds` flag and uses the existing New 3DS RSF.
- `source/main.c`, `source/3ds/render.c` and `source/webrtc_transport.c` now use the backend-neutral interface; only `source/3ds/video_backend_mvd.c` calls MVD functions. This removes one major selection obstacle, but the interface still contains optional GPU/wide operations that a software backend must explicitly decline.
- `source/3ds/render.c` still relies on the existing framebuffer/GPU presentation assumptions. A classic software frame presenter needs a defined pixel format, stride, cache flush and ownership contract.
- No H.264 software decoder has been added or linked. A low-resolution stream request is not yet negotiated by this code.

### Safe diagnostic sequence (not yet implemented as a CIA)
1. Add a dedicated diagnostic app identity and Old 2DS RSF/SMDH, without replacing the stable app.
2. Keep the existing New 3DS backend selected by default; reject Old 2DS at startup until the software backend is present.
3. Add a no-game-launch diagnostic screen that records model, free linear memory, service initialization and negotiated stream dimensions.
4. Only after decoder integration, add H.264 SPS/level/profile and decoded-frame timing diagnostics.
5. Produce a QR-installable CIA only after CI builds the Old 2DS target and the user verifies launch on hardware.

Current CI result for the renderer-interface commit `b4e8a670e3badda24aa93aa3a53139e6c02d6da9`: build job completed successfully. That validates the refactor at that commit, not the current follow-up commit or Old 2DS compatibility.
