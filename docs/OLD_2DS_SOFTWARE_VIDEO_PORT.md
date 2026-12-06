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
- The transport's MVD-specific lifecycle/configuration calls have since been moved behind `video_backend.h`; `source/webrtc_transport.c` now configures the backend without naming MVD symbols.
- `source/3ds/render.c` has a normal framebuffer path plus a separate wide-video GPU path. A backend hook now owns classic framebuffer presentation; the Old 2DS backend can use that path while reporting `video_backend_wide() == false`.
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

This section records the initial inventory; subsequent sections below document the backend and renderer changes that have since been committed.

## Backend-neutral transport seam (2026-12-06)

The first low-risk code step is now committed:

- Added `include/video_backend.h` with the transport's backend-neutral operations: configure, initialize, submit Annex-B data, query active/failed state and decoded-frame count, request resync, set visible crop, retrieve status, and close.
- Added `source/3ds/video_backend_mvd.c` as the initial adapter. It delegates to the existing MVD implementation and preserves the existing HD mode choices.
- Migrated `source/webrtc_transport.c` to this interface. The WebRTC transport no longer includes `mvd_video.h` or names MVD-specific modes/services.
- The Makefile already discovers all C files under `source/3ds`, so the adapter is included by the existing build without a build-list change.

This was the transport seam at the time. Later changes moved renderer, UI, zoom and performance calls behind the same interface. The adapter remains MVD-only, so these changes do not add Old 2DS runtime support or change the model gate/package profile.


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
- The classic renderer now calls `video_backend_present_classic(framebuffer, width, height)`. The MVD adapter intentionally does nothing there because MVD already copies into the framebuffer. A software adapter must implement correct framebuffer rotation, pixel format, stride and cache-safe ownership before it can be enabled.
- `stream_profile_width()` and `stream_profile_height()` feed the GeForce NOW physical-resolution metadata, monitor dimensions and NVST QoS request. The current default is 960×544. The server's actual output must still be verified from the received SPS; a requested size is not a guarantee.
- The current WebRTC SDP advertises H.264 Constrained Baseline (`profile-level-id=42e01f`, packetization-mode 1). This narrows decoder requirements, but the stream's actual SPS/profile/level and coding tools still need validation before choosing a software decoder.

### Safe diagnostic sequence (not yet implemented as a CIA)
1. Implement and benchmark a licensed ARMv6 software decoder and its frame ownership/lifecycle.
2. Add an Old 2DS backend that uses the RGB565 classic-framebuffer converter and explicitly declines wide GPU surfaces.
3. Add a dedicated diagnostic app identity and Old 2DS RSF/SMDH, without replacing the stable app.
4. Add a no-game-launch diagnostic screen that records model, free linear memory, service initialization and negotiated stream dimensions.
5. Produce a QR-installable CIA only after CI builds the Old 2DS target and the user verifies launch on hardware.

Current CI result for the renderer-interface commit `b4e8a670e3badda24aa93aa3a53139e6c02d6da9`: build job completed successfully. That validates the refactor at that commit, not the current follow-up commit or Old 2DS compatibility.


## Classic framebuffer seam and decoder feasibility (2026-12-06)

A further renderer step is committed:

- Added `video_backend_present_classic(framebuffer, width, height)` to the backend contract.
- `render.c` calls this hook before flushing the top framebuffer.
- The MVD adapter implements it as a no-op because the existing MVD classic path already copies decoded pixels into the top framebuffer. This preserves current New 3DS behavior while defining where a software backend will write its RGB565 output.
- The wide GPU-surface path remains separate. An Old 2DS backend must report no wide-surface capability and stay on the classic path.

The stream request path is now better understood:
- GeForce NOW's request metadata and monitor dimensions both use `stream_profile_width()` / `stream_profile_height()`.
- The current default is 960×544; a developer override exists, but it is not an Old 2DS profile and does not prove that the server honours a smaller request.
- Kasumi's WebRTC SDP advertises H.264 Constrained Baseline with `profile-level-id=42e01f` and packetization mode 1. This is promising for a compact CAVLC decoder, but actual incoming SPS/PPS and slice features still have to be checked.

