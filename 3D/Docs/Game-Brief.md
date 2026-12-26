# FSHING 3D • The Sound

The separate Unreal Engine 5 desktop adaptation shares FSHING's fishing and market loop. The [2D browser and Tauri editions](../../2D/README.md) retain their existing versions, saves and rules. The 3D edition starts in one navigable sound. A player can helm the blue working boat in two horizontal dimensions, moor and walk through two different waterfront towns. The market, outfitter and boat are physical destinations. Brindle's timber sheds and Gloam's beacon frame a route past Sunward Shoal, Mosswater Pool and Outer Gloam to an offshore oil rig. A sandy coast links lake and beach fishing in this chart.

Steer a lure in a perspective underwater view. Reel during lulls and release during runs. Sell cargo at moving local prices and spend shells on gear. The offshore finale requires upgraded tackle, a landing at the rig, a deck task and a deep catch. Completing it keeps the chart open for free play. Store progress separately from browser saves. Preserve accessible text cues, pause, mute, contrast and reduced motion.

Use the original blue hull, raked ivory cabin, boom and stern crate as the boat reference. Work from the day docks' silhouettes, pine layers, ironwork and amber lamps, the rig icon's braced legs and crown beacon, and the underwater art's blue-green depth gradient. Use Blender models at real scale with Unreal materials and a continuous 3D camera. Acceptance requires a launched Unreal game, playable fishing, trade, upgrades, distinct walkable harbors, an accessible rig, a tested finale and restart, and comparison of the rendered scenes against those references.

## 3D chart and controls

| Site | Position in metres (east, south) | Residents or service | Gate |
| --- | --- | --- | --- |
| Brindle Harbor | −105, 0 | Fish market and outfitter | Open |
| Sunward Shoal | −56, 0 | Bluegill, Perch | Open |
| Mosswater Pool | 0, −38 | Perch, Pike | Line I |
| Gloam Ferry | 105, 5 | Fish market and outfitter | Open |
| Outer Gloam | 60, 30 | Snapper, Kingfish | Line I |
| Oil Rig | 20, 115 | Winch and trophy hand-in | Line II to start winch |
| Rig Deep | 20, 70 | Kingfish, Tuna | Line II and active winch |

Begin afloat near Brindle. Go straight ahead to the amber buoy. **W/S** set forward or reverse thrust, **A/D** steer, **Shift** boosts, **Space** brakes and dragging with the right mouse button orbits the camera. Press **E** within 10 m of a buoy or pier mooring at 3.5 m/s or slower. **Tab** opens the chart. Press **Space** there to compare both markets. **P** pauses. **Esc** closes the current activity or pauses. **M**, **H** and **R** toggle mute, high contrast and reduced motion. **Q** quits from pause. The title, chart, pause, market and outfitter screens show the cursor and let it leave the game window. Returning to play hides and captures it again.

Use **WASD** to steer the hook in the underwater view. A fish within 0.47 m takes the hook. Hold **Space** or the left mouse button to reel during a lull. Release during a run. Counter the fish’s pull with the indicated A or D to hold your gain and reel up to 28% faster during the next lull. An unopposed run takes 7% of landing progress per second. The length of each phase varies by up to 12%. A full strain meter snaps the line. Reeling has a 45-second limit. The skipper may try again at the same buoy after a loss.

On foot, **W** is inland, **S** is toward the boat, **A/D** cross the quay and **Shift** sprints. Walk up to a stall and press **E**, then **W/S** and **E** to choose and confirm. Each stall honours its quote while open. At the rig, start the winch, catch a tuna at Rig Deep and bring the tag to the winch for 150 shells. The tag survives selling the fish. Completion keeps all sites open.

## 3D balance and persistence

The fixed step is 1/120 s. Cruising speed is 11 m/s plus 2.5 per engine tier. Reverse reaches 5 m/s. Engine response, forward drag and lateral resistance are in `BoatDynamics.h`. Brake deceleration in m/s² is 4.65 + 0.35 × engine tier + 0.035 × forward speed². The starter boat needs about 9.2 m to stop at cruise. Check the stopping distance readout on approach. Dock and cast gates use total speed over ground. The rudder takes 0.286 s to reach full lock and 0.20 s to centre. Steering requires water flow, reverses astern and continues briefly after release. A tethered float moves aside on a close pass. Boost gives 1.35× forward speed, drains 16% per second and recharges 12% per second. Walking and sprinting are 4.6 and 7 m/s. A day lasts 210 simulation seconds. The two towns have opposing ten-day price cycles of up to ±10% around 26, 32, 58, 48, 74 and 130 shells for Bluegill, Perch, Pike, Snapper, Kingfish and Tuna.

| Gear | First and second cost in shells | Effect per tier |
| --- | --- | --- |
| Line | 22, 84 | Open further grounds and add 12% strain capacity |
| Reel | 30, 75 | Add 17% reel speed and 12.5% strain capacity |
| Engine | 42, 86 | Add 2.5 m/s |
| Hold | 38, 65 | Add two fish to the starting three |

The Unreal save slot `TheSound1` uses schema 1. It validates the record length, version, money, days, gear, cargo capacity and rig progress. It stores the market clock in whole seconds, sales count, cargo, upgrades, shells, rig status and three accessibility settings. Loading starts the boat near Brindle. Trips, open counters, active fights and boost heat reset. Browser and desktop webview saves remain independent.

## Living Sound overhaul

Make the playable Mac voyage feel like piloting a displacement fishing boat on coastal water. Propeller thrust, rudder response, sideways drift, drag, stopping distance and low-speed manoeuvring should matter. Retain keyboard access, a practical way to stop at every buoy, and the complete route through both towns and the rig. Give the skipper meaningful repeat trade decisions beyond buying the two line upgrades and improve feedback during fights.

Replace the uniform patterned surface treatment with material-specific PBR wear. Build a continuous submerged basin with shoals, channels and seabed detail, and use the same depth and shoreline information on the nautical chart. Waves should lift the hull and buoys. The bow should part the water, and displaced wake crests and aerated prop wash should follow the path travelled and settle after stopping. Preserve clear interaction prompts, legibility at 4:3, reduced camera motion and existing saves.

### Daily fish orders

Each town offers one daily order. Sell both fish together. Each complete pair in that transaction pays the listed bonus in addition to the daily quote. The chart compares proceeds from the entire hold. A distant buyer is recommended when it pays at least eight extra shells or makes the next line affordable. After the rig trophy, the skipper can keep fulfilling orders. Orders are derived from the saved day, so schema 1 saves still work.

| Day in the repeating cycle | Brindle | Gloam |
| --- | --- | --- |
| 1 | Perch | Pike |
| 2 | Snapper | Bluegill |
| 3 | Kingfish | Perch |
| 4 | Bluegill | Tuna |
| 5 | Pike | Perch |
| 6 | Bluegill | Kingfish |
| 7 | Perch | Snapper |
| 8 | Tuna | Bluegill |

Pair bonuses in shells are 20 for Bluegill, 24 for Perch, 44 for Pike, 36 for Snapper, 56 for Kingfish and 98 for Tuna.

### Interface at play distance

At sea, the compass shows speed in knots. Its outer arc shows remaining boost and the dot below shows rudder position. Stopping distance appears above the docking speed limit. Pause shows controls for the current activity. **Tab** opens the route and daily orders. **Space** switches between route and prices while the chart is open. At the market, + amounts are stack payouts including bonuses. Empty rows show unit prices. At the outfitter, each filled mark represents one fitted tier. During a run, release the reel and lean toward the arrow with the displayed key.
