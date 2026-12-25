# FSHING asset manifest

This file is the generation and runtime record for art used by the current build. Prompts below are historical. The **Current runtime set** table is the live import list.

The initial authored visual set was generated with GPT Image 2.0 on 24 July 2026. The original fantasy-fish atlas was generated with OpenAI's built-in image-generation tool on 31 July 2026 and was superseded by the real-species sheets on 14 August 2026. The surface-school cue atlas and polarized-water lens were generated with the built-in GPT Image tool on 5 August 2026. The tugboat steam atlas was generated with the built-in GPT Image tool on 6 August 2026. The square FSHING logo was generated with the built-in image-generation tool on 14 August 2026. No bitmap, SVG, icon, texture, panel, button, logo, scenery plate, or game sprite was created with drawing code.

Authoring originals are preserved outside the production bundle. Runtime copies live in `src/assets/` and `src/audio/` and are explicitly imported by TypeScript, CSS, or `index.html`. HTML and CSS arrange and label the generated interface surfaces. Canvas draws the simulation, camera, line, wake, water movement, visibility, and accessibility indicators; it does not manufacture replacement UI art.

The boat, harbor pier, fish atlas, and world atlas were requested on a uniform `#FF00FF` matte. The renderer removes the atlas and boat mattes in memory; the harbor pier matte is removed during authoring so its long shoreline edge can be tightly cropped without changing the generated subject.

## Current runtime set

Vite `publicDir` is `false`. Only these files are imported.

**Audio (`src/services/gameMusic.ts`)**

| File | Role |
| --- | --- |
| `src/audio/Intro music.mp3` | Looping main-menu music |
| `src/audio/Game Music.mp3` | Looping gameplay music for the lake and Beach |

**Tauri packaging (`src-tauri/tauri.conf.json`)**

| File | Role |
| --- | --- |
| `src-tauri/fshing-icon-source.png` | Authoring source for the FSHING macOS/app icon: the distressed cream F from the wordmark on a navy textured ground with an orange accent |
| `src-tauri/icons/` | Tauri-generated macOS, Windows, iOS, Android, and size-specific icon variants |

**Canvas (`src/game/renderer.ts`)**

| File | Role |
| --- | --- |
| `lake-chart.png` / `lake-chart-night.png` | Lake panorama |
| `beach-chart.png` / `beach-chart-night.png` | Beach panorama (also Beach dock CSS backdrops) |
| `harbor-pier.png` | Lake piers, mirrored at Gloam |
| `beach-harbor-pier.png` | Beach piers, mirrored at the right shore |
| `player-boat.png` / `player-boat-expanded-cargo.png` | Player vessel before / from cargo tier 4 |
| `boat-steam-atlas.png` | Exhaust puffs |
| `fish-sunward-swim.png` / `fish-mosswater-swim.png` / `fish-gloam-swim.png` | Lake swim sheets |
| `fish-beach-surf-swim.png` / `fish-beach-bay-swim.png` / `fish-beach-reef-swim.png` | Beach swim sheets |
| `fishing-sunward-shoal.jpg` / `fishing-mosswater-pool.jpg` / `fishing-outer-gloam.jpg` | Lake underwater environments |
| `fishing-beach-surf.jpg` / `fishing-beach-bay.jpg` / `fishing-beach-reef.jpg` | Beach underwater environments |
| `fishing-line-limit-float.png` | Line-depth boundary floats |
| `surface-fishing-cues.png` | Surface school poses and hook cue |
| `polarized-lens.png` | Clear-water reveal under the boat |
| `fish-atlas.png` | Hook cell only |
| `world-atlas.png` | Night wake cell only |

**UI (`src/game/Game.ts`, `src/styles.css`, `src/harbor.css`, `index.html`)**

| File | Role |
| --- | --- |
| `fshing-wordmark.png` | Title and overlay identity |
| `fshing-logo.png` | Favicon and apple-touch icon |
| `fish-atlas-ui.png` | Lake market species icons |
| `fish-beach-atlas-ui.png` | Beach market species icons |
| `upgrade-beach.png` | Beach destination pictogram on the dockside Departures board |
| `upgrade-engine-boost.png` | Large Engine boost unlock card icon |
| `destination-lake.png` / `destination-oil-rig.png` | Lake return and unavailable Oil Rig pictograms on the dockside Departures board |
| `departures-wood.jpg` | Stretchable timber surface for the dockside Departures board |
| `dock-brindle-day.jpg` / `dock-brindle-night.jpg` | Brindle harbor backdrops |
| `dock-gloam-day.jpg` / `dock-gloam-night.jpg` | Gloam harbor backdrops |
| `ui-panel.png` / `ui-button.png` / `ui-icons.png` | Panel, primary button, 13 pictograms |
| `mouse-left-click.png` | White left-click mouse tooltip icon for fishing controls |
| `bin-icon.png` | Cargo release |
| `padlock-icon.png` | Locked cargo slots |

**Present in `src/assets/` but not imported**

| File | Status |
| --- | --- |
| `fish-atlas-v2.png` | Superseded fantasy nine-species atlas |
| `fishing-spots-atlas.png` | Retired surface landmarks |
| `job-freshness-fish.png` / `job-deliver-beacon.png` | Retired job-route pictograms |
| `fshing-wordmark copy.png` | Unused duplicate |

## Generation record

### `lake-chart.png`

- Runtime role: horizontal side-view panorama and parallax source
- Generated size: 1672 × 941
- Prompt: “Use GPT Image 2.0. Create a wide 16:9 illustrated background plate for a side-scrolling 2D browser game named FSHING. STRICT side-on landscape view, not top-down and not isometric. A long calm freshwater lake crosses the full image horizontally; crisp waterline at about 58 percent of image height; layered low wooded hills and reeds; small warm working harbor silhouette at far left; a colder lonely ferry landing light at far right; quiet overcast late-afternoon sky. Restrained editorial gouache and screen-print style, simplified shapes, subtle paper grain, muted slate blue, lake teal, warm cream and sparse safety-orange light accents. No boat, no fish, no characters, no text, no logo, no interface, no icons, no borders, no map, no labels. Full-bleed scenery, readable behind gameplay silhouettes, coherent horizontal parallax layers.”

### `lake-chart-night.png`

- Runtime role: composition-matched nighttime panorama shown throughout the night phase
- Generated source size: 1667 × 943; runtime size: 1672 × 941 to match the daytime panorama exactly
- Generation mode: OpenAI built-in GPT Image lighting/weather edit using `lake-chart.png` as the edit target
- Prompt: “Use case: lighting-weather. Asset type: runtime side-scrolling game panorama, nighttime counterpart to the supplied daytime lake background. Transform only the time of day from overcast daylight to a clear, atmospheric deep night. Preserve exactly the existing painterly illustrated texture, horizon, waterline, mountain ridges, shorelines, buildings, docks, reeds, trees, navigable empty lake space, and every object's placement and scale. Use cool blue-black moonlight, subtle silvery ambient glow, darker readable silhouettes, and restrained warm harbor lamps and reflections. Do not add a moon, boat, characters, creatures, text, UI, labels, borders, watermark, fog, vignette, spotlight, camera change, or new landmarks.”
- Runtime processing: resized to the daytime panorama's exact dimensions so both plates share the same camera crop and waterline calculations

### `beach-chart.png` and `beach-chart-night.png`

- Runtime role: unlockable Beach location panorama and its composition-matched nighttime plate
- Generated and runtime size: 1672 × 941 for both plates, exactly matching the lake panorama's runtime dimensions and horizontal camera scale while using the Beach plate's measured authored-waterline ratio
- Generated on: 14 August 2026 with OpenAI's built-in image-generation tool
- Generation mode: OpenAI built-in image generation. The daytime plate was regenerated from the previous Beach plate as a style, camera, right-lighthouse, palette, and scale reference while explicitly replacing its lake-like left quarter. The night plate is a lighting-weather edit of the accepted daytime plate. The first uninterrupted open-water row is authored at source row 593 of 941 (`593 / 941`) and registered separately from the lake ratio in the panorama projection; this exact row drives the shared boat, pier, fishing, and animated water-contact layers.
- Day prompt: “Use case: stylized-concept. Asset type: replacement production runtime panorama for the side-scrolling 2D browser game FSHING. Image 1 is a style, overall side-on camera, landmark scale, right-side lighthouse, painterly texture, palette restraint, and wide-aspect reference. Create a newly composed Beach location; do not copy its left-side buildings or shoreline. Scene/backdrop: one continuous calm coastal bay under quiet overcast late-afternoon light. Open ocean water spans the full width below one crisp, level painted waterline placed at exactly 61 percent of the image height. Broad pale sand and low windswept dunes run behind the water. The middle remains mostly open distant beach and low coastal vegetation for gameplay readability. Left quarter: replace the reference's entire left quarter with a clearly coastal Australian seaside scene. A low, broad, two-storey weatherboard surf lifesaving clubhouse with a deep veranda faces the beach, set back on pale sand dunes. Beside it is a separate small fish-and-chip kiosk with a restrained canvas striped awning and serving window. Include dune grass, beach fencing, a few low coastal shrubs, and a clear sandy shoreline landing at the extreme left where a separate gameplay pier sprite can connect. Do not paint any pier, jetty, dock, pilings, boathouse, warehouse, red gabled shed, marina, reed marsh, pine forest, or industrial harbor into the panorama. Right quarter: preserve the identity of one tall weathered cream lighthouse on a low dark rocky headland, clearly separated from the town. No second lighthouse. Style/medium: restrained editorial gouache and screen-print illustration matching Image 1: simplified shapes, soft dry-brush edges, subtle aged-paper grain, muted slate blue and sea teal, weathered cream, sandy ochre, muted coral accents, subdued contrast. Strict side-on landscape panorama, not top-down or isometric. Match Image 1's 1672 × 941 aspect ratio, camera height, small landmark scale, atmospheric depth, and full-bleed treatment. Composition constraints: left landmarks remain inside the outer left quarter; lighthouse remains inside the outer right quarter; the center stays calm and uncluttered; ample continuous ocean sits below the exact 61-percent waterline. No player boat, fish, people, vehicles, readable signage, text, logo, UI, icons, labels, borders, map, watermark, obstacles in open water, crashing waves, tropical palms, giant buildings, close-up structures, glossy 3D, photorealism, or cartoon outlines.”
- Night prompt: “Use case: lighting-weather. Asset type: runtime side-scrolling game panorama, nighttime counterpart to the supplied Beach daytime background. Image 1 is the edit target and authoritative composition. Transform only the time of day from quiet overcast late afternoon to atmospheric deep coastal night. Preserve exactly the existing camera, aspect ratio, painted ocean waterline, low veranda-fronted surf clubhouse, separate fish-and-chip kiosk and awning, sand dunes, beach fencing, coastal shrubs, clear left shoreline landing, open center, lighthouse, rocks, every object's placement and scale, and all open gameplay water. Use cool blue-black moonless ambient light, darker but readable silhouettes, restrained warm clubhouse window glow, a small warm kiosk glow, and one believable warm lighthouse lamp glow with subtle narrow reflections. Keep the exact restrained editorial gouache and screen-print texture, dry-brush softness, and aged-paper grain. Change only lighting and atmosphere. No moon, pier, dock, jetty, boat, fish, people, characters, readable text, UI, labels, borders, watermark, fog, vignette, broad lighthouse beam, camera change, geometry change, or new landmarks.”

