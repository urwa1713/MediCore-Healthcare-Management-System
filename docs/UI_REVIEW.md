# MediCore UI Review

This note records the marked issues and how the nine-screen build addresses them.

| Issue | Change |
| --- | --- |
| Doctor form labels sat too close to card dividers, and the form had no Clear button | The directory sits on the left, the form sits on the right, and bucket counts sit below. The form labels have more room, and Clear resets only the form and selection. |
| Routing headings and tables crowded each other, and the screen had no floor plan | The route controls sit above a separate map. Route details and the department directory each have their own card. The highlighted route comes from BFS. |
| Maximize was disabled | The Windows app starts maximized. Restore Down, Minimize, and resizing remain available. Rendering and clicks use the same aspect-ratio-preserving view. |
| The sidebar had seven screens | DSA Monitor and Reports & Analytics now have their own screens and sidebar entries. |
| Shared cards and buttons looked flatter than the references | Translucent burgundy panels and a subtle sheen let the cached, blurred artwork show through. The dashboard hologram and hand are drawn separately at their original scale and position. |
| Headings needed more visual character | Georgia Bold is used for headings and the MediCore wordmark when available. Navigation, form fields and tables use Lato. Title and hover glows use reduced opacity. |

Doctor Management and DSA Monitor adapt the reference’s Trie panels to the approved MediCore SRS, which specifies a Hash Table with Separate Chaining. Demo operations in the monitor use separate in-memory sample data.

The default routing view uses the supplied floor-plan image. A custom department graph uses a graph diagram so its departments are not assigned to unrelated rooms. Reports show recorded appointment statuses, pending simulated cases, and doctor assignments. The current data does not include timestamps or wait duration for date trends and average waits.

Data & Settings previews records read from disk, including appointment history. After reloading, scroll over Data Storage to see available CSV row diagnostics. An open patient or doctor editor blocks sidebar navigation until it is saved or closed.