Decoder candidate review:
- TinyH264 is a small C++ Baseline/CAVLC implementation intended for constrained microcontrollers. Its published performance figures are for QCIF on other microcontrollers, not the Old 2DS CPU, so they cannot be treated as evidence of real-time performance here.
- The existing project is C-first, and the 3DS ARM11 target is ARMv6K without NEON. Any candidate must build without ARMv7/NEON-only paths, fit the linear-memory budget, support the actual stream syntax, and be benchmarked on hardware.
- No decoder has been imported or linked yet. A candidate will not be selected solely because its README says "embedded" or "small".

### Current CI evidence
GitHub Actions run `47592583587` completed successfully for the transport/backend-neutral changes and uploaded a `kasumi-new3ds-ci-build` artifact. The newer classic-framebuffer hook is being checked separately. Neither run constitutes an Old 2DS build or compatibility test.


## RGB565 framebuffer conversion utility (2026-12-06)

The classic framebuffer contract is now explicit and a reusable conversion helper is committed:

- `video_backend_copy_rgb565_to_top()` accepts a linear RGB565 source, source dimensions and pixel stride.
- It validates the 3DS top-screen physical framebuffer dimensions (240×400), scales the source to the logical 400×240 display with nearest-neighbour sampling, and writes the rotated framebuffer layout used by libctru (logical pixel offset x×240 + (239−y)).
- The source buffer remains owned by the backend; the helper only reads it. The caller still flushes the destination framebuffer cache after presentation.
- The Makefile automatically includes `source/3ds/*.c`, so the helper is part of the existing New 3DS CI build. The MVD adapter does not call it; its existing hardware decode path remains unchanged.

This is a reusable presentation primitive, not a software decoder. It has not yet been exercised on a physical Old 2DS, and no Old 2DS backend or CIA exists.

## Software decoder candidate review: TinyH264 (2026-12-06)

The upstream udevbe/tinyh264 source has now been inspected beyond its project description:

- It is a C decoder forked from h264bsd, licensed Apache-2.0, with 55 native C source files (about 761 KB of source).
- Its README states support for Baseline and Constrained Baseline, I/P pictures, and no B pictures. That matches the broad shape of Kasumi's current H.264 SDP offer, but does not prove that every NVIDIA stream uses only supported tools.
- Its native API accepts byte-stream data and returns decoded picture pointers and dimensions. It emits YUV data, so a software backend still needs a measured YUV420-to-RGB565 conversion path before the classic framebuffer helper can display it.
- The decoder's DPB allocation reserves 17 picture slots (MAX_NUM_REF_IDX_L0_ACTIVE + 1). At 320×192 this alone is roughly 1.5 MiB for 4:2:0 pictures before macroblock state and the rest of the app; at 960×544 it would be far too costly for a conservative Old 2DS target. This is a material reason to request and verify a much smaller stream before enabling this candidate.
- Its checked-in build script targets Emscripten/WASM, not devkitARM. It must be independently compiled for ARMv6K and benchmarked; no ARM performance claim is inferred from browser tests.

TinyH264 is now a credible candidate to port and measure, not a selected or integrated decoder. The next safe step is a separate ARMv6K compile/footprint experiment and inspection of actual stream SPS/PPS/slice features. Do not import it into the application until those checks and licensing notices are carried through.

## Framebuffer host tests and current CI (2026-12-06)

- Added tests/video_framebuffer_test.c, covering the 4 rotated screen corners, nearest-neighbour scaling and invalid input rejection.
- Added make old2ds-framebuffer-test and wired it into GitHub Actions before the existing New 3DS build.
- CI run 47593085489 completed successfully: the framebuffer host tests passed, the transport/audio dependencies built, the existing Kasumi New 3DS target built, and the CI artifact uploaded.

This validates the conversion helper and confirms the current branch still builds for New 3DS. It is not an Old 2DS build, a decoder benchmark, or a hardware test.

## TinyH264 ARMv6K compile and link smoke test (2026-12-06)

The pinned TinyH264 native decoder sources now pass an ARMv6K compile **and link** check in CI. The check links a small caller against every native decoder object and exercises the public allocation / initialization / shutdown API at program startup in the test harness. This catches missing symbols and basic API/linkage problems that a compile-only check would miss.