### `player-boat.png`

- Runtime role: player vessel, strict side profile
- Generated size: 1536 × 1024
- Generation mode: GPT Image 2.0 style-transfer edit using the earlier boat as the subject reference and `lake-chart.png` as the painting-style reference
- Prompt: “Use GPT Image 2.0. Use case: style-transfer. Asset type: player boat sprite for a side-on 2D browser game. Input 1 is the existing boat and defines the subject, strict orthographic side-profile composition, right-facing direction, workboat proportions, cream cabin, blue hull, small crane, cargo crate, and tiny amber lamp. Input 2 is the lake panorama and is ONLY the required painting-style reference. Repaint the boat so it genuinely belongs in Input 2: quiet desaturated gouache, soft dry-brush edges, visible aged-paper grain, slightly hazy atmospheric color, restrained contrast, simplified shapes, muted slate-blue hull, weathered gray-cream cabin, sparse dull ochre details, and a small warm lamp. Reduce the crisp ink outline, sharp digital edge, saturated color, high micro-detail, and sticker-like contrast of Input 1. Keep the boat readable at 100–160 pixels but painterly and subdued. Preserve exactly one complete boat, strict side profile facing right, with no person. Place the isolated boat centered on a perfectly uniform full-bleed pure chroma-magenta #FF00FF matte. No water, wake, reflection, shadow, landscape, fog, text, UI, border, grid, or extra object outside the boat. The matte must have no texture, gradient, checkerboard, or lighting variation. Avoid: clip-art, cel shading, hard black contour, glossy 3D rendering, oversaturation, photorealism.”
- Final readability refinement: “Use GPT Image 2.0. Use case: style-transfer refinement. Input 1 is the current player boat sprite and must remain the same strict side-profile, right-facing workboat with identical silhouette, proportions, crane, crate, cabin, hull, and lamp. Input 2 is the lake panorama and remains the painting-style reference only. Keep the successful desaturated gouache, aged-paper grain, dry-brush softness, muted slate-blue and gray-cream palette, and atmospheric integration of Input 1. Make only one targeted adjustment for gameplay readability at 100–160 pixels: increase opaque paint coverage and local value contrast by about 15–20 percent, deepen the slate-blue hull and the cabin/crane shadow shapes, and make the cream cabin slightly more distinct from the distant shoreline. Keep edges painterly and soft; do not add a black contour, digital sharpness, saturated color, or high micro-detail. Preserve the small warm lamp accent. Exactly one complete boat centered on a perfectly uniform full-bleed pure chroma-magenta #FF00FF matte. No water, wake, reflection, shadow, landscape, fog, text, UI, border, grid, or extra objects. Avoid: transparency within the boat, washed-out ghostly values, clip-art, cel shading, glossy 3D rendering, oversaturation, photorealism.”

### `player-boat-expanded-cargo.png`

- Runtime role: second player-vessel sprite selected from cargo tier 4, adding a visible crate to the foredeck
- Generated and runtime size: 1536 × 1024
- Generated on: 24 August 2026 with OpenAI's built-in image-generation tool
- Generation mode: precise-object edit using `player-boat.png` as the authoritative sprite and the supplied placement annotation as a location-only reference
- Prompt: “Use case: precise-object-edit. Asset type: production player boat sprite variant for the side-on 2D browser game FSHING. Image 1 is the edit target and authoritative boat sprite; Image 2 is a location-only annotation showing the intended foredeck placement. Add exactly one additional cargo crate to the open front/foredeck section immediately to the right of the cabin and before the raised bow, at the location marked in Image 2. The new crate must match the existing rear crate on Image 1 in construction, weathered wood, muted ochre-brown palette, dark metal straps, diagonal plank bracing, painterly editorial gouache/screen-print texture, perspective, lighting, and local contrast. Scale it naturally to sit securely inside the lower foredeck, slightly smaller only if needed to fit without covering the cabin window or bow edge. Change only the addition of this one foredeck crate. Preserve Image 1 exactly otherwise: same 1536 × 1024 canvas and composition, identical full boat silhouette and position, right-facing strict side profile, hull, cream cabin, door, window, roof, lamp, crane, hook, rigging, exhaust stack, existing rear crate, colors, texture, sharpness, and perfectly uniform full-bleed pure #FF00FF chroma-magenta matte. Keep the full boat centered and entirely in frame. The new crate must visibly rest behind the cream gunwale/rail so it feels aboard the vessel, not pasted over the outside of the hull. Avoid water, wake, reflection, shadow, scenery, text, UI, arrow, red box, fish, people, extra cargo beyond the single new crate, transparency, matte gradients or texture, altered hull/cabin/crane geometry, camera changes, crop changes, glossy 3D, photorealism, or hard cartoon outlines.”

### `boat-steam-atlas.png`

- Runtime role: eight deterministic tugboat exhaust-steam variations in a strict 4 × 2 atlas
- Generated size: 1536 × 1024
- Runtime size: 768 × 512, downscaled uniformly for 2× gameplay rendering
- Generation mode: OpenAI built-in GPT Image generation, using `player-boat.png` for sprite treatment and scale context and `lake-chart.png` for palette and atmosphere
- Prompt: “Use case: stylized-concept. Asset type: production smoke-puff sprite atlas for the tugboat exhaust effect in the FSHING side-on 2D browser game. Image 1 is the player tugboat and authoritative painterly sprite treatment and scale context. Image 2 is the lake panorama and authoritative muted palette, paper grain, subdued contrast, and atmosphere reference. Create one strict 4 columns × 2 rows sprite atlas containing exactly eight distinct isolated white steam puffs, one complete puff centered in each equal cell. Variations should include: small round newborn puff; small lopsided puff; medium soft three-lobed cloud; medium flattened wind-swept puff; larger tall rising billow; larger wide trailing billow; broken two-lobed wispy puff; broad fading mature cloud. Restrained editorial gouache and screen print, soft dry-brush edges, subtle aged-paper grain, painterly white and pale gray-cream steam, simple readable silhouettes at 24–80 px gameplay size. Exact 4 × 2 atlas, eight equal cells, consistent visual weight and center alignment, generous padding, no overlap or artwork crossing cell boundaries. Each puff should occupy roughly 45–65% of its cell with clearly different silhouette and internal paint texture. Perfectly uniform full-bleed pure black #000000 across the entire canvas, intended for Canvas screen blend compositing. Keep the outer 8% of every cell pure black. Warm cream-white cores with cool pale blue-gray edges; luminous but subdued. No brown, charcoal, soot, or colored smoke. Exactly eight smoke sprites and nothing else; the black background must have no texture, gradient, glow, grid, dividers, or lighting variation; each puff must fade softly into pure black within its own cell. Avoid: boat, chimney, flame, sparks, water, scenery, text, labels, borders, grid lines, cell dividers, cast shadows, photorealism, glossy 3D, cartoon outlines, dark pollution smoke, watermark.”
- Runtime processing: the black field is removed visually with Canvas `screen` compositing; deterministic seeded selection, drift, rise, stretch, rotation, and opacity vary the authored puffs without redrawing them.

### `fish-atlas.png`

- Runtime role: original three-fish reference atlas; the hook cell remains in active use
- Generated size: 1254 × 1254
- Prompt: “Use GPT Image 2.0. Create a strict 2 by 2 sprite atlas for a side-on 2D fishing game. Every cell equal size and every object entirely inside its cell with generous padding. Top-left: round-bodied Reedfin with broad fan fins. Top-right: long Needle Pike with sharp pointed snout. Bottom-left: compact eerie Gloam Gill with forked tail and a single eye-like side marking. Bottom-right: simple J-shaped fishing hook with short swivel, no long line. All three fish in STRICT orthographic side profile facing right, with bold distinct silhouettes. Restrained editorial gouache/screen-print style, muted lake teal, cream, ink navy, and sparse orange accents. No labels, text, borders, cell dividers, bubbles, plants, scenery, water, shadows, or extra objects. Entire canvas behind all cells must be perfectly uniform full-bleed pure chroma-magenta #FF00FF with no texture, gradient, checkerboard, or variation.”

### `fish-atlas-v2.png`

- Authoring role: superseded static nine-species reference retained for provenance; no longer imported at runtime
- Generated size: 1254 × 1254
- Generation mode: OpenAI built-in image generation, using `fish-atlas.png` for sprite treatment and `lake-chart.png` for palette/painting context
- Prompt: “Create one original strict 3 × 3 sprite atlas for FSHING. Use the supplied fish atlas only for the restrained editorial gouache/screen-print treatment and the lake image only for its desaturated teal, cream, ink-navy and sparse amber palette. Put exactly one complete fish in each equal cell with generous padding, strict orthographic side profile facing right, no overlap, and a uniform full-bleed chroma-magenta matte. Row 1: round Reedfin with fan fins; tall Sun Perch with crest; slim Silver Dart with split tail. Row 2: long Needle Pike with pointed snout; heavy Mossback with leaf-like fins; snake-like Lantern Eel with a small lure. Row 3: Gloam Gill with fork tail and eye marking; wide Violet Ray with ribbon tail; armoured Abyss Crown with crowned head and pale sensory eye. Make all nine silhouettes immediately different at gameplay size. No text, labels, borders, grid lines, hook, water, bubbles, plants, scenery, shadows, extra objects, copied characters, or designs from another fishing game.”
- Originality note: species names, silhouettes, arrangement, palette direction, and prompt were authored specifically for FSHING. The output does not reproduce assets from *Cat Goes Fishing* or another commercial game.

### `fish-atlas-ui.png`

- Runtime role: transparent 3 × 3 neutral-pose derivative of the original nine real-species swim sheets for lake market listings and detail art; White Sucker uses its standalone UI derivative below
- Runtime size: 768 × 768 with authored alpha
- Processing: frame zero from each species row was mechanically cropped, chroma-keyed, proportionally resized with Lanczos filtering, and arranged in `SPOT_RESIDENTS` row-major order. Fish artwork and colours were not redrawn.

### Animated habitat fish sheets

