# RealEngine

[Русская версия](README.ru.md)

RealEngine is a compact, open-source 2D game engine with a dockable visual editor, written in C++20. It combines a hierarchical scene model, sprite rendering, native gameplay scripts and a custom fixed-step physics system. The project was developed as a university coursework project and includes a playable auto-runner, **RealDash · Phase Relay**.

![RealEngine editor with the RealDash scene](docs/screenshots/editor.png)

## Features

- **Visual editor:** dockable Hierarchy, Inspector, Viewport, Game, Project and Console panels; transform gizmos, component editing and asset drag-and-drop.
- **Scene model:** persistent 64-bit entity IDs, parent-child relationships, local and world transforms, typed components and JSON scene files.
- **Rendering:** layered sprites, affine transforms, texture caching, tint/opacity, texture flipping, and an independent editor camera.
- **Runtime:** isolated Play/Stop scene copies, camera rendering, scene transitions and restart requests.
- **Physics:** static, kinematic and dynamic bodies, world-space AABB collision resolution, gravity, forces, impulses, triggers and contact events, fixed time step and adaptive substeps.
- **Native C++ scripting:** registered behavior classes, per-entity instances, lifecycle callbacks, input and gameplay API.
- **Additional runtime services:** Raycast/BoxCast/overlap queries, reversed gravity, screen-space HUD and audio playback.

## Build and run

The tested primary configuration is Windows x64, MSVC, Debug. Install Git, CMake 3.20 or newer and Visual Studio Build Tools with C++ desktop development support. The initial CMake configure requires network access to fetch the pinned dependencies. Node.js is optional and only needed to regenerate the RealDash assets or scene.

From PowerShell:

```powershell
git clone https://github.com/Infantiefling/RealEngine.git
cd RealEngine
cmake -S . -B build
cmake --build build --config Debug
.\build\Debug\RealEngine.exe
```

These paths assume a Visual Studio multi-configuration generator. Other generators use different executable paths. The source uses portable libraries, but this README does not claim verified macOS or Linux support. Keep the `assets/` directory available in the project tree; the resource manager searches for it relative to the executable. CMake copies the editor font next to the executable.

## Editor workflow

Create an entity in Hierarchy, select it and add components in Inspector. Drag objects in Hierarchy to establish parent-child relationships. Assign PNG/JPG textures from Project to the Texture Path field. Save the scene and press Play to test a separate runtime copy; Stop restores the original editing state.

| Panel | Purpose |
| --- | --- |
| Hierarchy | Scene tree, creation, selection and parenting |
| Inspector | Entity properties and components |
| Viewport | Editing camera, object picking and transform tools |
| Game | Primary camera, runtime input and HUD |
| Project | Asset navigation and scene opening |
| Console | Runtime messages and errors |

| Shortcut | Action |
| --- | --- |
| Ctrl+N / Ctrl+O | New / open scene |
| Ctrl+S / Ctrl+Shift+S | Save / save as |
| F2 / Delete | Rename / request deletion in Hierarchy |
| G / R / S | Move / rotate / scale in Viewport |
| F | Focus selected entity in Viewport |
| Middle mouse / wheel | Pan / zoom editor camera |

Use **View → Reset Layout** to restore the default docking arrangement. Scene-editing commands are unavailable during Play.

## Write your own C++ behavior

For example, create `examples/platformer/scripts/Spin.h`:

```cpp
#pragma once
#include "scripting/Script.h"

namespace real {
class Spin final : public Script {
    void OnUpdate(float dt) override {
        auto& ctx = Context();
        if (auto* t = ctx.GetComponent<TransformComponent>(ctx.Self()))
            t->rotation += 90.0f * dt;
    }
};
}
```

Include `Spin.h` in `examples/platformer/scripts/RegisterPlatformer.cpp` and add `registry.Register<Spin>("Spin");` inside `RegisterPlatformerScripts`. Rebuild, then select **Add Component → Script → Script Name → Spin** in Inspector. For separate `.cpp` files, add them to the CMake `platformer_scripts` target.

See [Scripting API](docs/Scripting.md) for lifecycle, input, physics, spatial queries, HUD, audio, registration and lifetime rules. The API guide is currently in Russian. The engine ships with 12 registered example behaviors; these are examples, not a fixed limit on the number of script classes you can write.

## Demo: RealDash · Phase Relay

![Spider mode and the optional secret coin](docs/screenshots/realdash-spider.png)

RealDash is an editable neon auto-runner inspired by the genre of Geometry Dash, with original procedural artwork and synthesized audio. Open `assets/scenes/RealDash.scene.json` from Project (or choose `scenes/RealDash.scene.json` in the scene picker), press **Play** and focus Game.

- **Space / Up / left mouse:** jump as the cube or instantly switch surfaces as the spider while grounded.
- Pink and cyan portals switch character forms; pads boost jumps; spikes restart the run.
- Finish the level with or without the optional coin. Both routes take approximately 17.45 s at the final running speed of 360 world units/s.
- Press an action button after completion to replay; Stop restores the edit scene.

The game uses native scripts outside the engine core and an ordinary JSON scene. See the [game guide](examples/realdash/README.md) (Russian) for route details and resource generators. Additional technical examples: `PhysicsLab.scene.json` and `ScriptLab.scene.json`.

## Tests

```powershell
ctest --test-dir build -C Debug --output-on-failure
.\build\Debug\GraphicsTests.exe --pixels
.\build\Debug\RealDashTests.exe assets
```

Six registered CTest programs cover scenes, graphics geometry, serialization, physics, scripting and RealDash. The separate graphics invocation creates a window and reads pixels from the GPU. The RealDash test drives both routes using input, including timing offsets; the final development run reported all six CTest programs and all six route runs passing.

## Project layout

```text
src/
  core/            Engine loop
  editor/          Dockable UI and style
  scene/           Entities, components, geometry, runtime session
  graphics/        Sprite renderer, texture cache, HUD
  physics/         Physics solver and spatial queries
  serialization/   JSON scene persistence
  scripting/       Script registry, context, lifecycle and input
  audio/           Sound effects and streamed music
assets/            Scenes and game media
examples/          Platformer scripts and RealDash game
tests/            Automated tests
docs/             Scripting guide and screenshots
```

## Current limitations

The physics solver uses world-aligned AABBs and pairwise collision checks; it does not implement friction, restitution, rotational rigid-body dynamics or full continuous collision detection. Spatial queries scan scene entities. Components are a compile-time set, one native script can be assigned per entity, and script changes require rebuilding. Arbitrary script fields are not serialized. Scene-level Undo/Redo and a standalone game-export pipeline are not implemented. RealDash music is a background loop, not a beat-synchronized level.

## License

Original project code is licensed under [MIT](LICENSE). The bundled Noto Sans font is under SIL OFL 1.1; the RealDash PNG/WAV assets are under CC0 1.0 as documented in the game guide. Dependencies retain their own licenses. See [third-party and media notices](THIRD_PARTY_NOTICES.md).
