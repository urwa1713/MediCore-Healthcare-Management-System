#pragma once

#include <SFML/System/Vector2.hpp>

namespace medicore::floor_plan
{
// Coordinates in the intact 2688 x 1512 hospital_isometric_map.png illustration
// (transparent background; building bounding box is (245, 98) .. (2442, 1426)).
inline constexpr sf::Vector2i SourceCropPos{245, 98};
inline constexpr sf::Vector2i SourceCropSize{2198, 1329};
inline constexpr sf::Vector2f SourceCenter{1343.5f, 762.0f};

inline constexpr const char* Names[] = {
    "Emergency", "Reception", "General Medicine", "Cardiology",
    "Neurology", "Radiology", "Laboratory"
};

struct Entrance
{
    sf::Vector2f pin;
    sf::Vector2f label;
    float labelWidth;
};

// Doorway pins and room-centered label tags on the intact isometric hospital building.
inline constexpr Entrance Entrances[] = {
    {{718, 672}, {530, 745}, 106},     // 0: Emergency (left 3-bed bay doorway)
    {{1046, 848}, {828, 1020}, 102},   // 1: Reception (front lobby turnstile doorway)
    {{1062, 598}, {932, 472}, 144},    // 2: General Medicine (upper-left ward doorway)
    {{1528, 822}, {1650, 886}, 104},   // 3: Cardiology (upper-south cardio/ECG doorway)
    {{1310, 412}, {1360, 224}, 104},   // 4: Neurology (top surgical/neuro suite doorway)
    {{1635, 578}, {1825, 488}, 100},   // 5: Radiology (CT/MRI imaging doorway)
    {{1316, 948}, {1402, 1146}, 108}   // 6: Laboratory (lower-south lab doorway)
};

// Corridor junction waypoints along the visible grey tiled hallways of the intact floor plan.
// Turns only smooth the animated line; they do not add hops to the BFS result.
inline constexpr sf::Vector2f west{982, 742};
inline constexpr sf::Vector2f north{1400, 445};
inline constexpr sf::Vector2f east{1668, 646};
inline constexpr sf::Vector2f south{1282, 912};
inline constexpr int MaxTurns = 2;

struct Corridor
{
    int from, to;
    int turnCount;
    sf::Vector2f turns[MaxTurns];
};

inline constexpr Corridor Corridors[] = {
    {0, 1, 1, {west}},             // Emergency <-> Reception via west hall
    {0, 2, 1, {west}},             // Emergency <-> General Medicine via west hall
    {1, 2, 1, {west}},             // Reception <-> General Medicine via west hall
    {1, 3, 1, {south}},            // Reception <-> Cardiology via south hall
    {1, 6, 1, {south}},            // Reception <-> Laboratory via south hall
    {2, 4, 1, {north}},            // General Medicine <-> Neurology via north hall
    {2, 5, 1, {north}},            // General Medicine <-> Radiology via north hall
    {3, 5, 1, {east}},             // Cardiology <-> Radiology via east hall
    {3, 6, 1, {south}},            // Cardiology <-> Laboratory via south hall
    {4, 5, 1, {north}}             // Neurology <-> Radiology via north hall
};
} // namespace medicore::floor_plan