- Runtime files: `fish-sunward-swim.png`, `fish-mosswater-swim.png`, and `fish-gloam-swim.png`
- Runtime role: four authored swim frames for every resident species, grouped by fishing site in strict 4-column × 3-row sheets. Columns are neutral glide, tail or fin flex, neutral return, and opposite flex. Rows follow each site's resident order from `SPOT_RESIDENTS`.
- Authoring sources: `output/imagegen/fish-*-swim-source.png`
- Generated on: 14 August 2026 with OpenAI's built-in image-generation tool
- Authoring sizes: Sunward and Mosswater 1448 × 1086; Outer Gloam 1537 × 1023
- Runtime processing: authoring sheets are proportionally downscaled to 768 px wide; the uniform magenta matte is keyed in memory. The deterministic presentation cycle selects one of four cells and reduced-motion mode holds frame zero. The renderer derives a thin, partially translucent rarity outline from the active frame only for the requested fish.
- Shared prompt direction: “Use case: stylized-concept. Asset type: production animated freshwater fish sprite sheet for a side-on 2D browser game. Create one strict 4 columns × 3 rows atlas of the named real North American freshwater species. Columns are neutral glide, locomotor flex A, neutral return, and opposite flex B. Preserve real anatomy, proportions, fin placement, scales or scutes, markings, and natural coloration across frames. Restrained natural-history gouache and screen print; dry-brush texture; thin integrated dark keyline; readable at 60–100 px. Exactly twelve complete right-facing side-profile fish, one per equal cell, consistent within each row, generous padding. Perfectly uniform full-bleed `#FF00FF` matte. No text, labels, grid, borders, water, bubbles, scenery, hook, extra fish, fantasy anatomy, or watermark.”
- Sunward prompt rows: Bluegill (*Lepomis macrochirus*) with pectoral-fin sculling; Yellow Perch (*Perca flavescens*) with moderate posterior flex; Emerald Shiner (*Notropis atherinoides*) with compact fast tail beats.
- Mosswater prompt rows: Northern Pike (*Esox lucius*) nearly rigid except for subtle rear flex; Largemouth Bass (*Micropterus salmoides*) with compact burst-and-glide tail poses; Bowfin (*Amia calva*) with a mostly straight body and changing dorsal ribbon-fin wave.
- Outer Gloam prompt rows: Lake Trout (*Salvelinus namaycush*) with restrained subcarangiform tail beats; Burbot (*Lota lota*) with gentle low-amplitude whole-body and long-fin waves; Lake Sturgeon (*Acipenser fulvescens*) with steady armored forebody, four barbels, bony scutes, heterocercal tail, and subtle broad rear sweeps.

### White Sucker swim sheet

- Runtime files: `fish-white-sucker-swim.png` (768 × 192 RGB chroma-matte sheet) and `fish-white-sucker-ui.png` (256 × 256 RGBA neutral-pose derivative)
- Runtime role: four White Sucker (*Catostomus commersonii*) swim frames for the deeper Sunward Shoal bottom band, plus transparent market, cargo, and detail art
- Authoring source: `output/imagegen/fish-white-sucker-swim-source.png` (1774 × 887)
- Generated on: 22 August 2026 with OpenAI's built-in image-generation tool
- Runtime processing: the authoring sheet was proportionally downscaled to 768 px wide, then excess uniform vertical matte was removed to produce four square animation cells compatible with the shared undistorted sprite renderer. The uniform magenta matte is keyed in memory for fishing, while the UI derivative was mechanically cropped from frame zero, chroma-keyed, proportionally resized, and centered without redrawing the fish.
- Research basis: USGS records the species within the Great Lakes basin; Michigan DNR describes White Suckers as bottom-feeding fish of Great Lakes gravel shoals; Illinois DNR describes schools living near the bottom and feeding there. These sources informed the downturned mouth, cylindrical body, lower habitat band, and steady bottom-oriented motion.
- Prompt: “Use case: stylized-concept. Asset type: production animated freshwater fish sprite sheet for the side-on 2D browser game FSHING. Input image 1: authoritative style, scale, chroma-matte, strict side-profile, and four-frame animation-layout reference only. Do not reproduce its existing species. Primary request: create one exact 4 columns × 1 row atlas containing exactly four complete right-facing White Suckers (*Catostomus commersonii*), one centered in every equal cell. Subject: scientifically recognizable White Sucker with a robust elongated cylindrical body, blunt rounded snout, clearly downturned round thick-lipped sucker mouth beneath the snout, one soft-rayed dorsal fin, large visible scales with subtle dark edging, strongly indented tail, olive-brown back and upper sides, muted bronze-silver flanks, cream underside, dusky upper fins, and restrained pale orange-yellow lower fins. Animation: column 1 neutral near-bottom glide; column 2 subtle locomotor flex A concentrated in the rear body and tail; column 3 neutral return; column 4 opposite flex B. Keep the head and bottom-feeding forebody steady. Preserve identical identity, anatomy, size, markings, lighting, and placement across all four frames. Style/medium: restrained natural-history gouache and screen print matching Input 1; dry-brush texture; fine scale detail; thin integrated dark keyline; readable at 60–100 px. Composition/framing: strict orthographic side profile, exactly four equal cells across one row, one fish per cell, generous consistent padding, no overlap. Fish should occupy comparable visual width and height to the Yellow Perch row in Input 1. Scene/backdrop: perfectly uniform full-bleed pure chroma-magenta `#FF00FF` matte. Constraints: no text, labels, grid, borders, water, bubbles, scenery, gravel, hook, extra fish, fantasy anatomy, photographic cutouts, glossy 3D, transparency, shadow, or watermark. The magenta matte must have no texture, gradient, checkerboard, or lighting variation.”

### Longnose Gar swim sheet

- Runtime files: `fish-longnose-gar-swim.png` (768 × 192 RGB chroma-matte sheet) and `fish-longnose-gar-ui.png` (256 × 256 RGBA neutral-pose derivative)
- Runtime role: four Longnose Gar (*Lepisosteus osseus*) frames for Mosswater Pool's surface band, plus transparent market, cargo, and detail art
- Authoring source: `output/imagegen/fish-longnose-gar-swim-source.png` (1448 × 1086)
- Generated on: 22 August 2026 with OpenAI's built-in image-generation tool, using `fish-mosswater-swim.png` as the authoritative style and layout reference
- Runtime processing: the generated four-column strip was cropped to four square cells and downscaled to 768 × 192. The uniform magenta matte is keyed in memory for fishing; frame zero was mechanically cropped, keyed with a soft matte, despilled, edge-contracted by one pixel, and resized for the UI derivative.
- Research basis: NOAA records Longnose Gar in sheltered Great Lakes bays, tributaries, and estuaries; Minnesota DNR documents surface air-gulping; Missouri conservation guidance describes near-motionless fin-driven stalking. These sources informed its high surface band, rigid forebody, subtle rear-fin animation, and rare bursts.
- Prompt: “Use case: stylized-concept. Asset type: production animated freshwater fish sprite sheet for the side-on 2D browser game FSHING. Input image 1: authoritative reference for restrained natural-history gouache and screen-print treatment, scale, pure magenta matte, strict right-facing side profile, and four-frame animation layout only. Do not reproduce its existing species. Primary request: create one exact 4 columns × 1 row atlas containing exactly four complete right-facing Longnose Gar (*Lepisosteus osseus*), one centered in every equal cell. Subject: scientifically recognizable Longnose Gar with a very long narrow tooth-lined beak, elongated cylindrical armored body, hard diamond-shaped ganoid scales, olive-grey back, pale cream belly, scattered dark spots on the rear body and fins, small dorsal and anal fins set far back near the rounded asymmetrical tail. It must look clearly distinct from the shorter broad duckbill snout and mottled flank of the Northern Pike in the reference. Animation: column 1 nearly motionless surface glide; column 2 subtle propulsion flex A limited to the rear body, far-back fins, and tail; column 3 neutral return; column 4 opposite flex B. Keep the armored forebody and long narrow snout almost rigid, consistent with slow stalking and fin-powered station holding. Preserve identical identity, anatomy, size, markings, lighting, and placement across all four frames. Style/medium: restrained natural-history gouache and screen print matching Input 1; dry-brush texture; fine scale detail; thin integrated dark keyline; readable at 60–100 px. Composition/framing: strict orthographic side profile, exactly four equal cells across one row, one fish per cell, generous consistent padding, no overlap. Fish should occupy comparable visual width and height to the Northern Pike row in Input 1. Scene/backdrop: perfectly uniform full-bleed pure chroma-magenta `#FF00FF` matte for removal. The background must have no texture, gradients, shadows, lighting variation, or checkerboard. Constraints: no text, labels, grid, borders, water, bubbles, plants, scenery, hook, extra fish, fantasy anatomy, photographic cutouts, glossy 3D, transparency, shadow, or watermark. Do not use `#FF00FF` anywhere in the fish.”

### Cisco swim sheet

- Runtime files: `fish-cisco-swim.png` (768 × 192 RGB chroma-matte sheet) and `fish-cisco-ui.png` (256 × 256 RGBA neutral-pose derivative)
- Runtime role: four Cisco / Lake Herring (*Coregonus artedi*) frames for Outer Gloam's open upper/mid-water band, plus transparent market, cargo, and detail art
- Authoring source: `output/imagegen/fish-cisco-swim-source.png` (1537 × 1023)
- Generated on: 22 August 2026 with OpenAI's built-in image-generation tool, using `fish-gloam-swim.png` as the authoritative style and layout reference
- Runtime processing: the generated four-column strip was cropped to four square cells and downscaled to 768 × 192. The uniform magenta matte is keyed in memory for fishing; frame zero was mechanically cropped, keyed with a soft matte, despilled, edge-contracted by one pixel, and resized for the UI derivative.
- Research basis: USGS identifies Cisco as a native Great Lakes cold-water pelagic planktivore, and Great Lakes Fishery Commission material records pelagic Cisco as primary Lake Trout prey. These sources informed its open-water band, coordinated cruise, moderate rear-body beats, and schooling fight profile.
- Prompt: “Use case: stylized-concept. Asset type: production animated freshwater fish sprite sheet for the side-on 2D browser game FSHING. Input image 1: authoritative reference for restrained natural-history gouache and screen-print treatment, scale, pure magenta matte, strict right-facing side profile, and four-frame animation layout only. Do not reproduce its existing Lake Trout, Burbot, or Lake Sturgeon. Primary request: create one exact 4 columns × 1 row atlas containing exactly four complete right-facing Cisco / Lake Herring (*Coregonus artedi*), one centered in every equal cell. Subject: scientifically recognizable Cisco with a slender laterally compressed herring-like body, bright silver flanks, dark blue-green back, pale cream underside, subtle cool violet iridescence, large silvery scales, small conical head, large eye, small terminal mouth, one central soft-rayed dorsal fin, a small adipose fin near the tail, and a deeply forked tail. No pale body spots. It must look clearly distinct from the robust spotted Lake Trout in the reference. Animation: column 1 neutral open-water glide; column 2 compact schooling tail flex A concentrated behind the dorsal fin; column 3 neutral return; column 4 opposite flex B. Keep the head steady and use moderate subcarangiform rear-body beats. Preserve identical identity, anatomy, size, markings, lighting, and placement across all four frames. Style/medium: restrained natural-history gouache and screen print matching Input 1; dry-brush texture; fine scale detail; thin integrated dark keyline; readable at 60–100 px. Composition/framing: strict orthographic side profile, exactly four equal cells across one row, one fish per cell, generous consistent padding, no overlap. Fish should occupy comparable visual width and height to the Lake Trout row in Input 1. Scene/backdrop: perfectly uniform full-bleed pure chroma-magenta `#FF00FF` matte for removal. The background must have no texture, gradients, shadows, lighting variation, or checkerboard. Constraints: no text, labels, grid, borders, water, bubbles, plants, scenery, hook, extra fish, fantasy anatomy, photographic cutouts, glossy 3D, transparency, shadow, or watermark. Do not use `#FF00FF` anywhere in the fish.”

