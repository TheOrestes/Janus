# Janus — TODO / Roadmap Tracker

Living checklist mirroring `KNOWLEDGE_BASE.md` §8 (roadmap) and §10 (open decisions).
Check items off as they're done; leave open otherwise. Updated as we go.

## Phase A — Foundation

- [x] A1 — Build skeleton (CMake produces an empty exe)
- [x] A2 — Logging + assertions (spdlog, `JN_LOG_*`, `JN_CHECK_*`/`JN_ASSERT_*`)
- [x] A3 — Window + input (GLFW, semantic `InputAction`)
- [x] A4 — Math conventions (handedness, row/col-major, `mul` order — write to header comment)
- [x] A5 — Filesystem/assets (exe-relative resolution)

## Phase B — D3D12 bring-up (raw, no RHI)

- [x] B1 — Device + debug layer (select discrete GPU explicitly — two adapters present)
- [x] B2 — Swapchain + clear
- [x] B3 — Frames in flight (single fence, monotonic value — §11.2 pattern)
- [x] B4 — Resize + minimize
- [x] B5 — Shader compile via DXC (validate + sign — §11.1). Self-check on signed-blob/blob-lifetime skipped 2026-12-20; revisit at start of B6.
- [x] B6 — First triangle (self-check questions skipped 2026-12-23 at user request)
- [ ] B7 — Buffers + staging
- [ ] B8 — Depth buffer
- [ ] B9 — Bindless heap + first texture
- [ ] B10 — Per-frame + per-object data
- [ ] B11 — Camera + input
- [ ] B12 — Model loading (Assimp)
- [ ] B13 — Scene + draw list
- [ ] B14 — Hot reload + debug names

### Phase B globals plan (decided 2026-10-10, from the old CORE pattern)

- D3D12 core objects are namespace-scope globals in `Janus/src/RHI/D3D12/`
  (namespace `JN::D3D12::Core`). Only here, never in `Core/` (§6.2).
- Naming: `G_` + type prefix (`G_pDevice`), `G_arr...` for std::array. Getters
  are plain `inline`; no `constexpr`, no `const` on returned pointers.
- Added step by step, not up front:
  B1 `G_pFactory`, `G_pDebug`, `G_pDevice` | B2 `G_pCommandQueue`, `G_pSwapchain`
  B3 per-frame allocators + command lists (`G_arr...`), ONE fence + monotonic
  value (§11.2), not the old per-frame fence array | B9 `G_pDescriptorHeap`
- No `UT::GLOBALS`-style bag: window size, frame id, paths are owned or passed
  explicitly (Window, renderer), never global.
- Phase C (C2/C3): these move into `RHIDevice`, which owns them behind the seam.

## Phase C — Extract the RHI (D3D12-only)

- [ ] C1 — Seam inventory (every D3D12 call the renderer makes)
- [ ] C2 — Opaque handles + backend resource pools
- [ ] C3 — `RHIDevice`/`RHICommandList`/`RHISwapchain` virtual interfaces
- [ ] C4 — `BindlessTable` behind the RHI
- [ ] C5 — Enforce include rule (§6.2) — no API header outside `RHI/<Backend>/`
- [ ] C6 — Verify pixel-identical output vs end of Phase B

## Phase D — Vulkan backend

- [ ] D1 — Instance, validation layers, physical device, queue families
- [ ] D2 — Surface + swapchain, present modes
- [ ] D3 — Sync: timeline semaphores + binary acquire/present
- [ ] D4 — Command pools/buffers per frame slot
- [ ] D5 — Dynamic rendering, clear color
- [ ] D6 — SPIR-V pipeline, first triangle *(resolve §10.1 first)*
- [ ] D7 — Bindless descriptor indexing
- [ ] D8 — VMA, staging uploads, textures
- [ ] D9 — Parity with Phase B feature set

## Phase E — Beyond

- [ ] Real lighting
- [ ] Material system
- [ ] Shadow maps
- [ ] Render graph / frame graph
- [ ] Compute passes
- [ ] GPU-driven rendering (indirect draws)
- [ ] PIX/RenderDoc-driven profiling

## Pre-B1 environment gaps (§14)

- [ ] PIX installed
- [x] Agility SDK vendoring plan (§10.5)

## Open decisions (§10)

- [ ] 10.1 — Shader strategy: does `ResourceDescriptorHeap[i]` map cleanly to SPIR-V in the DXC version used? (verify empirically before D6, investigate during B5). Also: runtime-only compile, or offline + hot-reload? **Half decided (2026-12-20):** DXC from NuGet `Microsoft.Direct3D.DXC` 1.10.2611.19 via `FetchContent`; runtime compile from `Assets/` for now (offline/hot-reload left to B14). SPIR-V lowering still unverified.
- [x] 10.2 — Math library: **DirectXMath** (2026-08-22). Pinned in `Core/Math.h` (2026-10-11): LH, Y up, +Z forward, row vectors `v*M`, row-major, UV top-left, depth 0..1.
- [x] 10.3 — Build system: **CMake** (2026-08-22)
- [x] 10.4 — Dependency management: **CMake `FetchContent`** (2026-08-22)
- [x] 10.5 — D3D12 Agility SDK vendoring/deployment plan:  **NuGet package fetched by CMake `FetchContent`, version 1.620.1, exported from the exe** (2026-12-19)
- [x] 10.6 — Engine packaging: **static library (`janus.lib`)**, no DLL (2026-08-22)
- [x] 10.7 — Naming conventions: `JN::` namespace, `JN_` macros, `Janus`/`Sandbox` targets (2026-08-22; namespace changed from `jn` to `JN` 2026-10-04)
- [x] Minor: member prefix — **typed prefixes** (2026-10-10): `m_p` pointer, `m_b` bool, `m_i`/`m_ui` ints, `m_f` float, `m_d` double, `m_str` string, `m_vec` vector, `m_up`/`m_sp` smart pointers; plain `m_` for references, ComPtr, enums, structs, handles; `G_` for globals and static members
- [ ] Reminder (D6): Vulkan flips Y with a negative viewport height; the world stays LH (see `Core/Math.h`)
- [ ] Reminder (B12): Assimp probably needs `aiProcess_ConvertToLeftHanded` for glTF models; verify A/D direction empirically

## Neural rendering track (see NEURAL.md; interleaved with Phase B)

- [ ] N0a - Install PIX, capture a frame (with B3)
- [ ] N1 - Theory page + quiz: MLPs, backprop, encodings (after B3)
- [ ] N2 - PyTorch neural image: train, export fp16 weights + golden outputs (after B5)
- [ ] N0b - GPU timestamp queries + readback, per-pass ms in the log (after B7)
- [ ] N3 - Compute-shader MLP inference through the bindless heap, matches PyTorch (after B9; ASK FIRST)
- [ ] N4a - Neural texture on the textured quad vs BC7 (after N3)
- [ ] N5 - Hardware path: cooperative vectors; DECISION GATE at end of Phase B (SM 6.10 retail? D3D12 or Vulkan?)
- [ ] N4b - Neural material in the lit pass (Phase E)
- [ ] N6 - Capstone: pick one of upscaler/denoiser, Gaussian splatting, neural radiance cache (Phase E)