The test does **not** decode a real H.264 access unit, validate the negotiated GFN bitstream, measure decode speed, or measure peak memory. It is not evidence that the decoder can sustain video on an Old 2DS. Those remain separate gates before integration. The decoder remains an isolated upstream candidate; no TinyH264 code has been added to the application runtime.


## TinyH264 memory and input/output review (2026-12-06)

A source review of the pinned upstream decoder confirms that its public C entry point accepts a complete byte-stream access unit (Annex-B NAL sequence) and returns a decoded picture pointer plus coded width/height. The output is planar YUV 4:2:0: luma followed by Cb and Cr planes. The Old 2DS backend will still need a tested YUV420-to-RGB565 conversion before calling the classic framebuffer helper. The current WebRTC video callback already receives assembled access units and passes Annex-B data to the existing backend, so this is a plausible integration boundary, but it has not yet been validated against actual GFN packets.

The DPB allocation is a major memory risk. In no-reordering mode, upstream allocates `max( SPS num_ref_frames, 1 ) + 1` full YUV pictures. Each picture is `picSizeInMbs * 384` bytes (16x16 luma plus two 8x8 chroma planes per macroblock), plus small alignment overhead. Examples, excluding all other decoder/application memory:

| Coded size | SPS reference frames | DPB picture slots | DPB image bytes |
|---|---:|---:|---:|
| 320x192 | 1 | 2 | 184,414 bytes (~180 KiB) |
| 320x192 | 4 | 5 | 461,035 bytes (~450 KiB) |
| 320x192 | 16 | 17 | 1,567,519 bytes (~1,531 KiB) |
| 960x544 | 4 | 5 | 3,917,035 bytes (~3,825 KiB) |
| 960x544 | 16 | 17 | 13,317,919 bytes (~13,006 KiB) |

The decoder also allocates macroblock state, parameter sets, slice-group maps, and working buffers. Therefore these figures are a lower bound, not a complete RAM estimate. Integration must reject dimensions/reference-frame counts that exceed a measured Old 2DS memory budget, and must measure peak memory on device. The compile/link smoke test does not exercise any of these allocations or decode a picture.


## Host-side DPB estimate guard

A host-only test now exercises the allocation estimator against representative sizes, non-macroblock-aligned dimensions, invalid inputs, and arithmetic-overflow cases. The first CI attempt correctly exposed a mistaken test expectation for extreme dimensions: the estimator rejected the overflowing allocation, while the test incorrectly expected success on 64-bit hosts. The test expectation was corrected; the estimator itself was behaving safely. The corrected test is awaiting CI confirmation.


## Software decoder output conversion path

The pinned TinyH264 API returns a decoded picture as a pointer plus coded width and height. Its image implementation stores planar 4:2:0 data in raster planes (Y followed by Cb and Cr), with coded dimensions aligned to macroblocks. A standalone BT.601 limited-range YUV420-to-RGB565 converter has now been added, including independent luma/chroma/destination strides and odd-dimension handling. Host tests cover black, white, red, green, blue, padded rows, odd dimensions, and invalid arguments.

This converter is not yet connected to TinyH264 or the Old 2DS framebuffer backend. CI must pass before treating the helper as validated; actual stream color range/matrix and device performance still need verification.


A follow-up source inspection of TinyH264's DPB confirms that the public decoder returns the base of one contiguous allocation: width*height luma bytes, followed by one Cb plane and one Cr plane, each (width/2)*(height/2) bytes for the macroblock-aligned coded dimensions. A wrapper now computes those plane offsets with overflow checks and feeds them into the tested YUV420 converter. The host test includes this exact contiguous-output layout. This is still only a conversion adapter: it does not yet own or invoke a TinyH264 decoder instance, and the callback has not yet been changed to use it.


## Contiguous output wrapper CI result

The host YUV420 tests now also cover the exact contiguous Y/Cb/Cr image layout returned by TinyH264. GitHub Actions run 47594592503 passed the framebuffer conversion tests, YUV420 conversion tests (including the contiguous wrapper), DPB memory estimate tests, TinyH264 ARMv6K compile/link smoke test, transport/audio dependency build, and the existing Kasumi build. The CI artifact upload was still running when this note was written. This remains a New 3DS build and does not mean TinyH264 is integrated or that Old 2DS playback works.


## Isolated TinyH264 adapter