### Animated Beach fish sheets

- Runtime files: `fish-beach-surf-swim.png`, `fish-beach-bay-swim.png`, and `fish-beach-reef-swim.png`
- Runtime role: four authored swim frames for nine real south-eastern Australian coastal species, grouped into sandy surf/estuary edge, sand/seagrass/shallow reef, and deeper lighthouse-reef habitats. Columns are neutral glide, locomotor flex A, neutral return, and opposite flex B.
- Authoring sources: `output/imagegen/fish-beach-*-swim-source.png`
- Generated on: 18 August 2026 with OpenAI's built-in image-generation tool
- Authoring sizes: Surf and Bay 1448 × 1086; Reef 1537 × 1023. Runtime widths are 768 px, preserving each generated sheet's aspect ratio, and the uniform magenta matte is keyed in memory.
- Research basis: Australian Museum species accounts and its Sydney Harbour survey, the NSW Department of Primary Industries species directory, and Status of Australian Fish Stocks records informed habitat grouping, anatomy, markings, and locomotor direction.
- Shared prompt direction: “Use case: stylized-concept. Asset type: production animated coastal fish sprite sheet for the side-on 2D browser game FSHING. Create one exact 4 columns × 3 rows atlas containing exactly twelve complete right-facing fish, one centered in every equal cell. Each row is one scientifically recognizable real south-eastern Australian coastal species. The four columns are sequential swim frames: neutral glide, locomotor flex A, neutral return, opposite flex B. Keep identity, size, anatomy, markings, lighting, and placement consistent; change only realistic tail, rear-body, and appropriate fin positions. Scientifically plausible natural-history sprite illustration, restrained editorial gouache and screen print, subdued real coloration, fine scale texture, soft dry-brush edges, thin dark integrated outline, readable at 60–100 px. Strict orthographic side profile. Perfectly uniform full-bleed pure `#FF00FF` chroma-magenta. No scenery, text, labels, borders, grid, hook, extra fish, fantasy anatomy, photographic cutouts, glossy 3D, or watermark.”
- Surf prompt rows: Sea Mullet (*Mugil cephalus*) with a streamlined striped silver-grey body, two separated dorsal fins, forked tail, and quick schooling motion; Yellowfin Bream (*Acanthopagrus australis*) with a deep silver body, spiny dorsal, yellow lower fins, pectoral sculling, and gentle tail flex; Sand Whiting (*Sillago ciliata*) with a slender silver-grey body, pointed snout, two-part dorsal profile, yellow lower fins, and compact tail beats over sand.
- Bay prompt rows: Dusky Flathead (*Platycephalus fuscus*) with a depressed wedge head, long mottled sandy body, mostly rigid ambush posture, and short-burst rear flex; Luderick (*Girella tricuspidata*) with a deep bluish-grey body, narrow vertical bars, pectoral sculling, and gentle reef-grazing turns; Eastern Australian Salmon (*Arripis trutta*) with an elongated silver body, large forked tail, and fast schooling tail beats.
- Reef prompt rows: Snapper (*Chrysophrys auratus*, also commonly recorded as *Pagrus auratus*) with a pinkish-silver body, blue spots, spiny dorsal, and measured posterior beats; Yellowtail Kingfish (*Seriola lalandi*) with a fusiform silver body, yellow stripe and forked tail, rigid head, and strong carangiform flex; Mulloway (*Argyrosomus japonicus*) with a silver-bronze body, pearly lateral spots, steady cruising, and occasional stronger surges.
- `fish-beach-atlas-ui.png`: transparent 768 × 768 neutral-pose derivative, mechanically cropped from frame zero, chroma-keyed, proportionally resized, and arranged in `BEACH_SPOT_RESIDENTS` row-major order for Beach market listings and detail art. The fish artwork was not redrawn.

### Estuary Perch swim sheet

- Runtime files: `fish-estuary-perch-swim.png` (768 × 192 RGB chroma-matte sheet) and `fish-estuary-perch-ui.png` (256 × 256 RGBA neutral-pose derivative)
- Runtime role: four Estuary Perch (*Macquaria colonorum*) frames for Beach Mosswater Pool's deep bottom band, plus transparent market, cargo, and detail art
- Authoring source: `output/imagegen/fish-estuary-perch-swim-source.png` (1448 × 1086)
- Generated on: 22 August 2026 with OpenAI's built-in image-generation tool, using `fish-beach-bay-swim.png` as the authoritative style and layout reference
- Runtime processing: the generated four-column strip was cropped to four square cells and downscaled to 768 × 192. The magenta matte is keyed in memory for fishing; frame zero was mechanically cropped, keyed with a soft matte, despilled, edge-contracted by one pixel, and resized for the UI derivative.
- Research basis: Australian Museum identifies Estuary Perch as endemic to south-eastern Australian coastal lakes, estuaries, and tidal reaches. A Transport for NSW ecological assessment records it swimming near the bottom in deeper lower-estuary water. Those sources informed its low bay band, controlled cruise, short pursuit bursts, and bottom-power fight.
- Prompt: “Use case: stylized-concept. Asset type: production animated coastal fish sprite sheet for the side-on 2D browser game FSHING. Input image 1 is the authoritative reference for restrained natural-history gouache and screen-print treatment, scale, pure magenta matte, strict right-facing side profile, and four-frame animation layout only. Do not reproduce its existing Dusky Flathead, Luderick, or Eastern Australian Salmon. Primary request: create one exact 4 columns × 1 row atlas containing exactly four complete right-facing Estuary Perch (*Macquaria colonorum*), one centered in every equal cell. Subject: a scientifically recognizable adult Estuary Perch with a moderately deep elongated perch body, distinctly concave forehead-to-snout profile, slightly projecting lower jaw, two-part spiny and soft dorsal fin, dusky charcoal-grey back, silver-grey sides, pale underside, dark fins, large eye, and a gently rounded-to-emarginate tail. It must look clearly distinct from the deep circular barred Luderick and the elongated fork-tailed Australian Salmon in the reference. Animation: column 1 controlled deep-water glide; column 2 measured tail flex A concentrated through the rear body and dark tail; column 3 neutral return; column 4 opposite flex B. Keep the head and forebody stable, with restrained subcarangiform propulsion suitable for a structure-oriented estuary predator. Preserve identical identity, anatomy, size, markings, lighting, and placement across all four frames. Style/medium: restrained natural-history gouache and screen print matching Input 1; dry-brush texture; fine scale detail; thin integrated dark keyline; readable at 60–100 px. Composition/framing: strict orthographic side profile, exactly four equal cells across one row, one fish per cell, generous consistent padding, no overlap. Fish should occupy comparable visual width and height to the Eastern Australian Salmon row in Input 1. Scene/backdrop: perfectly uniform full-bleed pure chroma-magenta `#FF00FF` matte. The background must have no texture, gradients, shadows, lighting variation, or checkerboard. Constraints: no text, labels, grid, borders, water, bubbles, plants, scenery, hook, extra fish, fantasy anatomy, photographic cutouts, glossy 3D, transparency, shadow, or watermark. Do not use `#FF00FF` anywhere in the fish.”

### Largetooth Flounder swim sheet

- Runtime files: `fish-largetooth-flounder-swim.png` (768 × 192 RGB chroma-matte sheet) and `fish-largetooth-flounder-ui.png` (256 × 256 RGBA neutral-pose derivative)
- Runtime role: four Largetooth Flounder (*Pseudorhombus arsius*) frames for Beach Sunward Shoal's ultra-low bottom band, plus transparent market, cargo, and detail art
- Authoring source: `output/imagegen/fish-largetooth-flounder-swim-source.png` (1774 × 887)
- Generated on: 22 August 2026 with OpenAI's built-in image-generation tool, using `fish-beach-surf-swim-source.png` as the authoritative style and layout reference
- Runtime processing: the central four-cell strip was cropped to four square cells and downscaled to 768 × 192. The magenta matte is keyed in memory for fishing; frame zero was mechanically cropped, keyed with the bundled soft-matte helper, despilled, edge-contracted by one pixel, and resized for the UI derivative.
- Research basis: Australian Museum and NSW fisheries records place Largetooth Flounder on sandy or muddy bottoms in coastal waters, estuaries, and bays. Peer-reviewed flatfish locomotion research describes fine dorsal- and anal-fin undulation during slow cruising and stronger whole-body motion during escape. Those sources informed its ultra-low band, restrained fin-powered glide, and bottom-power fight.
- Prompt: “Use case: stylized-concept. Asset type: production animated coastal fish sprite sheet for the side-on 2D browser game FSHING. Input image 1: authoritative reference for restrained natural-history gouache and screen-print treatment, scale, pure magenta matte, strict right-facing side profile, and four-frame swim layout only. Do not reproduce its Sea Mullet, Yellowfin Bream, or Sand Whiting. Primary request: create one exact 4 columns × 1 row atlas containing exactly four complete right-facing Largetooth Flounder (*Pseudorhombus arsius*), one centered in every equal cell. Subject: scientifically recognizable Australian Largetooth Flounder viewed in strict side profile, with a broad flattened oval-to-diamond body, both eyes on the visible upper side, small pointed mouth with subtly visible teeth, continuous low dorsal and anal fins around the body margins, distinct separate rounded tail, mottled sandy brown and olive upper surface, irregular dark blotches and fine pale speckling. It must look clearly distinct from the long cylindrical Dusky Flathead. Animation: column 1 neutral bottom glide; column 2 restrained undulating body-margin fin wave and slight tail flex A; column 3 neutral return; column 4 opposite tail flex B. Keep the flattened body mostly rigid and animate mainly the dorsal/anal fin margins and tail, appropriate for a benthic flatfish. Preserve identical identity, anatomy, size, markings, lighting, and placement across all four frames. Style/medium: restrained natural-history gouache and screen print matching Input 1; dry-brush texture; fine natural markings; thin integrated dark keyline; readable at 60–100 px. Composition/framing: strict orthographic side profile, exactly four equal cells across one row, one fish per cell, generous consistent padding, no overlap. Each fish should occupy about 78 percent of its cell width and remain vertically centered. Scene/backdrop: perfectly uniform full-bleed pure chroma-magenta `#FF00FF` matte for runtime keying. The background must have no texture, gradients, shadows, lighting variation, or checkerboard. Constraints: no text, labels, grid, borders, water, sand, bubbles, plants, scenery, hook, extra fish, fantasy anatomy, photographic cutouts, glossy 3D, transparency, cast shadow, or watermark. Do not use `#FF00FF` anywhere in the fish.”

### `surface-fishing-cues.png`

