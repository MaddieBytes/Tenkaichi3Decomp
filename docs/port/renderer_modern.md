# Updating the renderer: what "modern" means here

An assessment, not a plan yet. The question is what "a modern renderer" would change in this port, and at
what cost.

## What the renderer is today

It is a **faithful PS2 GS emulator with GPU back ends**, not a scene renderer:

- The unchanged game code emits GS commands (DMA -> VIF1 -> GIF -> GS registers / primitives). `gs_core.c`
  parses them; `gs_vu1.c` runs the game's **original nine VU1 microprograms** (as an interpreter, some later
  as shaders); `gs_soft.c` is a software reference; `gs_draw.c` is the shared draw stream.
- Two back ends replay that stream: **Vulkan via SDL_GPU** (`gs_gpu.c`, which also reaches D3D12 / Metal) and
  **OpenGL 3.3** (`gs_gl.c`). Chosen in F1 > Video (setting `gpu_api`).
- Render targets: **RGBA8_UNORM** colour + **D32_FLOAT** depth, at 512x448 **times an internal scale
  (1..8)** (`gs.ui` "Internal resolution"), i.e. supersampling. Single-sample (no MSAA).
- Effects pass: **glare/bloom**, depth tint, outlines, see-through, ground shadow (VU1 / a shader); texture
  packs; widescreen.

So the *back end* is already modern (Vulkan/D3D12/Metal via SDL_GPU, resolution scaling, texture packs); the
*rendering model* is deliberately the PS2's, which is what makes it look and behave like the game.

## Two different meanings of "a modern renderer"

**A. Enhance the faithful renderer (incremental).** Keep the GS emulation and add modern presentation on top.
Contained risk, preserves the game's look and effects.

**B. Replace the GS emulation with a scene-level renderer.** Real geometry, materials, lights, PBR, modern
post. This is a **rewrite**, not an update: the game supplies GS packets, not a scene graph, so it needs the
models/materials/lights parsed at a higher level (the port does partly for the stage and effects). It would
lose the original effects' exact look (bloom, GS blends, the VU1 tricks) and is a separate project's worth of
work. Only worth it if the goal is a **relit, modern-looking** game rather than the original look, polished.

## Enhancing it (path A), by impact and effort

| Feature | What it takes | Effort | Notes |
|---|---|---|---|
| **Anti-aliasing** | MSAA via SDL_GPU `sample_count` on the targets, or a post FXAA/SMAA pass | low–medium | targets are single-sample today; MSAA multiplies bandwidth at 8x scale |
| **Frame interpolation (30 -> 60)** | render interpolated frames between the game's 30 Hz simulation ticks | medium–high | the game stays 30 Hz; biggest *smoothness* win; already floated ("interpolated rendering over an untouched 30 Hz simulation"); needs previous/next transforms or a light re-sim |
| **Upscaling (FSR2 / DLSS / TSR)** | render at lower internal scale, upscale with motion vectors + depth | medium–high | needs motion vectors (the draw stream has geometry/depth); perf + quality |
| **HDR + tonemap** | float render target + a tonemap pass | medium | the GS blends are LDR, so this is post-only; modest gain |
| **Better shadows / lighting** | replace the GS ground shadow with shadow maps, add lights | medium | changes the look; the GS shadow is part of the original |
| **Post suite** (sharpen, vignette, film grain, CA) | extra post passes | low | each is small |

## Recommendation

- **Do not replace the GS core as a "modernisation".** It is the port's identity and the source of its
  accuracy; path B is a different project and should be a deliberate product decision, not an upgrade.
- If the goal is a **modern-feeling** version of the same look: start with **anti-aliasing** (cheap, visible)
  and **frame interpolation** (the biggest perceived-smoothness jump), then **upscaling**, then HDR/post.
- Everything here is rendering and needs a **build to verify** (SDL3); none of it is headless-testable like the
  battle logic.

## Open question

Is the target **the original look, polished** (path A — AA, smoothness, upscaling), or a **relit / PBR look**
(path B — a real renderer)? That single choice decides which of the two columns above we pursue.
