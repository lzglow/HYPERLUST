#pragma once

#include <JuceHeader.h>
#include "ABState.h"

/**
 * PresetManager — owns A/B compare, factory reset, and user preset I/O.
 *
 * Storage layout (macOS):
 *   ~/Library/Application Support/HYPERLUST/
 *     Presets/
 *       Factory/   *.hyperlust  (read-only curated presets — content TBD)
 *       User/      *.hyperlust  (user save/load/rename/delete)
 *     user_default.xml          (loaded on plugin instantiation if present)
 *
 * Threading: every public method is intended to be called from the message
 * thread (GUI). Disk I/O is unsafe on the audio thread.
 */
class PresetManager
{
public:
    static constexpr const char* presetExtension = ".hyperlust";

    explicit PresetManager (juce::AudioProcessorValueTreeState& apvtsRef);

    // ---- A/B compare (in-memory) -------------------------------------------
    void storeA();
    void storeB();
    bool recallA();
    bool recallB();
    bool hasA() const noexcept { return abState.hasA(); }
    bool hasB() const noexcept { return abState.hasB(); }
    void clearAB() noexcept    { abState.clear(); }

    // ---- Disk presets ------------------------------------------------------
    /** Saves current state to ~/.../Presets/User/<name>.hyperlust. Sanitises name. */
    bool savePreset (const juce::String& name);
    bool loadPreset (const juce::File& file);
    bool renamePreset (const juce::File& file, const juce::String& newName);
    bool deletePreset (const juce::File& file);

    juce::Array<juce::File> getFactoryPresets() const;
    juce::Array<juce::File> getUserPresets() const;

    // ---- User default ------------------------------------------------------
    juce::File getUserDefaultFile() const;
    bool setCurrentAsUserDefault();
    bool clearUserDefault();
    /** Called on plugin construction; no-op if file is absent or malformed. */
    bool loadUserDefaultIfExists();

    // ---- Factory reset (12 o'clock + Gain Boost) ---------------------------
    void factoryReset();

    // ---- Folder accessors --------------------------------------------------
    juce::File getUserPresetDirectory() const;
    juce::File getFactoryPresetDirectory() const;

private:
    void seedFactoryPresetsIfNeeded();

    juce::ValueTree captureState() const;
    bool applyState (const juce::ValueTree& state);
    static juce::File rootDir();
    static juce::File ensureDirectory (const juce::File& dir);

    juce::AudioProcessorValueTreeState& apvts;
    ABState abState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresetManager)
};