- Runtime role: strict 4 × 2 atlas containing six coordinated surface-school fish poses and the primary hook-and-arc cue; the disabled broken-arc cell is retained in the source atlas but is not rendered
- Generated size: 1536 × 1024
- Runtime size: 768 × 512, downscaled uniformly for 2× gameplay rendering
- Generation mode: OpenAI built-in GPT Image generation, using the two approved fishing-spot mockups as visual targets, `fish-atlas-v2.png` for sprite treatment, and `lake-chart.png` for palette and atmosphere
- Prompt: “Use case: stylized-concept. Asset type: production game sprite atlas for the surface fishing-ground cue in FSHING. Image 1 and Image 2 are authoritative visual targets for how faint submerged fish and the hook-and-arc cue should look during gameplay. Image 3 is the authoritative fish silhouette and editorial gouache/screen-print style reference. Image 4 is the authoritative lake palette, paper grain, subdued contrast, and atmosphere reference. Create one strict 4 columns × 2 rows sprite atlas with exactly eight isolated sprites, one complete sprite centered in each equal cell, in this exact row-major order. Top row cells 1–4: compact round fish facing right; compact round fish facing left with a raised tail; slim dart fish facing right; slim dart fish facing left with a gentle downward turn. Bottom row cells 1–2: long narrow fish facing right; small compact fish facing left with a lowered head. Bottom row cell 3: one compact cream-and-warm-amber fishing hook pictogram with an integrated thin upward-curving semicircle arc beneath it. Bottom row cell 4: a disabled version of the same hook pictogram, in muted gray-cream, with an integrated visibly broken/dashed semicircle arc beneath it. Restrained painterly editorial gouache and screen print, soft dry-brush edges, subtle aged-paper grain, simple readable silhouettes at 28–52 px gameplay size. Fish are deep desaturated ink-teal with restrained blue-green edge variation and almost no interior detail. Exact 4 × 2 atlas; all eight equal cells; consistent scale and visual weight; generous padding; no overlap. Perfectly uniform full-bleed pure chroma-magenta #FF00FF for runtime keying. No text, labels, borders, grid lines, water, bubbles, plants, scenery, boat, people, extra objects, shadows, neon, photorealism, glossy 3D, copied commercial art, or watermark.”
- Runtime processing: the generated magenta matte is keyed in memory; the fish and hook artwork is not recoloured or redrawn.

### `polarized-lens.png`

- Runtime role: additive clear-water reveal beneath the boat when approaching a fishing ground, including its soft feathered column, painted refraction texture, and three incomplete caustic trails
- Generated size: 1024 × 1536
- Runtime size: 512 × 768, downscaled uniformly for gameplay
- Generation mode: OpenAI built-in GPT Image generation, using the approved polarized-lens and shoal mockups plus `lake-chart.png` as visual references
- Prompt: “Use case: stylized-concept. Asset type: production additive-blend game sprite for the polarized survey lens in FSHING. Image 1 is the authoritative shape and mood target for the soft localized clear-water reveal beneath the boat. Image 2 is the supporting target for restrained caustic orbit trails around a living shoal. Image 3 is the authoritative muted lake palette, painterly texture, and atmospheric grain reference. Create exactly one isolated vertical underwater clarity-lens sprite. It is a softly feathered oval/column of pale desaturated turquoise, blue-green, and tiny cream caustic highlights, narrowest at the very top where it meets the waterline, gently widening through the middle, and fading completely before every canvas edge. Include three extremely subtle incomplete elliptical caustic trails inside the light, but no fish and no hook. Restrained painterly gouache and soft screen print, hazy dry-brush texture, subtle aged-paper grain, subdued contrast. The lens must feel like slightly clearer water, not a flashlight, sonar beam, sci-fi cone, magical portal, or solid geometric overlay. Single centered vertical lens occupying about 48% of the canvas width and 78% of the canvas height; perfectly soft feathered boundary with no visible trapezoid, polygon, hard rim, or rectangular edge. Perfectly uniform full-bleed pure black #000000 everywhere outside the fading lens, designed for Canvas screen additive blending; the outer 12% border remains pure black. No text, labels, fish, hook, boat, waterline, bubbles, plants, scenery, objects, neon, photorealism, glossy 3D, hard contour, watermark, or extra sprites.”
- Runtime processing: the black field is removed visually with Canvas `screen` compositing; the generated light, texture, and caustic trails are rendered intact.

### Fishing environment backgrounds

- Runtime files: `fishing-sunward-shoal.jpg`, `fishing-mosswater-pool.jpg`, and `fishing-outer-gloam.jpg`
- Runtime role: three swappable background-only underwater paintings for Sunward Shoal, Mosswater Pool, and Outer Gloam. Fish, hook, line, target treatment, line-limit boundary, and UI are rendered separately so gameplay objects remain movable.
- Generated and runtime dimensions: 1536 × 1024 each. Runtime copies use quality-82 JPEG compression because the paintings need no transparency.
- Generation mode: OpenAI built-in image generation using the approved revised Living Cross-Section fishing mockup and the existing sailing-water screenshots as visual references
- Shared constraints: one side-on underwater lake environment with an open central gameplay area; restrained painterly gouache and screen-print texture matching the sailing panorama; no fish, hook, line, boat, UI, text, labels, icons, reticles, or watermark.
- Sunward Shoal direction: warm blue-green shallows, bright cream surface reflections, sunlit reeds, suspended particles, and scattered submerged timber.
- Mosswater Pool direction: greener lower-visibility water, mossy vegetation, hanging roots, silt pockets, and a darker central pool.
- Outer Gloam direction: cold violet-blue near-black water, poor visibility, sparse pale reeds, rock shelves, faint mineral or silt glow, and restrained ambiguous distant scenery.

### Beach fishing environment backgrounds

- Runtime files: `fishing-beach-surf.jpg`, `fishing-beach-bay.jpg`, and `fishing-beach-reef.jpg`
- Runtime role: three Beach-only background paintings selected for the surf/estuary, sand/seagrass/shallow-reef, and lighthouse-reef/deeper-water fishing sites. The lake continues to use its original three paintings. Fish, hook, line, target treatment, line-limit boundary, surface band, and UI remain separate shared layers.
- Authoring sources: matching `output/imagegen/fishing-beach-*-source.png` files.
- Generated on: 20 August 2026 with OpenAI's built-in image-generation tool.
- Generated and runtime dimensions: 1536 × 1024 each. Runtime copies use quality-82 JPEG compression; authoring sources retain the generated PNGs.
- Generation mode: new image generation using the corresponding lake underwater painting as the composition, open-play-space, and texture reference, plus `beach-chart.png` as the Beach palette, coastal identity, and aged-paper reference.
- Shared prompt direction: a strict side-on, background-only temperate south-eastern Australian coastal environment in restrained editorial gouache and screen print, with the rippled water surface across the top and a broad open central corridor. Habitat detail stays mainly at the lower corners and side edges. No fish, animals, hook, line, floats, boat, people, structures, UI, text, labels, icons, reticles, borders, logo, or watermark; no tropical coral or freshwater forest imagery.
- Surf direction: shallow pale sea-glass water, warm cream caustics, rippled sand, sparse eelgrass and estuary vegetation, small shell patches, restrained driftwood, and faint suspended sand.
- Bay direction: greener water with slightly lower visibility, pale sand and silt pockets, low seagrass meadows, rounded sandstone ledges, and sparse kelp holdfasts.
- Reef direction: deeper cold desaturated blue water, dark sandstone shelves and boulders, sparse pale sponge and short kelp growth, a distant open channel, and faint mineral or suspended-silt glow; mysterious but readable rather than horrific.
- Reef detail update: regenerated on 21 August 2026 as a precise object edit of the approved background, adding one small, dark, algae-stained antique brass diving helmet nestled into the lower-left rock shelf. The helmet remains a subdued environmental discovery; the open play corridor and all gameplay layers remain unchanged.

### Dock menu backgrounds

- Runtime files: `dock-brindle-day.jpg`, `dock-brindle-night.jpg`, `dock-gloam-day.jpg`, and `dock-gloam-night.jpg`
- Runtime role: harbor- and time-specific full-screen settings behind the shared dock menu. Brindle Harbor is a practical working pier; Gloam Ferry is a colder, isolated outer-lake landing. Each harbor's day and night plates blend using the sailing scene's night intensity. The paintings are interface backdrops only and contain no boat, characters, labels, or UI.
- Authoring sources: matching `output/imagegen/dock-*-source.png` files for all four runtime plates, regenerated on 7 August 2026
- Generated and runtime dimensions: 1536 × 1024 for all four plates; runtime copies use quality-82 JPEG compression.
- Generation mode: OpenAI built-in image generation using the in-game sailing views and `lake-chart.png` as authoritative identity, geography, palette, atmosphere, and world-scale references, plus `harbor-pier.png` for timber and narrow-plank construction only. The daytime plates expand the exact edge-of-panorama landmarks into dock-level menu views rather than inventing alternate harbors. Each nighttime plate is a lighting-weather edit of its approved daytime anchor and preserves the anchor's exact camera, geometry, and placement.
- Shared prompt direction: a medium-wide dock-level view in restrained editorial gouache and screen print, recognizable as the same shoreline approached during sailing. Human-scale timber uses narrow plank divisions; the environment leaves readable sky and water behind the menu without replacing, rearranging, or redesigning source landmarks. Full bleed; no boat, fish, people, text, logo, UI, detached sprite, chroma key, or transparency.
- Brindle direction: preserve the panorama's large dark boathouse with warm doorway and roof mast, small pale annex, tall open A-frame working crane, low red-roof shed, reed-lined pilings, and their left-to-right order. The foreground pier connects to the left harbor and extends rightward to a free terminal end. The day plate uses warm overcast light; its registered night edit uses readable blue-black color and restrained existing work lamps.
- Gloam direction: preserve the panorama's left-to-right sloped railed ferry ramp, square flat-roof hut, tall red beacon mast with guy supports, smaller work light, rocky right bank, bare tree, and two tall conifers. The landing attaches to the right shoreline while its pier/ramp projects leftward to a free terminal end. The day plate uses cool overcast light with the red beacon visible; its registered night edit uses deep violet-blue color and localized existing beacon and hut light.

### `fishing-line-limit-float.png`

- Runtime role: repeated round float sprite along the reachable fishing-depth boundary
- Generated source size: 1254 × 1254; runtime size: 512 × 512 with authored alpha
- Generation mode: OpenAI built-in image generation using the approved revised fishing mockup and `world-atlas.png` as visual references
- Prompt direction: one compact circular weathered cream survey housing with a small amber center, rope fastenings, and a tiny bottom mount; restrained FSHING gouache and screen-print texture; isolated on a uniform chroma-magenta matte; no line, fish, hook, boat, water, scenery, UI, text, shadow, or extra object
- Processing: the border-sampled magenta matte was removed with a soft alpha ramp and despill, then the sprite was uniformly downscaled to 512 × 512.

### `world-atlas.png`

