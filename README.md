# Brave Engine

Brave Engine is a C++ and Direct3D 12 learning project for the Game Engines course at UPC. Assignment 1 builds up a renderer over four exercises, from clearing a back buffer to inspecting a textured 3D quad in a Dear ImGui editor.

[GitHub repository](https://github.com/PabloFernandezAl01/D3D12Learn)

## Run the assignment

Extract the Release ZIP and launch the engine executable from its own folder. Keep the compiled shaders (`.cso`), any bundled DLLs and the `Assets` folder in their extracted locations. The executable opens **Exercise 4**, loads `Assets/dog.dds` automatically and starts with the simulation paused so you can inspect the quad. Select **Windows → FPS Graph → Play** to start its rotation.

## Exercises

### 1. Clear the back buffer

The first exercise displays a solid red frame. A dedicated exercise module records the clear while the renderer handles the frame lifecycle. The renderer waits for the current back buffer's fence before resetting its command allocator, transitions the buffer for rendering and returns it to the present state when the frame is complete. A fixed color makes it easy to check that command submission and presentation work before introducing geometry. [Exercise module](Modules/ModuleExc1.cpp) · [Renderer](Modules/D3D12Module.cpp)

![Exercise 1 showing a solid red back buffer](Images/ScreenshotExc1.png)

### 2. Draw a triangle

The second exercise adds a vertex buffer, a root signature, a graphics pipeline state and separate vertex and pixel shaders. The three vertices are already in clip space, so the vertex shader passes their positions through and the pixel shader outputs a flat yellow color. This keeps the exercise focused on the input assembler and the graphics pipeline before adding camera transforms.

The resource module stages the vertex data through an upload buffer and copies it into a default-heap buffer. Uploads use their own command allocator and list, keeping them separate from frame recording. [Exercise module](Modules/ModuleExc2.cpp) · [Resource uploads](Modules/ModuleResources.cpp)

![Exercise 2 showing a yellow triangle on a black background](Images/ScreenshotExc2.png)

### 3. Add a camera, transforms and depth

The third exercise moves the triangle into a 3D scene. It combines model, view and perspective projection into one MVP matrix and sends it to the vertex shader as root constants. The triangle rotates, tilts and moves along a repeating path. Its pixel shader uses the interpolated vertex colors to draw a colored dot pattern in screen space.

A depth buffer gives the scene depth testing. Debug Draw adds an XZ grid and a world-axis triad at the origin so camera movement and object transforms are easier to read. The perspective projection uses the back-buffer aspect ratio to preserve proportions when the window is resized. [Exercise module](Modules/ModuleExc3.cpp) · [Pixel shader](Shaders/Exercise3PS.hlsl)

![Exercise 3 showing a colored triangle, the world grid and axes, and the FPS Graph](Images/ScreenshotExc3.png)

### 4. Inspect a textured quad

The final exercise replaces the triangle with a quad centered at the origin. DirectXTex loads the DDS texture and the renderer binds it through a shader resource view. The included texture has 11 mip levels. The loader can also generate a mip chain for an uncompressed texture that only has a base level.

The quad's UVs deliberately extend from `-0.2` to `1.2`, making the difference between **Wrap** and **Clamp** visible along the edges. Four sampler descriptors are created at startup. The editor switches which descriptor the draw call binds, so a change takes effect without reloading the texture. This exercise also brings the Unity-style camera controls and the **Assignment** panel together in the final viewer. [Exercise module](Modules/ModuleExc4.cpp) · [Sampler setup](Modules/ModuleSampler.cpp)

![Exercise 4 showing the textured quad and the Assignment, FPS Graph, Console and Hardware panels](Images/ScreenshotExc4.png)

## Camera and viewer controls

Use the camera controls over the scene.

| Input | Effect |
| --- | --- |
| Hold right mouse button and drag | Look around freely. |
| Hold right mouse button and press `W`, `A`, `S` or `D` | Fly forward, left, backward or right. Use `Q` to descend and `E` to ascend. |
| Hold `Shift` while flying | Double movement speed. |
| Mouse wheel | Move the camera closer or farther along its viewing direction. |
| `Alt` + left mouse drag | Orbit around the quad at the world origin. |
| Middle mouse drag | Pan the camera parallel to the view. |
| `F` | Recenter the camera on the quad. |
| `Esc` | Exit the application. |

The **Assignment** panel shows the average FPS and lets you toggle **Show Grid** and **Show World Axes** independently. The **Sampler** menu controls the texture.

| Sampler | What you will see |
| --- | --- |
| Wrap with Bilinear filtering | The texture repeats past its edges, with smooth filtering within and between mip levels. |
| Clamp with Bilinear filtering | The edge texels extend beyond the texture bounds, with the same smooth filtering. |
| Wrap with Point filtering | The texture repeats with hard texel edges and discrete mip levels. |
| Clamp with Point filtering | The edge texels extend beyond the bounds, with hard texel edges and discrete mip levels. |

To compare samplers, leave the simulation stopped and switch between **Wrap** and **Clamp** while looking at the quad's border. Zoom in to compare **Point** and **Bilinear** up close, or zoom out to observe mip filtering.

## Editor tools

| Window | Controls and effects |
| --- | --- |
| **Windows → FPS Graph** | **Play** starts or resumes the animation. **Stop** freezes it in place. **PlayOneFrame** advances the simulation once and leaves it paused. **Time scale** changes animation speed. **Max FPS** sets an additional frame-rate cap, with `0` disabling that cap. The graphs show real frame times in seconds and milliseconds. |
| **Windows → Console** | **Play**, **Stop** and **PlayOneFrame** each add one entry. Use **Log**, **Warning** and **Error** to filter messages, **Auto-scroll** to follow new entries and **Clear** to empty the history. |
| **Windows → Hardware** | Shows GPU and Direct3D 12 capabilities, system RAM and CPU information. Video memory data updates every half second. |

The editor and camera use real frame time, while animation uses the game clock. This lets you move the camera, inspect the quad and change samplers while the simulation is stopped or running at a different speed.

## Additional Funcionality

### 1. FPS Graph and frame timing

#### 1.1. Engine timer

`EngineTimer` uses `std::chrono::steady_clock` to measure the real time between frames. Each call to `Tick()` records how many seconds have elapsed since the previous tick. The engine uses this unscaled delta for camera movement and frame statistics. Since the measurement runs from one tick to the next, it includes time spent presenting the previous frame and waiting for the frame-rate cap. [Engine timer](Utils/EngineTimer.cpp) · [Frame loop](Application.cpp)

#### 1.2. Game timer

`GameTimer` takes the engine delta and decides whether to advance the simulation. On an active update, it multiplies the real delta by **Time scale** and adds the result to the accumulated game time. For example, a 16 ms engine frame at `0.5x` advances the simulation by 8 ms. **Stop** suspends simulation updates while the camera and interface continue to run. **PlayOneFrame** schedules one scaled simulation update on the next engine frame and then leaves the simulation paused. The size of that step comes from the measured frame interval. [Game timer](Utils/GameTimer.cpp)

#### 1.3. Reading the graphs

The engine keeps the most recent **100 frame times** in a circular history. Both histograms display the same samples in chronological order, with the editor converting seconds to milliseconds for the second plot. **Average FPS** is the reciprocal of the mean frame time, so an average of about `16.67 ms` corresponds to `60 FPS`. Taller bars indicate longer frames and make spikes easy to spot. [Frame statistics](Application.cpp) · [FPS Graph panel](Modules/ModuleEditor.cpp)

**Max FPS** sets a frame-time budget. At `30 FPS`, the budget is about `33.33 ms`. A frame that takes `20 ms` leaves roughly `13.33 ms` for the engine to wait. Setting the cap to `0` disables this extra wait. The swap chain still presents with vertical sync enabled. Try comparing `0.5x` and `2x` at the same FPS cap. The quad changes speed while the graphs continue to report real frame times. [Frame limiter](Application.cpp) · [Frame presentation](Modules/D3D12Module.cpp)

### 2. Logger and console

The application owns a single `Logger` that sends messages to the Windows debugger output and keeps the most recent **2,000 entries** in memory by default. Each entry stores the message and its severity. A `std::deque` lets the logger add new messages at the back and discard the oldest from the front when it reaches capacity. The `LOG`, `LOG_WARNING` and `LOG_ERROR` macros also include the source file and line when a message needs that context. [Logger interface](Utils/Logger.h) · [Logger implementation](Utils/Logger.cpp)

Open **Windows → Console**, then press **Play**, **Stop** or **PlayOneFrame** in **FPS Graph** to see one entry per action. The console uses severity to color and filter messages without changing the saved history. **Auto-scroll** follows new entries while you are at the bottom, so you can scroll up to read older ones. **Clear** empties the in-memory history. [Editor console](Modules/ModuleEditor.cpp)

## Additional Comments

1. **Shared frame setup.** `D3D12Module::preRender()` transitions the back buffer from `PRESENT` to `RENDER_TARGET` and prepares the render and depth targets. `postRender()` transitions it back to `PRESENT`, submits the command list and presents the frame. Each exercise records its own draw commands between those steps, so the state transitions and submission code are shared. [D3D12Module](Modules/D3D12Module.cpp)
2. **Separate upload commands.** `ModuleResources` has its own command list and allocator so it can record and submit buffer and texture uploads independently of the frame's draw commands. Uploads use the same direct queue, and the module waits for each upload to finish before reusing its allocator or releasing the staging resource. [ModuleResources](Modules/ModuleResources.cpp)
3. **Camera updates in real time.** `Module::updateUnscaled()` runs every active engine frame using the real delta time. The camera and input use this hook so camera movement remains available when the simulation is stopped and keeps the same speed when the game time scale changes. [Module](Modules/Module.h) · [Frame loop](Application.cpp)
4. **Input state tracking.** `ModuleInput` uses DirectXTK's `KeyboardStateTracker` and `ButtonStateTracker`. They compare the current input with the previous sample and expose press and release transitions, so the engine can respond to a new key press or mouse click without keeping a separate previous state for each key or button. [ModuleInput](Modules/ModuleInput.cpp)
