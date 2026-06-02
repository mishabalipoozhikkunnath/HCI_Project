# HCI Project TODO — DOOM-Style FPS on macOS (OpenGL 4.1)

> **Solo project | 2 weeks | C++ | CLion + CMake | Apple Silicon**
> Start: 100 points. Each missing essential = -25. Each working extra = +10.

---

## Current Status

- [x] Window + OpenGL 4.1 Core context (GLFW)
- [x] GLAD loaded and working
- [x] ImGui debug overlay (GL version, profile, renderer, FPS, camera position, direction)
- [x] First-person camera (WASD + mouse, ESC toggles capture)

---

## Week 1 — Core Systems

### Step 1: Shader System
- [ ] Create `Shader.h` / `Shader.cpp` — loads, compiles, links vertex + fragment shaders
- [ ] Create `shaders/basic.vert` and `shaders/basic.frag`
- [ ] Test by rendering a colored triangle on screen
- [ ] Add projection + view matrix uniforms (use GLM)

**Why first:** Everything else — terrain, models, lighting — depends on shaders working.

---

### Step 2: Heightmap Terrain ⭐ (Essential + Extra point)
- [ ] Find or create a grayscale heightmap PNG (512x512 is fine)
- [ ] Load it with `stb_image`
- [ ] Generate a grid mesh from the heightmap data (vertices, normals, UVs)
- [ ] Upload mesh to GPU using DSA (`glCreateVertexArrays`, `glCreateBuffers`, `glNamedBufferData`)
- [ ] Render terrain with basic shader
- [ ] Texture terrain by height (low = dirt/grass, high = rock/snow) — **this is the extra point**
- [ ] Make player Y position follow terrain height as they walk

**DSA note:** Use `glCreateVertexArrays` / `glCreateBuffers` / `glNamedBufferData` — this satisfies the DSA requirement from the rubric.

---

### Step 3: Textures
- [ ] Create `Texture.h` — loads PNG with stb_image, uploads via DSA (`glCreateTextures`, `glTextureStorage2D`, `glTextureSubImage2D`)
- [ ] Apply at least 3 different textures total:
  - Terrain low-height texture (grass/dirt)
  - Terrain high-height texture (rock/snow)
  - Enemy/prop texture
- [ ] Add texture atlas support if you want subtextures (optional but easy extra)

---

### Step 4: Load 3D Models from File
- [ ] Create `Model.h` / `Model.cpp` using Assimp
- [ ] Download at least 2 models from kenney.nl (OBJ format recommended):
  - Enemy model (character, zombie, alien — anything humanoid)
  - Prop model (barrel, rock, crate — something to populate the scene)
- [ ] Render both models in the scene with correct transforms

**Rubric requires:** at least two models loaded from file. The terrain is generated, so it doesn't count.

---

### Step 5: Lighting Model
- [ ] Create lighting uniforms in your fragment shader:
  - Ambient light (global low-level light, static)
  - Directional light (like a sun, static or slowly moving)
  - Spotlight/reflector (attached to player gun — this one moves)
- [ ] Implement Phong or Blinn-Phong shading model
- [ ] At least one light must move — attach the spotlight to the camera position/direction

**Rubric requires:** 1x ambient, 1x directional, 1x reflector, at least one moving.

---

### Step 6: Multiple Independently Moving 3D Models (Enemies)
- [ ] Create an `Enemy` class with position, movement direction, speed
- [ ] Spawn 3-5 enemies at random positions on the terrain
- [ ] Each enemy moves toward the player each frame
- [ ] Enemy Y position follows terrain height (same as player)
- [ ] Enemies move independently (not in sync)

---

## Week 2 — Polish + Remaining Essentials

### Step 7: Multithreading + Realtime 2D Raster Processing
- [ ] Run a background thread that processes a small image or video frame in realtime
  - Simplest approach: apply a filter (grayscale, blur, edge detection) to a texture every frame on a separate thread
  - Display the processed result as a small picture-in-picture in the corner (via ImGui `ImGui::Image()`)
- [ ] Add proper synchronisation (mutex or condition variable) between render thread and processing thread
- [ ] Alternatively: implement a basic constant-quality video encoder as a separate thread that saves screenshots

