# FSHING 3D • Development board

HQ owns the integration branch `codex/fshing-3d-archipelago`, brief, manifest, build, acceptance and commits. The ten disciplines share a chart and model contract. Browser work retains ownership of its existing code and saves.

| Studio | Owner | Work and dependency | Status and evidence |
| --- | --- | --- | --- |
| Gameplay | Simulation | Trade, line fights, campaign and save validation from the brief | Complete. Control replay reached free play after delivering the tag |
| Physics and movement | Simulation | Fixed steps, buoy deflection and walk bounds from Waterfront | Complete. Cross-rate, passage and collision checks passed |
| Models | Shipyard | Boat, floats and six fish in Art/fleet.py, based on FSHING art | Complete. Corrected deck overlap and mirrored stern text |
| Characters | Shipyard and HQ | Hip pivots and posed vendors in fleet.py, runtime gait in HarborScene.cpp | Complete. Distinct fishmonger and mechanic in second pass |
| Environment | Waterfront | Brindle, Gloam, oil rig and dive landmarks from chart coordinates | Complete. Verified access lanes, shop signs, winch and deep-water braces |
| Terrain | Basin | Shore clearance and underwater sightlines from simulation bounds | Complete. 264,692 shore and 84,864 seabed triangles |
| Materials and lighting | HQ | BakeFleet, Art/materials.py and HarborScene.cpp from Blender corners | Second pass complete. Tuned caustics, light falloff, camera and sky |
| UI and UX | Helm | Navigation, shops, title, accessibility, fight cues from Voyage.h | Second pass complete. Adjusted dock and shop guidance |
| Audio | Sound | Reactive sound from simulation events in Soundscape.cpp | Complete. Bounded 16-voice mixer, mute and independent signal checks |
| Performance | HQ | Instance pines and rocks, profile the replay on Metal | Native Development replay averaged 68.9 fps at 1440 × 810 including captures |
| QA | Independent inspector | Fuzz saves, exercise controls, audit both sets of captures | Two passes complete. Findings incorporated into camera, signage, lure and input |
| Release | HQ | Confirm native package, repeat key and campaign checks | Complete. Local signature, 12 campaign frames, controller input and isolated save reload passed |

## Decisions from the reviews

1. The original boat art established the high bow, blue hull, ivory cabin, sloping window and deck crane. The Blender bow and aft views exposed deck penetration and a blank transom. The first game view then showed that the registration read backwards at the helm.
2. Brindle and Gloam retain warm lamps and timber piles. A low winch beneath the rig acts as the interaction point. Review revealed a cropped tower, camera intersections on side approaches and concealed clerks. The follow camera now adjusts to quay distance and rig bearing.
3. The original shoal has a bright waterline, blue-green depth falloff and plant cover along the sides. The first Unreal pass had a flat background. The second added submerged landmarks and scattering. The final pass reduces repetitive surface highlights and adds a high-contrast lure bead.
4. The first title used a texture before it was ready. It now uses a non-streamed wordmark and an editor loading fallback. Input verification runs against the player controller on a private save slot. Campaign verification uses the fixed-step model and the same rendered game.

See [SKILL.md](SKILL.md) for repeatable verification, export and handoff.

## Release evidence

The signed Mac Development app at `Unreal/StagedBuilds/Mac/Fshing.app` contains game data, the existing fish icon and the cloud material. It is local to this machine and excluded from Git. The editor and the app both ran the route. The final native review delivered the tag, received 150 shells, finished with 179 shells and landed a further catch after the award. The controller test covered Enter, Tab, P, M, H, R, E and W at 1152 × 864. The chart, shops, underwater fights and camera were reviewed visually. The tests simulate game or controller input. No manual listening test, extended session, Windows packaging, notarization or external playtest was performed.

From the repository root the final checks were as follows.

| Command | Outcome |
| --- | --- |
| `Unreal/Tools/build.sh` | Editor build passed |
| `Unreal/Tools/package.sh` | Mac cook and stage passed, local code signature verified |
| `Unreal/Tools/review.sh "$PWD/Unreal/StagedBuilds/Mac/Fshing.app/Contents/MacOS/Fshing"` | Sanitized C++ checks and both in-game runs passed. 140.79 seconds of simulated play |
| `npm run check` | TypeScript and 179 unit tests passed |
| `npm run build` | Browser production build passed |
| `npm run test:e2e` | 43 of 44 passed twice. The original line-snap test missed the transient retracting state at e2e/game.spec.ts line 522 |
| `E2E_PORT=4274 npm run test:e2e -- -g 'a snapped line' --repeat-each=3 --workers=1` in an isolated export of origin/main at 1fcdaad | Same failure in all three runs. Browser source and tests were unchanged |

The original design references are in the repository. The Enhance workflow guided Blender and Unreal review. Matching visual versions of Observe and Yoink were unavailable. HQ compared images directly and the independent inspector audited both passes. The native sound effects use a procedural mixer. The generated water recording could not be materialized locally and is absent from the build.

## Living Sound overhaul • codex/living-sound

HQ coordinates the follow-up to PR #147. Ownership below applies to this branch only. Each studio hands its changes to HQ for integration and commits.

| Owner | Files and dependencies | Acceptance | Status |
| --- | --- | --- | --- |
| HQ | Marine surface, materials, runtime scene, camera, build and brief | Render sail, turn, calm, dive and rig on Metal and compare to original captures | In progress |
| Navigation | Voyage sailing, helm dynamics and replay steering | Stable docking, reversing, braking, campaign replay | Passed. Base cruise stop 9.15 m. Sampled 1.44 million movement steps |
| Fisheries | Voyage trade, objectives and fights | Repeatable incentives, fight variety, tested save continuity | Passed. 112 fight comparisons, 40 pricing days and the 153.94 s route |
| Survey | Blender basin and shared coast/depth data | Detailed topography and connected underwater habitat | Rendered 493,000 triangles and verified surveyed depths |
| Cartography | Helm UI using survey and voyage data | Navigable, readable chart and HUD at both sizes | Chart rendered at 1440 × 810 and 1152 × 864 |
| Shipyard | Blender ports, rig and vessel detail | Convincing silhouettes, materials, scale and fittings | In progress |
| QA | Separate visual and playability review after integration | Repeat audit after corrections | Pass one found four issues. Fixes applied for approach cues, shore occlusion, lure depth and buoy lift |
