#pragma once

#include <JuceHeader.h>

/**
 * ABState — in-memory snapshots for the A/B compare workflow.
 * Two ValueTree slots; not persisted across sessions, per industry convention.
 */
struct ABState
{
    juce::ValueTree slotA;
    juce::ValueTree slotB;

    bool hasA() const noexcept { return slotA.isValid(); }
    bool hasB() const noexcept { return slotB.isValid(); }

    void clear()
    {
        slotA = {};
        slotB = {};
    }
};