**This is the hardest essential. Do it early in week 2, not last.**

---

### Step 8: 3D Positional Audio
- [ ] Initialize OpenAL (Apple's built-in framework is already linked)
- [ ] Load WAV files for:
  - Background music / ambient sound (looping, non-positional)
  - Enemy growl/footstep sound (positional — attached to each enemy position)
  - Gunshot sound (positional — player position)
- [ ] Update listener position each frame to match camera position
- [ ] Update source positions each frame for moving enemies

**Free audio resources:** freesound.org (filter CC0), kenney.nl audio packs.

---

### Step 9: Collisions
- [ ] Implement basic playfield boundary — player cannot walk off the edge of the terrain
- [ ] Optional: simple AABB collision between player and props/enemies (extra point if done with bounding volumes)

---

### Step 10: VSync, Fullscreen, Screenshot, Antialiasing
- [ ] Add VSync toggle to ImGui debug panel (`glfwSwapInterval(0 or 1)`)
- [ ] Add fullscreen toggle (F11) — store window position/size before switching, restore on exit
- [ ] Add screenshot (F12) — read framebuffer with `glReadPixels`, save with stb_image_write
- [ ] Add antialiasing toggle — request MSAA samples via `glfwWindowHint(GLFW_SAMPLES, 4)` and toggle `glEnable/Disable(GL_MULTISAMPLE)`

---

### Step 11: Event Processing
- [ ] Window resize — update viewport and projection matrix in framebuffer size callback
- [ ] Mouse wheel — adjust camera FOV or movement speed
- [ ] Mouse both axes — already done (camera look)
- [ ] Keyboard — already done (WASD), add fullscreen/screenshot/vsync keys

---

### Step 12: GL Debug
- [ ] Enable GL debug output:
```cpp
glEnable(GL_DEBUG_OUTPUT);
glDebugMessageCallback(yourDebugCallback, nullptr);
```
- [ ] Add a debug callback that prints GL errors to console
- [ ] This satisfies "enabled GL debug" from the rubric

---

## Extras (attempt if time allows)

| Extra | Effort | Worth it? |
|-------|--------|-----------|
| Heightmap textured by height + player height coords | Low (built into Step 2) | ✅ Yes, do this |
| Correct collisions with bounding volumes | Medium | ✅ Yes if time |
| Particles (muzzle flash, explosion) | Medium | Maybe |
| Transparency (one transparent object) | Low | ✅ Easy +10 |
| Scripting | High | Skip |

**Easiest extra after heightmap:** Add one transparent object (a ghost enemy, a force field, smoke plane) — just requires blending enabled and depth sorting.

---

## README Checklist (submit with project)

- [ ] Build instructions (CMake + brew dependencies)
- [ ] Note about OpenGL 4.1 cap on macOS (hardware limitation, not a bug)
- [ ] List of all third-party libraries used
- [ ] Controls reference (WASD, mouse, ESC, F11, F12)
- [ ] Known issues / limitations

---

## Libraries Reference

| Library | Purpose | How installed |
|---------|---------|---------------|
| GLFW | Window + input | `brew install glfw` |
| GLAD | OpenGL function loader | Manual (glad.dav1d.de, v4.1 Core) |
| GLM | Math (vectors, matrices) | `brew install glm` |
| Assimp | 3D model loading | `brew install assimp` |
| OpenAL | 3D positional audio | System framework (already linked) |
| ImGui | Debug overlay GUI | Manual (source files in imgui/) |
| stb_image | Texture + heightmap loading | Header-only, drop in project |

---

## Priority Order (if running out of time)

1. Shader system + terrain rendering
2. Textures (3 minimum)
3. Two models loaded from file
4. Lighting (3 lights, one moving)
5. Moving enemies
6. Multithreading + raster processing
7. 3D audio
8. Collisions
9. VSync/fullscreen/screenshot/antialiasing
10. GL debug
11. Extras

## Extra notes on what to add

1. Add the ability to jump
2. Add the ability to sprint
3. Add a crosshair in the center of the screen