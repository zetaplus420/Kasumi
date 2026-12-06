# Old 2DS compatibility investigation

Status: feasibility investigation only. This branch does not claim Old 2DS support.

## Target

The target is the original Nintendo 2DS / Old 3DS hardware family, not New 2DS XL or New 3DS. The current `main` branch is designed for New 3DS-family hardware.

## Confirmed blockers in the current source

1. **The video path is tied to MVD.** `docs/TECHNICAL.md` describes H.264 decoding on the New 3DS MVD hardware decoder. The 3DS implementation is `source/3ds/mvd_video.c`; it initializes `mvd:STD` and uses MVD-specific work buffers, output surfaces and status codes. The Old 2DS does not provide the New-model MVD video-decoder hardware.
2. **The model check rejects old hardware.** `source/3ds/system.c::plat_model_supported()` calls `APT_CheckNew3DS` and returns true only for New 3DS models.
3. **The installable CIA is marked New-3DS-only.** The `Makefile` passes the `new3ds` flag to `bannertool makesmdh`.
4. **The stream is not a lightweight video workload.** The technical notes describe a 960x540, 30 FPS stream. The MVD implementation also allocates linear-memory input, output, work and frame-queue buffers. Removing the model check alone would therefore not make streaming work.

## Additional repository audit

- The checked-in `vendor/` tree contains networking, TLS, audio, JSON and image-decoding libraries, but no evident H.264 decoder suitable for ARMv6K software decoding. This is not proof that no external decoder could be ported; it means there is no ready-made decoder in the current vendored dependencies.
- The current `Makefile` marks the generated SMDH as `new3ds`-only (`bannertool makesmdh ... -f "visible,nosavebackups,new3ds"`). Removing that packaging flag would change installation metadata, not supply video decoding or make the application safe to run on Old 2DS.
- The branch currently has no GitHub Actions workflow, so there is no existing automated build pipeline to produce and validate a CIA from this branch.

## What must not be done

- Do not simply remove `APT_CheckNew3DS`: that would let an unsupported model enter code that expects MVD and may fail or crash.
- Do not label a build as Old 2DS-compatible merely because it compiles or opens its menus.
- Do not change the default `main` branch while investigating.

## Proposed investigation

1. Identify whether the existing dependencies or devkitPro packages provide a practical ARMv6K H.264 software decoder. No such decoder is currently documented in the build instructions or technical notes.
2. Check whether a very low-resolution / low-frame-rate software-decoding experiment can meet real-time constraints on Old 2DS hardware. This must be measured on hardware; an emulator or successful compilation is not enough.
3. If software decoding is not viable, consider a clearly separated Old 2DS build that offers only features that do not require video streaming. It must not advertise cloud gameplay as supported.
4. Only after a viable decoder exists, add model-specific startup, memory, resolution, frame pacing and packaging paths.
5. Keep New 3DS behaviour unchanged and validate both model families separately.

## Current conclusion

Full Kasumi streaming on Old 2DS is a high-risk, likely severe performance challenge because the current design depends on a hardware H.264 decoder that the target lacks. The correct next step is a small, isolated decoder feasibility prototype—not bypassing the model guard.