- Runtime role: fog and night wake; the original dock, rock, buoy, and fishing-marker cells remain in the source atlas but are not rendered
- Generated size: 1536 × 1024
- Prompt: “Use GPT Image 2.0. Create a strict 3 by 2 sprite atlas for a side-on 2D lake game. Every cell equal size and every object entirely inside its cell with generous padding. Top-left: short wooden dock and mooring posts in strict side profile. Top-middle: jagged rock protruding above the waterline in strict side profile. Top-right: one simple amber buoy in strict side profile. Bottom-left: hanging fishing-ground marker with a small suspended fish-shaped sign and a reed tuft. Bottom-middle: low horizontal fog wisp. Bottom-right: ambiguous dark wake or long lake-creature silhouette just under water, unsettling but non-graphic. Restrained editorial gouache/screen-print style, bold readable silhouettes, muted ink navy, cream, lake teal, weathered wood, and sparse orange. No labels, text, borders, grid lines, cell dividers, water, scenery, additional objects, or shadows outside the objects. Entire canvas background must be perfectly uniform full-bleed pure chroma-magenta #FF00FF with no texture, gradient, checkerboard, or variation.”

### `fishing-spots-atlas.png` (retired)

- Runtime role: none. The former six site-specific surface landmarks are retained as an authoring record but are no longer imported, rendered, or included in the production bundle. Fishing grounds now use the dedicated `surface-fishing-cues.png` and `polarized-lens.png` assets.
- Generated size: 1536 × 1024
- Runtime size: 768 × 512 (downscaled from the untouched authoring source for 2× gameplay rendering)
- Generation mode: OpenAI built-in image generation, using `world-atlas.png` for sprite/material context and `lake-chart.png` as the authoritative painting-style reference
- Prompt: “Use case: stylized-concept. Asset type: production sprite atlas for six fishing-spot landmarks in the side-on 2D browser game FSHING. Image 1 is the existing world atlas and defines the strict sprite-atlas treatment and weathered marker materials; Image 2 is the lake panorama and is the authoritative soft gouache palette, paper grain, subdued contrast, and atmospheric painting reference. Create one original strict 3 × 2 sprite atlas containing exactly six complete, different research fishing markers, one per equal cell, in this exact row-major order: Sunward Shoal, Silver Bay, Needle Run, Mosswater Pool, Outer Gloam, Blackwater Trench. Use a perfectly uniform full-bleed pure chroma-magenta #FF00FF matte. Sunward Shoal: low cream-and-ochre survey buoy with a sun-disc top and a small fan-fin plate. Silver Bay: slim pale float with twin reflective silver plates and a split-tail pennant shape. Needle Run: narrow leaning channel marker with a long pointed fish-vane silhouette. Mosswater Pool: stout weathered timber-and-metal sampling post wrapped with restrained reed and leaf shapes. Outer Gloam: tall cold-violet cage buoy with one small warm lamp and fork-tail plate. Blackwater Trench: heavy dark deep-water beacon with a crown-like sensor rack and pale round lens. All six read as equipment maintained by the same lake research service. Restrained editorial gouache and screen-print illustration matching Image 2; soft dry-brush edges, aged-paper grain within the objects, simplified shapes, opaque paint coverage, muted ink navy, weathered gray-cream, desaturated lake teal, moss green and cold violet, with sparse dull safety-ochre accents. Exact 3 columns by 2 rows; one centered full marker per equal cell; consistent baseline; similar visual weight; generous padding; no overlap. Each silhouette must be immediately distinguishable without color. No text, letters, numbers, labels, borders, grid lines, cell dividers, water, waves, reflections, cast shadows, scenery, fish, boats, people, ropes leaving the cell, or extra objects. Do not use #FF00FF inside any marker. Avoid glossy 3D, clip art, cel shading, hard black contour, high saturation, photorealism, ornate fantasy design, tiny fragile details, or inconsistent scale.”
- Originality note: all six landmark concepts and their site-specific silhouettes were authored for FSHING. They are retained only as a record of the retired direction.

### `harbor-pier.png`

- Runtime role: long shoreline-connected pier for both harbors; mirrored at the right shore
- Generated source size: 2148 × 732
- Runtime cropped size: 1623 × 386 with authored alpha
- Generation mode: built-in image edit using the previous `harbor-pier.png` as the composition target, `lake-chart.png` as the painting-style reference, and `player-boat.png` as the scale reference
- Prompt: “Use case: precise-object-edit. Asset type: runtime harbor-pier sprite for a side-on 2D browser game. Image 1 is the edit target and authoritative pier composition. Image 2 is the authoritative painting-style, atmosphere, and palette reference only. Image 3 is a scale reference only; do not include the boat. Regenerate the pier from Image 1 so the same overall pier footprint contains far more, much narrower deck planks. Replace the current roughly 18 oversized deck boards with approximately 40 distinct narrow plank divisions distributed evenly across exactly the same deck length. Make each board read as ordinary dock timber at the scale of the boat in Image 3. Refine the horizontal fascia boards and supporting pilings to the same smaller construction scale without making the structure visually busy. Preserve exactly one long, low, weathered wooden pier in strict orthographic side profile; the same left-edge shoreline cut, full pier length, deck height, thickness, outer edge, two above-deck mooring posts, rope wrapping, and supporting-pile arrangement; the original muted ink-navy, gray-brown, and cream palette; restrained editorial gouache/screen-print painting, dry-brush edges, aged-paper grain, and subdued contrast matching Image 2; and an uncluttered, readable silhouette at gameplay size. Use a very wide horizontal composition with the pier touching and exiting the left edge, a substantial rope-wrapped outer mooring post at the far right, all geometry fully visible vertically, and modest padding. Use a perfectly uniform full-bleed pure chroma-magenta #FF00FF matte for background removal with no texture, gradient, shadow, floor, water, reflection, checkerboard, or lighting variation. Do not use #FF00FF anywhere in the pier. Change only timber scale and plank density; preserve the recognizable pier design and orientation. No boat, people, buildings, landscape, water, text, UI, border, grid, extra objects, detached boards, or watermark. Avoid wide cabin-sized planks, fewer than 32 visible plank divisions, top-down perspective, diagonal perspective, floating isolated platform, glossy 3D, hard black outline, saturated color, or photorealism.”

### `beach-harbor-pier.png`

- Runtime role: larger Beach-only harbor pier in medium weathered honey-tan wood; mirrored at the Beach's right shore
- Generated and runtime size: 1672 × 941; runtime alpha is authored by local soft chroma-key removal
- Generation mode: OpenAI built-in image edit using the previous grand Beach pier as the authoritative geometry and the regenerated Beach panorama as the coastal palette and texture reference. The chroma-magenta matte was removed locally with soft-matte despill.
- Prompt: “Use case: precise-object-edit. Asset type: replacement production Beach harbor-pier sprite for the side-on 2D browser game FSHING. Image 1 is the edit target and authoritative geometry. Preserve exactly its single grand pier silhouette, strict orthographic side profile, left-edge shoreline connection, long horizontal footprint, layered deck and fascia, narrow boat-scale plank divisions, modest back railing, paired support pilings and braces, rope-wrapped outer mooring post, proportions, and padding. Image 2 is the authoritative coastal gouache lighting, palette, paper grain, and atmosphere reference only; do not include its scenery. Change only the pier wood color and tonal balance. Replace the almost-white washed timber with clearly medium-value weathered coastal wood: desaturated warm honey-tan and driftwood brown, gray-brown shaded sides and pilings, restrained muted cream edge highlights. The pier must be visibly darker and less bright than Image 1, with enough midtone contrast to read against pale sand and sky, while staying lighter and warmer than the lake's ink-navy pier. Keep the rope muted ochre-brown. Preserve restrained editorial gouache and screen-print rendering, soft dry-brush edges, subtle aged-paper grain inside the object, and subdued contrast. Output exactly one isolated pier on a perfectly uniform full-bleed pure chroma-magenta #FF00FF matte for local background removal. No texture, gradient, shadow, floor, water, reflection, checkerboard, or lighting variation in the matte. Do not use #FF00FF inside the pier. No boat, people, buildings, beach, landscape, text, UI, signs, flags, lamps, furniture, detached boards, extra objects, cast shadow, border, grid, or watermark. Do not change geometry, perspective, construction, scale, or orientation. Avoid white, ivory-dominant, bleached-pale, dark ink-navy, blackened, orange-saturated, glossy 3D, hard cartoon outline, and photorealism.”
- Processing: border-sampled `#f704f6` matte removed with the installed soft-matte and despill helper; transparent and antialiased edges retained in the full-size runtime PNG

### `fshing-wordmark.png`

- Runtime role: title identity
- Generated size: 1536 × 1024
- Prompt: “Use GPT Image 2.0. Create a full-bleed title identity plate for a side-on 2D lake game. The exact single word FSHING, spelled F-S-H-I-N-G with no other words, in bold compact hand-painted uppercase display lettering. Cream letters with subtle worn ink texture and one small safety-orange accent stroke, centered with generous breathing room. Restrained editorial screen-print design, mature and understated, no nautical cliches, no hook forming a letter, no cartoon bubble style, no ornate frame, no extra icons. Full rectangular canvas covered edge-to-edge by a flat deep ink-navy painted background with very subtle paper grain; no transparency, no checkerboard, no border, no mockup.”

### `seagull-flight.png`

- Runtime role: four-frame looping flight cycle for the decorative two-to-five-bird flocks that periodically cross the title screen
- Generated source size: 1774 × 887; normalized runtime atlas: 1536 × 384, arranged as four equal 384 × 384 cells with authored alpha
- Generation mode: OpenAI built-in image generation using the existing fish sprite atlas, lake chart, and FSHING wordmark as visual references
- Prompt: “Use case: stylized-concept. Asset type: production 2D game sprite atlas for animated seagulls on the FSHING main menu. Input images: Image 1 defines the crisp authored sprite treatment and bold readable silhouettes; Image 2 defines the restrained editorial gouache and screen-print texture, ink-teal/cream/blue-grey palette, mature atmosphere, and visual world; Image 3 defines the warm-cream printed texture and sparse orange accent language. Create one strict horizontal 4-column by 1-row sprite atlas showing the exact same original seagull flying to the right through a seamless looping wing-flap cycle. One coastal seagull per cell, side profile facing right, with a compact white and pale blue-grey body, deep ink-teal wing tips and outline details, a small muted safety-orange beak, and natural gull proportions. Frame order: wings raised high; wings halfway down; wings fully lowered; wings halfway up. Preserve the exact same bird identity, body size, head, beak, tail, eye, position, and facing direction in all four cells; only the wings change pose. Restrained hand-painted editorial gouache and screen print matching FSHING, slightly irregular dry-brush edges, subtle aged-paper grain, mature and understated, crisp silhouette readable around 32 to 72 pixels. Exact 4 × 1 atlas, four equal square cells, one complete bird centered in each cell at identical apparent scale, generous equal padding, no overlap, no artwork crossing cell boundaries. Perfectly flat uniform full-bleed pure chroma-magenta #FF00FF. No grid lines, cell borders, text, labels, water, clouds, scenery, extra birds, cast shadows, reflections, watermark, transparency checkerboard, photorealism, glossy 3D, childish cartoon style, thick black outline, or anatomy changes between frames.”
- Processing: the generated source is retained as `output/imagegen/seagull-flight-source.png`; its sampled magenta matte was removed with the installed soft-matte and despill helper. Each frame was cropped to its visible subject, proportionally normalized into an equal 384 × 384 transparent cell, and assembled into the runtime atlas. `output/imagegen/seagull-flight-alpha.png` retains the full-resolution keyed result.