Added `old2ds/tinyh264_adapter.c` as a deliberately separate adapter around TinyH264's native API. It owns decoder allocation/init/shutdown, rejects null/empty/oversized inputs, clears output fields on entry, distinguishes a ready picture from a no-picture-yet result, and documents that the returned YUV buffer is decoder-owned and valid only until the next decode/destroy. It reports coded dimensions; visible crop handling remains a caller responsibility. The ARMv6K smoke caller now compiles and links this adapter against every TinyH264 native object. It contains checks for initialization, invalid-input handling, output clearing, and safe null destruction, but the current cross-compile CI does not execute the ARM binary; those runtime checks are not yet verified. It does not yet test a real H.264 stream or connect the adapter to WebRTC/rendering; input access-unit timing/retention must be validated before that integration.


### Important stream-boundary limitation

The adapter is intentionally marked experimental. Upstream `h264bsdDecode()` does not expose a consumed-byte count, and its internal decode loop can return a completed picture only after observing the next access-unit boundary. Kasumi now carries a small reproducible patch which adds `h264bsdDecodeWithConsumed()` and reports the exact consumed prefix, allowing a caller to retain/replay the unconsumed boundary NAL. The adapter exposes this count, but there is still no persistent stream queue or tested recovery path for split, dropped, or corrupt input. It must not be connected directly to the WebRTC callback until those behaviors are tested. The ARMv6K CI step is a compile/link portability check only; it does not execute the ARM binary or decode H.264.


## TinyH264 host lifecycle execution and callback-boundary audit (2026-12-06)

The latest CI run for commit `9102de1ae7e5d3cf5aa79fd1b4bd6769a830253c` passed the new **host-executed** TinyH264 lifecycle smoke test. Unlike the ARMv6K cross-compile/link probe, this test runs a host executable and exercises decoder allocation, initialization, invalid-input handling, output clearing, and shutdown. It still does not decode a real H.264 picture or establish Old 2DS performance.

A further call-path audit confirms that Kasumi's WebRTC `on_video()` receives one assembled `PeerVideoPacket` at a time and forwards that packet to the selected backend. TinyH264's lower-level parser, however, may need the first NAL of the next access unit to recognize that the previous picture is complete. Its public `h264bsdDecode()` wrapper discards the internal consumed-byte count. The internal parser also has a same-buffer replay mechanism for certain boundary cases, which depends on retaining the exact buffer pointer and its contents.

Consequently, a safe integration cannot simply call `tinyh264_adapter_decode()` once for each WebRTC callback. It needs a dedicated stream adapter that owns persistent input storage, handles the one-access-unit look-ahead/replay behavior, and explicitly tests boundary NAL retention. It must also define what happens when a callback is lost, malformed, or too large. No such stream adapter exists yet, and no real H.264 access unit has been decoded by the current CI tests.


## Consumed-byte API extension (2026-12-06)

A pinned-source patcher, `tools/patch-tinyh264-consumed.py`, now applies the same small API extension in both host and ARMv6K CI checks. The added `h264bsdDecodeWithConsumed()` preserves the upstream decode loop but also reports the number of input bytes consumed before returning. When the decoder reports a completed picture at an access-unit boundary, the boundary NAL remains in the unconsumed suffix; callers must retain and submit that suffix on the next call. The legacy upstream API remains available and delegates to the extended function.

The isolated Kasumi adapter now returns this consumed-byte count and clears it on invalid input. CI will verify that the pinned source can be patched, compiled, linked, and that the host lifecycle smoke test still passes. This is a prerequisite for a proper stream queue, not yet a streaming decoder implementation or a real H.264 decode test.


## Consumed-byte API CI result (2026-12-06)

GitHub Actions run [47656716812](https://github.com/zetaplus420/Kasumi/actions/runs/47656716812) passed after applying the pinned TinyH264 patch in both the host and ARMv6K checks. The host lifecycle smoke test passed, the extended decoder API compiled and linked for ARMv6K, the transport/audio dependencies built, the existing Kasumi New 3DS target built, and the New 3DS CI artifact uploaded.

This confirms the patch is reproducible and both toolchains accept the extended API. It still does not decode a real H.264 stream, test persistent boundary buffering, or validate Old 2DS runtime performance.
