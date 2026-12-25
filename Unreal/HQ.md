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

## Original release evidence for PR #147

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
| HQ | Marine surface, materials, runtime scene, camera, build and brief | Render sail, turn, calm, dive and rig on Metal and compare to original captures | Passed. Final native replay averaged 59.4 fps including captures at 1440 × 810 and 94% internal resolution |
| Navigation | Voyage sailing, helm dynamics and replay steering | Stable docking, reversing, braking, campaign replay | Passed. Base cruise stop 9.15 m. Sampled 1.44 million movement steps |
| Fisheries | Voyage trade, objectives and fights | Repeatable incentives, fight variety, tested save continuity | Passed. 112 fight comparisons, 40 pricing days and the 153.94 s route |
| Survey | Blender basin and shared coast/depth data | Detailed topography and connected underwater habitat | Rendered 493,000 triangles and verified surveyed depths |
| Cartography | Helm UI using survey and voyage data | Navigable, readable chart and HUD at both sizes | Chart rendered at 1440 × 810 and 1152 × 864 |
| Shipyard | Blender ports, rig and vessel detail | Convincing silhouettes, materials, scale and fittings | Nine Blender exports checked and cooked. Lighting and winch view corrected after inspection |
| QA | Separate visual and playability review after integration | Repeat audit after corrections | Two passes. Corrected shore occlusion, departing prompts, lure depth, buoy lift, visibility of outer crests and framing of the winch |

### Findings and changes

- The old shared material multiplied every surface by the same two sine patterns. The new materials vary worn painted surfaces in model space and retain the metal, rubber, wood and glass properties from Blender. The water uses Unreal's Single Layer Water shading with absorption and scattering. The distant reflection filter reduces shimmer.
- The original boat could rotate 114 degrees in one second at rest. From 11 m/s it stopped in 2.84 m. The rudder now needs flow, steering reverses astern and the helm reports speed over ground and stopping distance. The starter boat takes 1.88 s to stop at cruise.
- The old mesh travelled with the boat. The wake test now measures a 34 cm disturbance near the hull and an 8 cm wave beyond the beam at 9 m/s. Less than 1% of the test's wave energy remains eight seconds after stopping. The test checks the world-space trail on a turn at 30 and 60 frames per second.
- Selling at the nearest port used to dominate navigation. An order for two Pike on the first day now earns 154 shells at Gloam and 122 at Brindle. The chart compares the actual payouts. After the rig reward, new orders keep the markets useful.
- All fights formerly repeated the same timing. At each run, giving line protects the tackle. Countersteering also retains progress and boosts the next lull. Across 112 encounters the mean landing time fell from 5.30 s to 3.85 s with active countersteering. The delayed-response test averaged 6.02 s.
- Independent checks exercised 100,000 save inputs, 224 targeted catches and eight campaign update rates. A camera sweep found coastal obstructions, so the chase camera now moves above the stern at the boundaries. A second audit found the player covering the winch. A shoulder view, relocated prompt and work light fixed the approach and reward views.

The wakes use a local surface simulation. The vessel follows the swell at five sample points for heave, pitch and roll while the planar motion model drives navigation. The lure sequence still uses a dedicated close-up habitat with its depth gauge scaled to the ground sounding. The chart displays a direct bearing. Players steer around structures. The vessel, skipper and terrain retain some stylization.

### Living Sound acceptance

The final Mac Development build passed the local signature check. The cooked game finished with the winch online, tag delivered, 223 shells and a new catch at Outer Gloam. The second visual review confirmed the lettering and reward were clear. A small, sharp boom shadow remains visible beside the stern in direct light. The native application and review captures stay local, outside Git.

| Command from project root | Result |
| --- | --- |
| `Unreal/Tools/build.sh` | Passed on UE 5.9 |
| `Unreal/Tools/package.sh` | Passed. The final cook reported zero errors and zero warnings |
| `codesign --verify --deep --strict Unreal/StagedBuilds/Mac/Fshing.app` | Passed on this Mac |
| `Unreal/Tools/review.sh "$PWD/Unreal/StagedBuilds/Mac/Fshing.app/Contents/MacOS/Fshing"` | ASan and UBSan suites passed. Captured 18 campaign and 3 controller views. The controller test exercised steering, braking, reverse, walking, settings and reload on a private slot |
| `npm run check` and `npm run build` | Type checking, 179 unit tests and production build passed |
| `npm run test:e2e` | 43 of 44 passed. The same browser line-snap assertion at e2e/game.spec.ts line 522 fails in the original build and in the isolated main-branch reproduction above |

HQ integrated both review rounds. The screenshots compare the original release, five editor iterations and two packaged runs. The 7.5 s wake film uses the packaged game with deterministic controls. This is automated playtesting. A longer human playtest and Windows packaging remain unverified.
