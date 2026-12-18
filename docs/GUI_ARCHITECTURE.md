# MediCore GUI Architecture

MediCore renders nine desktop screens directly with C++17 and SFML 3.1.0. The SFML layer handles input and drawing. Domain managers and the manual data structures supply the records, counts, and algorithm results shown on screen.

## Window and navigation

The Windows app starts maximized and can be restored, resized, or minimized. `fitWindowView` uses a 1344 × 768 logical layout with an aspect-ratio-preserving viewport. `Application` maps mouse events into the same coordinates before passing them to the controls. The frame rate is capped at 60 FPS.

`Application` owns the window, fonts, shared sidebar and header, and the screen instances. `AppController` owns the screen manager, persistence layer and domain objects. On startup the application loads the saved state, binds the screens and opens Dashboard. After a successful reload or reset it rebinds the screens to the replacement controller.

| Screen | Current behavior |
| --- | --- |
| Dashboard | Displays live workload counts, appointment activity, doctor staffing, system status, and shortcuts. |
| Patient Management | Shows the registered-patient table, profile, editor and AVL preview. |
| Doctor Management | Provides ID and specialty lookup, profile editing and a hash bucket chain preview. |
| Appointments | Checks in, previews, serves or cancels a waiting appointment, with a FIFO preview. |
| Emergency Simulation Desk | Shows fictional cases, scores and heap order. A successful dispatch can open Department Routing. |
| Department Routing | Shows BFS results and route animation on the default floor plan. A custom graph uses a node diagram. |
| DSA Monitor | Displays live structures and separate demo data. Demo Mode supports operations and Graph BFS can step through visits. |
| Reports & Analytics | Shows data-derived counts and charts and exports a CSV report. The record model has no wait-time or date trend data. |
| Data & Settings | Saves or reloads state, previews saved CSV rows, reports invalid rows after reload and confirms demo reset. |

## Typography and materials

- [Theme.hpp](../include/gui/theme/Theme.hpp) defines the dark burgundy palette and reduced title, hover and focus glow. [UIConstants.hpp](../include/gui/theme/UIConstants.hpp) defines the shared measurements and font sizes.
- [FontManager](../src/gui/resources/FontManager.cpp) loads bundled Lato for body text and controls. It uses locally installed Georgia Bold for headings and the MediCore wordmark when available, and falls back to Lato Bold.
- [DashboardScreen.cpp](../src/gui/screens/DashboardScreen.cpp) prepares a static blurred texture from the ambient area of the dashboard artwork at load time. The texture fills the window beneath the panels. The sharp hologram and hand retain their dashboard placement and fade into the backdrop.
- [DrawUtils.cpp](../src/gui/components/DrawUtils.cpp) draws the translucent burgundy panels, soft sheen and borders. It draws text after the panel so labels and controls stay sharp.

## Inputs and feedback

The header and sidebar share one navigation state. Open confirmation dialogs take input first. Patient and doctor editors block sidebar navigation until the form is saved or closed. The application draws notifications and confirmations above the active screen.

Shared components in `include/gui/components/` handle rounded buttons, cards, text fields, dropdowns, scrollable tables and badges. The screens handle validation and set feedback from real backend results. Persistence code and the underlying algorithms are described in [ARCHITECTURE.md](ARCHITECTURE.md) and [INTERFACES.md](INTERFACES.md).
