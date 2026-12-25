---
name: fshing-unreal
description: Build, playtest and visually compare the Unreal edition of FSHING. Regenerate the Blender models and Unreal materials when art changes.
---

# The Sound production workflow

Read the root collaboration rules, [game brief](../Docs/Game-Brief.md), [asset manifest](../Docs/Asset-Manifest.md) and [studio board](HQ.md). Verify branch, owners and working tree. Keep the browser project and native game independent.

## Build and play on macOS

The helper scripts run from any directory. They default to the installed Unreal Engine 5.9 at `/Users/Shared/Epic Games/UE_5.9`. Set `UE_ROOT` to the engine installation containing the Engine folder for a different path. Xcode, its Metal compiler and the platform SDK must be available. The game uses checked-in Unreal packages. Blender is only needed when regenerating art.

From the repository root run these commands in order.

```sh
Unreal/Tools/build.sh
Unreal/Tools/play.sh
```

The entry map is empty in the editor viewport. Play starts the game mode, which constructs the set and active camera. The command opens game mode directly. Exit through P then Q.

To produce a standalone local Development build, close the game and run `Unreal/Tools/package.sh`. The signed local app is `Unreal/StagedBuilds/Mac/Fshing.app`. Keep the staged app and its contents together. Do not commit build products or local saves.

## Verify and repeat

1. Run `Unreal/Tools/review.sh` after building. Pass the absolute path of the packaged executable inside the app bundle to test the cooked game. The script runs the sanitizer-enabled voyage, fisheries and wave tests, the rendered campaign and a separate controller test. It checks pass markers as well as exit status because some platforms ignore an Unreal exit code.
2. Inspect `Unreal/Saved/Review` for logs. Use the screenshot paths reported by the game. Editor captures go to `Unreal/Saved/Screenshots/MacEditor`. The native Mac build writes under `~/Library/Containers/org.fshing.TheSound/Data/Library/Application Support/Epic/Fshing/Saved/Screenshots/Mac`. Review runs never write the normal voyage save. The controller test creates and deletes a unique slot.
3. Use the 1440 × 810 route for side-by-side comparisons. Check the title, Sunward buoy, chart, lure, line fight, two piers, markets and open-water rig profile. Compare against the original wordmark, hull, day docks, underwater artwork and rig icon in `src/assets`. Verify the transom reads left to right, hands and boots clear the deck and the rig can be identified before docking. The 1152 × 864 input run exercises the chart, contrast, mute, reduced motion, persistence, docking, walking, boarding, throttle, steering, braking and reverse.
4. Check a cold start and a warm run. Identify shader preparation separately from rendering cost. Confirm failed catches can be retried, gear unlocks the next route and the tuna reward happens once. Ask an independent reviewer to inspect the same views and test accessibility, old save and performance assumptions before handoff.
5. Run the repository checks in the root rules. Record exact results, changed asset names and scope. Never stage screenshots, engine caches or binaries as part of the model export.

## Modify art

Author in metres with +X forward and Z up. Positive Y is screen right for a camera looking down +X in the game. Check lettering from that camera. Keep the pier surface at Z 1.5, the walking rectangle clear, and rig controls reachable. Each Blender module exposes `build(name)` in an empty scene. Use smooth shading and weighted normals on worn bevels. Keep functional paint, glass, metal, rubber and wood separate. Inspect the silhouettes at actual camera distances before detailing them.

After an editor build, run `Unreal/Tools/bake.sh` with Blender 5.3 on PATH. It evaluates Blender geometry, reverses face winding for Unreal, packs per-corner data, builds static meshes and regenerates materials. Intermediate files stay in Art/Build. UV0 contains roughness and metallic, UV1 contains emission strength and local height, and UV2 contains local XY in metres. The painted surface uses vertex colour. Put a new identifier in Art/export.py, document its owner and import, and connect it in HarborScene.cpp. For an isolated geometry iteration, pass the model name after `--` to the exporter and `-Only=Name` to the BakeFleet commandlet. Rebuild the complete set before delivery.

### Marine iteration

Keep the model and material phases together. `Source/Fshing/Swell.h` defines the shared swell. `Art/sea.py` reads that table during the shader bake. After changing it, rebuild both C++ and M_Sea. The clip grid in effects.py, WakeField.h and the sampling coordinates in sea.py all use 15 cm cells. The 60 Hz wake solver writes a world-aligned field and the material renders only its current window. Each run records a straight approach, a turn at speed and settled water. Compare the residual wash to the path the transom took. Confirm the test for propagation beyond the beam still passes.

For a geometry subset use `blender -t 4 -b --factory-startup --python-exit-code 1 -P Unreal/Art/export.py -- Coast Boat` and pass `-Only=Coast+Boat` to BakeFleet. Coast regenerates Survey.h. Rebuild the editor after a changed survey before reviewing the chart. Set `FSHING_SHADER=M_Shore+M_Sea` for the Python commandlet in Tools/bake.sh to limit material generation and skip the logo. The material editor can report a missing input while the new water output is still unwired. Verify the completed graph on Metal in the game and the package cook. Any fallback in either of those logs is a failure.

The Development executable also accepts `-WakeFilm -windowed -ResX=1440 -ResY=810 -ForceRes -unattended -nosplash`. It bypasses player saves and records 225 frames from the 60 Hz steering trial into the WakeFilm subfolder of the screenshots directory. Play these at 30 fps. Use the packaged captures for handoff. In an uncooked editor, shader preparation can affect the first seconds of the underwater view.
