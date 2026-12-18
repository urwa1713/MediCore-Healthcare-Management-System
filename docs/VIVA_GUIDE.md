# MediCore viva guide

**One-line introduction.** MediCore is a C++17 and SFML desktop project that uses five data structures to manage fictional hospital records and routing.

## Demo in the DSA Monitor

Open **DSA Monitor → Switch to Demo Mode**. **Reset Demo** restores sample records in memory. Use fictional records for the viva.

| Tab | What to show | What to say |
|---|---|---|
| AVL Tree | Reset Demo. Insert patient ID `5`, then `2`. Read the rotation count below the controls. | Patient ID is the search key. Heights are updated after insertion. A rotation restores balance and keeps lookups O(log n). |
| Hash Table | Find `112`. IDs `102`, `112` and `132` share bucket 2. | The bucket is `ID % 10`. A linked chain stores records that land in the same bucket. |
| Circular Queue | Click **Serve Next** and watch the front move. | First in, first out. Front and rear wrap around the array. Enqueue and dequeue are O(1). |
| Max Heap | Insert category `4` and click **Extract Max**. | Insertion sifts upward. Extraction returns the highest score, then sifts the replacement downward. Earlier intake wins ties. |
| Graph BFS | Run BFS from `0` to `3`. Step through the visits. Then open Department Routing and try the same pair. | BFS uses a FIFO queue, a visited array, and parent links. The path is Emergency → Reception → Cardiology, two hops. The map's turns are drawing coordinates. |

**CSV in one sentence.** Save writes records to local CSV files. Reload reads the records and rebuilds the structures in memory. The Saved CSV Preview reads the files on disk. After a reload, scroll over Data Storage to see the file, row number and reason for skipped rows.

## Easy code changes to explain

| If the instructor asks | Where to look | What changes |
|---|---|---|
| Make titles bigger | `include/gui/theme/UIConstants.hpp` → `FontTitle` | Changes the shared page titles. |
| Soften the glow | `include/gui/theme/Theme.hpp` → `TitleGlow` | Lower the last value, the alpha channel, to make the halo fainter. |
| Change the heading font | `src/gui/resources/FontManager.cpp` → `getHeading` | Headings use the installed Georgia Bold, with Lato Bold as a fallback. |
| Explain the glass effect | `src/gui/screens/DashboardScreen.cpp` → `makeBlurredBackdrop` and `src/gui/components/DrawUtils.cpp` → `drawGlassPanel` | The blur is cached on load, then the renderer draws translucent panels and sharp text over it. |
| Change the logo tint | `include/gui/theme/Theme.hpp` → `BrandLogoTint` | Changes the color applied to the same logo image in the sidebar. |
| Change one sidebar icon | `src/gui/components/Sidebar.cpp` → `drawNavIcon` | Selects which SFML shape drawing appears next to a screen name. |
| Spread the cards farther apart | `include/gui/theme/UIConstants.hpp` → `CardSpacing` | Changes the gap on layouts that use that constant. Preview at both window sizes. |
| Point to the routing calculation | `src/dsa/DepartmentGraph.cpp` → `BFS` and `reconstructPath` | Shows how visited departments and parent IDs produce the route. |

**How the UI connects to the data.** A screen handles a click, calls its manager, and redraws from the returned records. The manager works with the data structure. SFML draws the resulting values on the screen.

**What the complexity covers.** The circular queue operations are O(1). Check-in also checks the patient and appointment ID, and a save writes CSV records. BFS with the adjacency matrix is O(V²) and finds the route with the fewest department hops.

**Build after a code change.** Run `cmake --build build --target MediCore` from the project folder with the configured compiler available. Then open `build/bin/MediCore.exe`.