### `fshing-logo.png`

- Runtime role: square browser favicon and app icon
- Generated source size: 1254 × 1254; optimized runtime size: 512 × 512
- Generation mode: OpenAI built-in image generation using `fshing-wordmark.png` and `ui-icons.png` as visual references
- Prompt: “Use case: logo-brand. Asset type: production square favicon and app icon for the browser game FSHING. Image 1 is the existing FSHING wordmark and defines the cream, safety-orange, deep ink-teal palette plus worn hand-painted screen-print texture; Image 2 is the existing UI pictogram atlas and defines the bold, practical silhouette language only. Do not copy or combine any existing individual icon. Create one original, compact emblem for FSHING, a calm environmental-research fishing game. The emblem should be a single bold warm-cream side-profile freshwater fish crossing two simple lake-wave bands, with one small safety-orange circular survey/sonar accent integrated near the fish. The fish and water must fuse into one memorable, balanced silhouette rather than appearing as several separate illustrations. Use a full-bleed deep ink-teal square background with subtle aged-paper screen-print grain. Flat vector-friendly logo mark rendered in restrained editorial gouache and screen-print style; mature, understated, handcrafted, and crisp. Exact 1:1 square; single centered emblem; generous equal safe padding; strong circular overall balance; readable at 16, 32, and 64 pixels. Deep ink teal background, warm ivory/cream main mark, and one sparse safety-orange accent; no other colors. No text, letters, wordmark, border, outer badge ring, hook, fishing rod, boat, gradients, realistic lighting, shadows, 3D bevel, glossy finish, cartoon face, extra fish, scenery, or watermark. Preserve a clear silhouette and large negative spaces; keep details extremely minimal. Original design only.”
- Processing: the untouched generated source is retained as `output/imagegen/fshing-logo-source.png`; the runtime image was uniformly downscaled to 512 × 512. Readability was visually checked at 32 × 32 and 16 × 16 before integration.

### `ui-panel.png`

- Runtime role: loading splash and leftover sheet surfaces that have not moved to the glass menu system. Toasts, harbor, pause, settings, credits, help, and the tutorial pill use CSS glass panels instead.
- Generated size: 1536 × 1024
- Prompt: “Use GPT Image 2.0. Create a seamless-looking full-bleed interface panel surface for a restrained side-on 2D lake game. Edge-to-edge deep ink-navy painted paper with subtle coarse screen-print grain, a very thin inset warm-cream keyline, and one tiny safety-orange registration-mark accent in a corner. Minimal editorial design, quiet and practical. No text, no icons, no buttons, no sections, no ornate metal, no wood, no rivets, no bevel, no glowing, no transparency, no checkerboard, no external margin. The artwork must fill the entire rectangular canvas so it can be directly stretched as a dark UI panel.”

### `ui-button.png`

- Runtime role: primary action button surface for menus and the dock/fish context control
- Generated size: 1536 × 1024
- Prompt: “Use GPT Image 2.0. Create a full-bleed primary action button surface for a restrained side-on 2D lake game. Edge-to-edge warm safety-orange and ochre painted rectangle, minimal screen-print texture, subtly darker bottom edge and a thin deep ink-navy inner keyline. Confident, practical, high-contrast, slightly worn but clean. No text, no icon, no arrow, no label, no ornate frame, no metal, no wood, no rivets, no detached shadow, no transparency, no checkerboard, no external margin. The colored surface must fill the entire canvas and remain readable when stretched behind HTML button text.”

### `ui-icons.png`

- Runtime role: thirteen status, objective, upgrade, setting, and pause pictograms
- Generated size: 1448 × 1448
- Prompt: “Use GPT Image 2.0. Regenerate the complete menu icon set. Preserve these pictogram meanings: cargo crate; fish freshness shown by fish plus leaf; damaged boat hull; clock/time; shell currency; objective compass arrow; engine; boat lamp; line depth shown by a fishing line descending through depth marks to a hook; stamped permit paper; repair wrench; speaker/sound; pause bars. Use restrained bold screen-printed game UI pictograms, warm cream shapes with sparse safety-orange details, crisp high-contrast silhouettes, matching the existing FSHING interface. Use one icon per cell, consistent apparent scale, generous equal safe padding, and no artwork crossing a cell boundary. Place the icons on a perfectly flat solid chroma-key background for removal. No navy or colored tiles, circles, medallions, labels, letters, numbers, borders, grid lines, frames, shadows, reflections, watermark, or checkerboard.”

### Upgrade feature icons

- Files: `upgrade-beach.png`, `upgrade-engine-boost.png`
- Runtime role: unique large-card pictograms for the Beach destination and rechargeable Engine boost unlock
- Runtime size: transparent 512 × 512 PNGs, reduced from 1254 × 1254 generation output
- Generation mode: OpenAI built-in image generation on 21 August 2026, using `ui-icons.png` as the authoritative visual reference; each subject was generated independently
- Beach prompt: “Replace the supplied Beach image with a simpler production UI pictogram. Match the supplied UI atlas closely: bold flat warm-cream silhouette, sparse safety-orange accents, extremely limited thin dark-navy interior lines, almost no texture, crisp screen-printed shapes, generous negative space, and readability at 48–64 px. Create exactly one compact lighthouse above two simple wave bands, with a small orange lantern window and short orange sun-disc accent. No teal, vegetation, rocks, sand landscape, foam droplets, detailed masonry, realistic lighting, text, tile, border, shadow, gradient, or 3D rendering. Center the icon with equal transparent padding on a genuine alpha background.”
- Engine boost prompt: “Replace the supplied Engine boost image with a simpler production UI pictogram. Match the supplied UI atlas closely, especially its engine cell: bold flat warm-cream silhouette, one sparse safety-orange accent, extremely limited thin dark-navy interior lines, almost no texture, crisp screen-printed shapes, generous negative space, and readability at 48–64 px. Create exactly one compact marine engine: a simple cream outboard-engine housing, a small three-blade cream propeller, one bold orange lightning bolt, and exactly two short cream speed lines trailing left. No teal, complex turbine, gauge, realistic machinery, text, tile, border, shadow, gradient, or 3D rendering. Center the icon with equal transparent padding on a genuine alpha background.”
- Processing: Both outputs were reduced to transparent 512 × 512 runtime PNGs with their authored padding preserved. The Beach output received a second image-edit pass to replace a baked checkerboard with genuine alpha; the artwork was otherwise preserved.

### Dockside Departures board

- Runtime files: `departures-wood.jpg`, `destination-lake.png`, and `destination-oil-rig.png`
- Runtime role: weathered timber surface and destination pictograms for the harbor-side Departures prototype. Lake and Beach are live routes according to the current world; Oil Rig is a visibly unavailable concept route with no gameplay or interaction.
- Generated on: 25 August 2026 with OpenAI's built-in image-generation tool
- Authoring sources: matching files under `output/imagegen/`; the two transparent pictograms were reduced to 512 × 512 and the wood surface was converted to a quality-82 JPEG.
- Wood prompt: “Use case: stylized-concept. Asset type: stretchable full-bleed game UI panel surface for the FSHING browser game. Primary request: a weathered wooden dockside departures-board surface. Scene/backdrop: exactly four broad horizontal timber planks filling the entire rectangular canvas edge to edge, joined tightly with narrow dark seams. Style/medium: restrained editorial gouache and screen-print illustration; mature, handcrafted, softly worn, subtle aged-paper grain. Color palette: medium honey-tan and driftwood brown, deep ink-navy shadow in seams, sparse muted ochre warmth; subdued contrast so cream interface text stays readable. Materials/textures: visible but simplified wood grain, slightly rubbed edges, a few small dark nail heads near the outer corners only. Composition/framing: flat straight-on orthographic surface, evenly lit, seamless-looking full bleed with no external margin. Constraints: no text, lettering, numbers, signs, cards, tickets, icons, ropes, fish, boats, people, border frame, detached shadow, perspective angle, scenery, transparent areas, logos, watermark, glossy 3D, photorealism, orange saturation, or ornate carving.”
- Lake prompt: “Use case: stylized-concept. Asset type: production game UI destination pictogram for the FSHING browser game. Image 1 is the existing Beach pictogram and authoritative style, palette, transparency, padding, visual weight, and small-size readability reference. Create exactly one compact freshwater Lake harbor pictogram for the return destination: one simple working timber boathouse with a small warm window, a short pier, two restrained reed silhouettes, and exactly two wave bands beneath it. Bold flat warm-cream screen-printed silhouette, sparse safety-orange accents on the window and a small setting sun disc, extremely limited thin deep ink-navy interior lines, almost no texture, mature and practical. Centered 1:1 icon with equal generous transparent padding and comparable visual weight to Image 1; readable at 48 to 72 pixels. Genuine transparent alpha background; no lighthouse, text, tile, border, badge, shadow, gradient, people, boats, fish, oil rig, photorealism, glossy 3D, cartoon face, or watermark.”
- Oil Rig prompt: “Use case: stylized-concept. Asset type: production game UI destination pictogram for the FSHING browser game. Image 1 is the existing Beach pictogram and authoritative style, palette, transparency, padding, visual weight, and small-size readability reference. Create exactly one compact offshore oil rig pictogram for a future locked destination: a recognizable fixed offshore oil platform in strict front-facing to slight three-quarter silhouette, with a sturdy deck, four simple support legs, one compact derrick tower, and two restrained wave bands beneath it. Bold flat warm-cream screen-printed silhouette, sparse safety-orange accents on one small beacon and one structural panel, extremely limited thin deep ink-navy interior lines, almost no texture, mature and practical. Centered 1:1 icon with equal generous transparent padding and comparable visual weight to Image 1; readable at 48 to 72 pixels. Genuine transparent alpha background; no text, tile, border, badge, shadow, gradient, smoke, flames, people, boats, extra cranes, photorealism, glossy 3D, cartoon face, or watermark.”

### `padlock-icon.png`

- Runtime role: locked Cargo inventory slots
- Generated source size: 1254 × 1254; optimized runtime size: 256 × 256 with authored alpha
- Generation mode: OpenAI built-in GPT Image 2.0 generation followed by local chroma-key removal and Lanczos downscaling
- Prompt: “Use case: stylized-concept. Asset type: game UI padlock icon for the FSHING browser game. Create one original closed padlock pictogram for locked cargo inventory slots: front-facing and symmetrical, with a thick rounded shackle, compact rectangular lock body, and one small keyhole. Restrained bold hand-painted screen-print treatment; warm cream main shape, sparse safety-orange keyhole, very limited ink-navy contour detail; crisp silhouette readable at 30–50 pixels. Exactly one centered icon with generous equal padding on a perfectly flat solid #00FF00 chroma-key background. No navy tile, circle, medallion, border, frame, label, text, extra object, shadow, reflection, or watermark.”
- Processing: The flat chroma key was removed with a soft matte and despill. The full generated source is retained as `output/imagegen/padlock-icon-source.png`; the runtime alpha PNG was reduced to 256 × 256 to avoid shipping unused resolution.

