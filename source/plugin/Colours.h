// Harmo's colours. Each role in a chord has its own colour, the same on the circle and, later, on the instruments
// (decision 2), so a third looks like a third everywhere.

#pragma once

#include "theory/Interval.h"

#include <juce_graphics/juce_graphics.h>

namespace colours
{
const juce::Colour background{0xff252b33};
const juce::Colour ring{0xff4a5563};
const juce::Colour quiet{0xff8a94a1};
const juce::Colour text{0xffe8ebef};

inline juce::Colour forRole(harmo::Role role)
{
    switch (role)
    {
    case harmo::Role::root:
        return juce::Colour(0xff4f8ef7);
    case harmo::Role::third:
        return juce::Colour(0xfff08a4b);
    case harmo::Role::fifth:
        return juce::Colour(0xff3cc08a);
    case harmo::Role::seventh:
        return juce::Colour(0xffb28cf5);
    case harmo::Role::other:
        break;
    }
    return juce::Colour(0xffc9ced6);
}

inline const char* roleName(harmo::Role role)
{
    switch (role)
    {
    case harmo::Role::root:
        return "Root";
    case harmo::Role::third:
        return "Third";
    case harmo::Role::fifth:
        return "Fifth";
    case harmo::Role::seventh:
        return "Seventh";
    case harmo::Role::other:
        break;
    }
    return "Other";
}
} // namespace colours
