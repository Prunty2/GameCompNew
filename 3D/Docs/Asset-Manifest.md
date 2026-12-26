# The Sound • Unreal 5 desktop edition

Only the Unreal build cooks `Content/Sound`. Source geometry is authored in Blender using the reproducible scripts under `Art`. Geometry uses metres in Blender and centimetres in Unreal. Each named object set becomes one static mesh package. The source art at `2D/src/assets/player-boat.png`, the two dock paintings, rig icon, fish sheets and fishing backgrounds provided the visual references.

| Authoring file | Cooked assets | Use |
| --- | --- | --- |
| fleet.py | Boat, Buoy, Skipper, LeftLeg, RightLeg, Fishmonger, Mechanic, Hook | Working boat with anti-fouling paint, tyre slings and cabin fittings, tethered marker, articulated skipper, vendors and tackle |
| fleet.py | Bluegill, Perch, Pike, Snapper, Kingfish, Tuna | Six fish with procedural tail movement |
| port.py | Brindle, Gloam, Rig, Pine, Rock | Towns, deep piles, paneled deck, working winch, pipe manifold, offshore platform and instanced shore dressing |
| basin.py, survey.py | Coast, Seabed | Continuous submerged basin and shoreline, grass and rocky habitat patches, forested headlands and separate close-up fishing stage |
| reefs.py | Snags, Wreck, Reef, Legs | Submerged features for the four habitats |
| effects.py | Water, Wake, Bubble, Line, Skylight | Adaptive surface grid, airborne spray droplet, air bubbles, fishing cord and underwater light |
| materials.py, sea.py | M_Paint, M_Scale, M_Shore, M_Sea, M_Foam, M_Bed, M_Cord, M_Air, M_Depth | PBR weathering, bed caustics, vegetation movement, Single Layer Water, airborne spray and underwater scattering |
| Art/Brand/fshing-wordmark.png | Wordmark | Existing transparent title texture imported as non-streaming UI art |
| Art/Brand/icon.icns | Mac AppIcon | Existing fish emblem extracted into the transient Xcode asset catalogue |

The files in `Art/Brand` are exact copies of the 2D title and Mac icon. Keeping them here lets the Unreal material bake and packaging scripts run with just the 3D project.

Shipyard revision. Boat has 60,158 triangles. Brindle, Gloam and Rig have 87,576, 87,064 and 74,816 respectively. The deck remains at 1.5 m and supporting piles extend to −5 m. The crew, vendors and leg pivots retain their placement contract.

The material bake preserves linear base colour, metallic, roughness and emission from Principled materials along with split normals. Unreal supplies atmospheric sky, clouds, indirect light, reflections, shadows, exposure and grading. The runtime mixer in `Soundscape.cpp` synthesizes non-musical effects from speed, walking, water and line events. No recorded music, additional sound files or external asset packs are required. See [the Unreal workflow](../SKILL.md) for regeneration.

The 493,000-triangle Coast includes both sides of the waterline. Its Blender export also writes the matching 169 × 169 elevation grid to `Source/Fshing/Survey.h`. Positive samples are metres below the surface after conversion from decimetres. The chart uses interpolated soundings to paint its 1660 × 1500 colour layer once per game. The material for Coast uses the spare emission channel for blade flex.

Water has 686,792 triangles. Spacing is 15 cm around the boat and increases toward the horizon. A 320 × 320 linear BGRA8 field transmits the current wave height, two spatial derivatives and foam to the ocean shader. It is computed in memory without a texture asset. Wake is a 20-triangle droplet, instanced up to 320 times for ballistic spray. All foam, including propeller churn, is shaded on displaced water. No wake strips remain.
