# FSHING 3D • Development board

HQ owns integration, the brief, manifest, game build, acceptance and commits on codex/fshing-3d-archipelago. Work in Unreal only. Do not touch browser code. Open desktop and browser work retains ownership of those systems.

| Studio | Owner | Task and dependency | State |
| --- | --- | --- | --- |
| Gameplay | Simulation | C++ rules, finance, progression and tests against the brief | Assigned |
| Physics and movement | Simulation | Hull, pedestrian bounds and hook control using fixed steps | Assigned |
| Models | Shipyard | Reference boat, floats and fish in Art/fleet.py | Assigned |
| Characters | Shipyard | Skipper and dockworker articulation | Assigned |
| Environment | Waterfront | Two towns, coastline and oil platform in Art/port.py | Assigned |
| Materials and lighting | HQ | Blender export, Unreal shaders, fog, sky and water | Active |
| UI and UX | Helm | In-game instruments and actions after simulation contract | Queued |
| Audio | Sound | Engine, sea, gear and feedback after gameplay events | Queued |
| Performance | HQ | Instance scenery and profile the live build | Queued |
| QA | Independent inspector | Exercise progression, audit captures and retest changes | Queued |

## Integration

Blender authors in metres, Z up, +X forward. Export maps Blender Y to Unreal Y by explicit conversion. HQ imports evaluated geometry and Principled base colour, metallic, emission and roughness. Asset names are case sensitive. Visual review uses fixed opening, port, dive and platform views. The first checkpoint is a compiled project, followed by art integration and playtesting, then a clean review build.