### Job route icons (retired)

- Runtime role: none. `job-freshness-fish.png` and `job-deliver-beacon.png` remain in `src/assets/` as an authoring record of the removed delivery-job route. They are not imported by TypeScript, CSS, or HTML. The live harbor uses the fish market instead.
- Freshness source size: 1254 × 1254; optimized runtime size: 256 × 256 with authored alpha
- Freshness generation mode: OpenAI built-in GPT Image 2.0 generation followed by local chroma-key removal and Lanczos downscaling
- Freshness prompt: “Create one unmistakable freshness pictogram: a lively side-profile fish paired with a crisp fresh leaf and two tiny sparkle accents, reading instantly as fresh fish rather than protection, approval, or a shield. Use a restrained bold screen-printed nautical game UI treatment matching FSHING: warm cream fish, safety-orange leaf and accents, dark navy internal linework, subtle printed texture, and a strong silhouette at 64–96 px. Center it with generous equal padding on a flat solid green chroma-key background. No shield, check mark, thermometer, clock, text, tile, badge, frame, shadow, reflection, or watermark.”
- Deliver source size: 1254 × 1254; optimized runtime size: 256 × 256 with authored alpha
- Deliver generation mode: OpenAI built-in GPT Image 2.0 generation followed by local chroma-key removal and Lanczos downscaling
- Deliver prompt: “Use case: stylized-concept. Asset type: standalone game UI pictogram for the FSHING browser game. Create one original freshwater harbor delivery beacon: a compact wooden navigation tower with a small roof, warm lantern window, short platform rails, and two restrained water strokes at its base. Bold hand-painted screen-print treatment matching the supplied FSHING menu: warm cream body, safety-orange light and accents, limited deep ink-navy outline, slightly irregular crafted edges, crisp silhouette readable at 50–90 pixels. Front-facing with a very slight three-quarter angle, centered with generous equal padding on a perfectly flat solid #FF00FF chroma-key background. No tile, circle, medallion, label, text, extra objects, boat, fish, shadow, reflection, border, frame, watermark, or checkerboard.”
- Processing: the flat chroma key was removed with a soft matte and despill. The full generated source is retained as `output/imagegen/job-deliver-beacon-source.png`.
- Presentation: retained only as an authoring record; the job-route markup is no longer emitted

### `mouse-left-click.png`

- Runtime role: white left-click mouse icon shown beside a fishable surface-hook cue and while the player should hold to reel
- Generated size: 1233 × 1275 transparent PNG
- Generation mode: OpenAI built-in image generation on 2 September 2026
- Prompt: “Use case: logo-brand. Asset type: tiny game HUD mouse-control icon, rendered at 36–48 pixels. Create exactly one simplified white computer mouse symbol with a clearly visibly depressed left button. Show the left button as a darker cool-gray inset panel positioned lower than the right button; make the right button white and unpressed. The difference must remain obvious at 36 pixels. Genuinely transparent background; clean, minimal flat 2D game UI glyph; centered upright mouse with generous transparent padding. No text, border, badge, cursor arrow, hand, black background, drop shadow, or watermark.”

### `bin-icon.png`

- Runtime role: remove/release action on occupied Cargo inventory slots
- Generated source size: 1254 × 1254; optimized runtime size: 256 × 256 with authored alpha
- Generation mode: OpenAI built-in GPT Image generation followed by local chroma-key removal and runtime downscaling
- Prompt: “Use case: stylized-concept. Asset type: tiny game UI bin icon for a cargo release control in the FSHING browser game. Create one original, minimal waste-bin pictogram that remains clean and unmistakable at 20 to 24 pixels. Use a front-facing tapered bin body drawn as a sparse warm-cream outline, with a short detached lid, a tiny safety-orange handle accent, and three simple vertical cream slots. Do not use a large filled cream area or heavy outer navy keyline. Keep the screen-printed treatment crisp, geometric, and minimally textured. Exactly one compact centered icon occupying about 58 percent of the canvas on a perfectly flat solid #00FF00 chroma-key background. No text, label, fish, recycling arrows, circle, tile, medallion, frame, border, extra object, reflection, shadow, watermark, checkerboard, photorealism, bevel, or glossy rendering.”
- Processing: The border-sampled green matte was removed with a soft alpha ramp and despill. The result was center-cropped to tighten excess padding, then reduced to 256 × 256. The full generated source is retained as `output/imagegen/bin-icon-source.png`.

## Audio assets

### `Intro music.mp3`

- Runtime path: `src/audio/Intro music.mp3`
- Runtime role: looping music in the main-menu flow (title, menu-origin Settings, and menu-origin Credits)
- Format: MP3, 44.1 kHz stereo, 320 kb/s, duration 2:14
- Playback: `src/services/gameMusic.ts` creates a hidden looping `HTMLAudioElement` and crossfades it out when gameplay starts. `FeedbackService` starts it after the first pointer or key gesture while the main-menu flow is open. It follows saved mute and the live Music volume slider, and pauses while the tab is hidden. The Sound effects slider independently controls synthesized cues.
- Browser autoplay policy: the file is preloaded at boot but does not play until a user gesture unlocks audio.

### `Game Music.mp3`

- Runtime path: `src/audio/Game Music.mp3`
- Runtime role: looping music across gameplay in the lake and Beach, including harbor and water scenes
- Format: MP3, 44.1 kHz stereo, 320 kb/s, duration 3:14
- Playback: `src/services/gameMusic.ts` creates a hidden looping `HTMLAudioElement` mixed very quietly (`GAME_MUSIC_GAIN` 0.06). `FeedbackService` crossfades it in when gameplay starts and crossfades it out when returning to the main menu. It follows saved mute and the live Music volume slider, and pauses while the tab is hidden. The Sound effects slider independently controls synthesized cues.
- Browser autoplay policy: the file is preloaded at boot but does not play until a user gesture unlocks audio.

## Procedural audio assets

`src/services/feedbackService.ts` creates the implemented sound and haptic feedback at runtime:

| Cue | Source/implementation | Runtime role | Accessible equivalent |
| --- | --- | --- | --- |
| Engine | Filtered triangle oscillator with speed-controlled pitch and gain | Communicate movement intensity | Boat movement and wake state |
| UI | Short sine sweep | Confirm a menu/control action | Pressed/focus state |
| Cast | Filtered noise plus descending sine | Confirm that the line entered the water | Visible hook descent |
| Catch | Noise transient plus two rising tones | Confirm a secured fish | Catch toast, flash, cargo update |
| Collision | Low noise plus descending sawtooth | Communicate hull damage | Named hazard and damage toast |
| Dock | Two descending triangle tones | Confirm arrival | Harbor overlay |
| Delivery | Three-tone rising sequence | Confirm a market sale | Sale popup (`Sold, N fish`) |
| Deny | Descending square tone | Mark an unavailable action | Written reason and disabled state |
| Upgrade | Two rising tones | Confirm permanent progression | New tier/class text |
| Haptics | Optional `navigator.vibrate` patterns per cue | Reinforce action category | Never required to understand state |

The saved mute and volume controls apply to the synthesized master gain and to both looping music elements. Cue sounds are original parameterised synthesis, not recordings or adaptations of another game.

## Runtime constraints

- Production code imports only the files in `src/assets/` and `src/audio/`.
- `output/imagegen/` is retained as the human-reviewable authoring record and is not included by Vite unless explicitly imported.
- CSS uses the generated panel, button, and icon atlas directly. It supplies layout, responsive behavior, text, focus, disabled, high-contrast, and reduced-motion states.
- Canvas rendering may transform, crop, flip, key, and scale generated game sprites and may draw transient simulation effects. It does not synthesize authored interface imagery.

## The Sound • Unreal 5 desktop edition

Only the Unreal build cooks `Unreal/Content/Sound`. Source geometry is authored in Blender using the reproducible scripts under `Unreal/Art`. Geometry uses metres in Blender and centimetres in Unreal. Each named object set becomes one static mesh package. The source art at `src/assets/player-boat.png`, the two dock paintings, rig icon, fish sheets and fishing backgrounds provided the visual references.

| Authoring file | Cooked assets | Use |
| --- | --- | --- |
| fleet.py | Boat, Buoy, Skipper, LeftLeg, RightLeg, Fishmonger, Mechanic, Hook | Working boat with anti-fouling paint, tyre slings and cabin fittings, tethered marker, articulated skipper, vendors and tackle |
| fleet.py | Bluegill, Perch, Pike, Snapper, Kingfish, Tuna | Six fish with procedural tail movement |
| port.py | Brindle, Gloam, Rig, Pine, Rock | Towns, deep piles, paneled deck, working winch, pipe manifold, offshore platform and instanced shore dressing |
| basin.py, survey.py | Coast, Seabed | Continuous submerged basin and shoreline, grass and rocky habitat patches, forested headlands and separate close-up fishing stage |
| reefs.py | Snags, Wreck, Reef, Legs | Submerged features for the four habitats |
| effects.py | Water, Wake, Bubble, Line, Skylight | Adaptive surface grid, airborne spray droplet, air bubbles, fishing cord and underwater light |
| materials.py, sea.py | M_Paint, M_Scale, M_Shore, M_Sea, M_Foam, M_Bed, M_Cord, M_Air, M_Depth | PBR weathering, bed caustics, vegetation movement, Single Layer Water, airborne spray and underwater scattering |
| src/assets/fshing-wordmark.png | Wordmark | Existing transparent title texture imported as non-streaming UI art |
| src-tauri/icons/icon.icns | Mac AppIcon | Existing fish emblem extracted into the transient Xcode asset catalogue |

Shipyard revision. Boat has 60,158 triangles. Brindle, Gloam and Rig have 87,576, 87,064 and 74,816 respectively. The deck remains at 1.5 m and supporting piles extend to −5 m. The crew, vendors and leg pivots retain their placement contract.

The material bake preserves linear base colour, metallic, roughness and emission from Principled materials along with split normals. Unreal supplies atmospheric sky, clouds, indirect light, reflections, shadows, exposure and grading. The runtime mixer in `Soundscape.cpp` synthesizes non-musical effects from speed, walking, water and line events. No recorded music, additional sound files or external asset packs are required. See [the Unreal workflow](../Unreal/SKILL.md) for regeneration.

The 493,000-triangle Coast includes both sides of the waterline. Its Blender export also writes the matching 169 × 169 elevation grid to `Unreal/Source/Fshing/Survey.h`. Positive samples are metres below the surface after conversion from decimetres. The chart uses interpolated soundings to paint its 1660 × 1500 colour layer once per game. The material for Coast uses the spare emission channel for blade flex.

Water has 686,792 triangles. Spacing is 15 cm around the boat and increases toward the horizon. A 320 × 320 linear BGRA8 field transmits the current wave height, two spatial derivatives and foam to the ocean shader. It is computed in memory without a texture asset. Wake is a 20-triangle droplet, instanced up to 320 times for ballistic spray. All foam, including propeller churn, is shaded on displaced water. No wake strips remain.
