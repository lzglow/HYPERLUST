#include "PresetManager.h"
#include "Parameters.h"
#include "FactoryPresetData.h"

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& apvtsRef)
    : apvts (apvtsRef)
{
    ensureDirectory (getUserPresetDirectory());
    ensureDirectory (getFactoryPresetDirectory());
    seedFactoryPresetsIfNeeded();
}

// ---- Factory preset seeding ------------------------------------------------

void PresetManager::seedFactoryPresetsIfNeeded()
{
    auto factoryDir = getFactoryPresetDirectory();

    // Variable names are mangled from filenames by juce_add_binary_data:
    // spaces and dots → underscores; leading digit → prepend underscore.
    static const struct { const char* filename; const char* data; int size; } kPresets[] =
    {
        { "01 Init.hyperlust",         HyperlustPresets::_01_Init_hyperlust,         HyperlustPresets::_01_Init_hyperlustSize         },
        { "02 Lead Cutting.hyperlust", HyperlustPresets::_02_Lead_Cutting_hyperlust, HyperlustPresets::_02_Lead_Cutting_hyperlustSize },
        { "03 Bass Doom.hyperlust",    HyperlustPresets::_03_Bass_Doom_hyperlust,    HyperlustPresets::_03_Bass_Doom_hyperlustSize    },
        { "04 Vintage Buzz.hyperlust", HyperlustPresets::_04_Vintage_Buzz_hyperlust, HyperlustPresets::_04_Vintage_Buzz_hyperlustSize },
        { "05 Lead Stack.hyperlust",   HyperlustPresets::_05_Lead_Stack_hyperlust,   HyperlustPresets::_05_Lead_Stack_hyperlustSize   },
        { "06 Clean Boost.hyperlust",  HyperlustPresets::_06_Clean_Boost_hyperlust,  HyperlustPresets::_06_Clean_Boost_hyperlustSize  },
        { "07 Velvet Fuzz.hyperlust",  HyperlustPresets::_07_Velvet_Fuzz_hyperlust,  HyperlustPresets::_07_Velvet_Fuzz_hyperlustSize  },
        { "08 Metal Wall.hyperlust",   HyperlustPresets::_08_Metal_Wall_hyperlust,   HyperlustPresets::_08_Metal_Wall_hyperlustSize   },
        { "09 Octave Up.hyperlust",    HyperlustPresets::_09_Octave_Up_hyperlust,    HyperlustPresets::_09_Octave_Up_hyperlustSize    },
        { "10 Sub Bass.hyperlust",     HyperlustPresets::_10_Sub_Bass_hyperlust,     HyperlustPresets::_10_Sub_Bass_hyperlustSize     },
        { "11 Gated Bite.hyperlust",   HyperlustPresets::_11_Gated_Bite_hyperlust,   HyperlustPresets::_11_Gated_Bite_hyperlustSize   },
        { "12 Ambient Bloom.hyperlust",HyperlustPresets::_12_Ambient_Bloom_hyperlust,HyperlustPresets::_12_Ambient_Bloom_hyperlustSize},
        { "13 Silicon Bite.hyperlust", HyperlustPresets::_13_Silicon_Bite_hyperlust, HyperlustPresets::_13_Silicon_Bite_hyperlustSize },
        { "14 Doom Riff.hyperlust",    HyperlustPresets::_14_Doom_Riff_hyperlust,    HyperlustPresets::_14_Doom_Riff_hyperlustSize    },
        { "15 Sparkle.hyperlust",      HyperlustPresets::_15_Sparkle_hyperlust,      HyperlustPresets::_15_Sparkle_hyperlustSize      },
        { "16 Scoop King.hyperlust",   HyperlustPresets::_16_Scoop_King_hyperlust,   HyperlustPresets::_16_Scoop_King_hyperlustSize   },
        { "17 Warm Drive.hyperlust",   HyperlustPresets::_17_Warm_Drive_hyperlust,   HyperlustPresets::_17_Warm_Drive_hyperlustSize   },
        { "18 Phase Warp.hyperlust",   HyperlustPresets::_18_Phase_Warp_hyperlust,   HyperlustPresets::_18_Phase_Warp_hyperlustSize   },
        { "19 Wide Fuzz.hyperlust",    HyperlustPresets::_19_Wide_Fuzz_hyperlust,    HyperlustPresets::_19_Wide_Fuzz_hyperlustSize    },
        { "20 Ring Warp.hyperlust",    HyperlustPresets::_20_Ring_Warp_hyperlust,    HyperlustPresets::_20_Ring_Warp_hyperlustSize    },
    };

    for (const auto& p : kPresets)
    {
        auto dest = factoryDir.getChildFile (p.filename);
        if (dest.existsAsFile())
            continue;

        dest.replaceWithData (p.data, static_cast<size_t> (p.size));
    }
}

// ---- A/B -------------------------------------------------------------------

void PresetManager::storeA() { abState.slotA = captureState(); }
void PresetManager::storeB() { abState.slotB = captureState(); }
bool PresetManager::recallA() { return abState.hasA() && applyState (abState.slotA); }
bool PresetManager::recallB() { return abState.hasB() && applyState (abState.slotB); }

// ---- State helpers ---------------------------------------------------------

juce::ValueTree PresetManager::captureState() const
{
    return apvts.copyState();
}

bool PresetManager::applyState (const juce::ValueTree& state)
{
    // Hardening: reject trees whose root tag doesn't match our APVTS state type.
    if (! state.isValid() || state.getType() != apvts.state.getType())
        return false;

    apvts.replaceState (state);
    return true;
}

// ---- Directories -----------------------------------------------------------

juce::File PresetManager::rootDir()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("HYPERLUST");
}

juce::File PresetManager::ensureDirectory (const juce::File& dir)
{
    if (! dir.exists())
        dir.createDirectory();
    return dir;
}

juce::File PresetManager::getUserPresetDirectory() const
{
    return rootDir().getChildFile ("Presets").getChildFile ("User");
}

juce::File PresetManager::getFactoryPresetDirectory() const
{
    return rootDir().getChildFile ("Presets").getChildFile ("Factory");
}

juce::File PresetManager::getUserDefaultFile() const
{
    return rootDir().getChildFile ("user_default.xml");
}

// ---- Disk I/O --------------------------------------------------------------

bool PresetManager::savePreset (const juce::String& name)
{
    auto safeName = juce::File::createLegalFileName (name).trim();
    if (safeName.isEmpty())
        return false;

    auto file = getUserPresetDirectory().getChildFile (safeName + presetExtension);

    auto state = captureState();
    auto xml = state.createXml();
    if (xml == nullptr)
        return false;

    return xml->writeTo (file);
}

bool PresetManager::loadPreset (const juce::File& file)
{
    if (! file.existsAsFile())
        return false;

    auto xml = juce::parseXML (file);
    if (xml == nullptr)
        return false;

    auto state = juce::ValueTree::fromXml (*xml);
    return applyState (state);
}

bool PresetManager::renamePreset (const juce::File& file, const juce::String& newName)
{
    if (! file.existsAsFile())
        return false;

    auto safeName = juce::File::createLegalFileName (newName).trim();
    if (safeName.isEmpty())
        return false;

    auto target = file.getParentDirectory().getChildFile (safeName + presetExtension);
    if (target == file)
        return true;

    return file.moveFileTo (target);
}

bool PresetManager::deletePreset (const juce::File& file)
{
    return file.deleteFile();
}

juce::Array<juce::File> PresetManager::getFactoryPresets() const
{
    juce::Array<juce::File> out;
    auto dir = getFactoryPresetDirectory();
    if (dir.exists())
        dir.findChildFiles (out, juce::File::findFiles, false,
                            juce::String ("*") + presetExtension);
    return out;
}

juce::Array<juce::File> PresetManager::getUserPresets() const
{
    juce::Array<juce::File> out;
    auto dir = getUserPresetDirectory();
    if (dir.exists())
        dir.findChildFiles (out, juce::File::findFiles, false,
                            juce::String ("*") + presetExtension);
    return out;
}

// ---- User default ----------------------------------------------------------

bool PresetManager::setCurrentAsUserDefault()
{
    auto state = captureState();
    auto xml = state.createXml();
    if (xml == nullptr)
        return false;

    return xml->writeTo (getUserDefaultFile());
}

bool PresetManager::clearUserDefault()
{
    auto f = getUserDefaultFile();
    return ! f.existsAsFile() || f.deleteFile();
}

bool PresetManager::loadUserDefaultIfExists()
{
    auto f = getUserDefaultFile();
    if (! f.existsAsFile())
        return false;
    return loadPreset (f);
}

// ---- Factory reset ---------------------------------------------------------

void PresetManager::factoryReset()
{
    // 12 o'clock for every continuous control + mode = Gain Boost,
    // per spec: "Factory reset defaults all controls to 12 o'clock, mode set to Gain Boost."
    auto setParam = [this] (const juce::String& id, float raw)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (raw));
    };

    setParam (ParamIDs::mode.getParamID(),         3.0f);   // Gain Boost (last index)
    setParam (ParamIDs::gain.getParamID(),         30.0f);  // 0–60 dB midpoint
    setParam (ParamIDs::inputGain.getParamID(),    0.0f);
    setParam (ParamIDs::level.getParamID(),        0.0f);
    setParam (ParamIDs::dcBlock.getParamID(),      1.0f);   // always on
    setParam (ParamIDs::bass.getParamID(),         0.0f);
    setParam (ParamIDs::treble.getParamID(),       0.0f);
    setParam (ParamIDs::midGain.getParamID(),      0.0f);
    setParam (ParamIDs::midFreq.getParamID(),      1200.0f);
    setParam (ParamIDs::octave.getParamID(),       0.0f);   // Off
    setParam (ParamIDs::octPlace.getParamID(),     0.0f);   // Serial
    setParam (ParamIDs::octMix.getParamID(),       50.0f);
    setParam (ParamIDs::phaseOn.getParamID(),     0.0f);
    setParam (ParamIDs::phaseInvert.getParamID(), 0.0f);
    setParam (ParamIDs::phaseDelay.getParamID(),  0.0f);  // 0° = transparent
    setParam (ParamIDs::oversample.getParamID(),   1.0f);   // 2× (3-pos midpoint)
    setParam (ParamIDs::inputMode.getParamID(),    0.0f);   // -10 dBV
    setParam (ParamIDs::width.getParamID(),        100.0f); // unity stereo
    setParam (ParamIDs::wetDry.getParamID(),       50.0f);
    setParam (ParamIDs::limiterOn.getParamID(),    0.0f);
    setParam (ParamIDs::visMode.getParamID(),      1.0f);   // Auto
    setParam (ParamIDs::visIntensity.getParamID(), 0.5f);
    setParam (ParamIDs::visMinimal.getParamID(),   0.0f);
    setParam (ParamIDs::anEnabled.getParamID(),    1.0f);

    // Bypass
    setParam (ParamIDs::bypass.getParamID(),       0.0f);
    setParam (ParamIDs::transpose.getParamID(),    0.0f);   // no pitch shift
    setParam (ParamIDs::monoInput.getParamID(),    0.0f);   // stereo

    // Noise Gate — spec-correct defaults (2ms attack, 40ms hold, 120ms release, -50dB threshold)
    setParam (ParamIDs::ngEnabled.getParamID(),    0.0f);
    setParam (ParamIDs::ngThreshold.getParamID(),  -50.0f);
    setParam (ParamIDs::ngReduction.getParamID(),  40.0f);
    setParam (ParamIDs::ngAttack.getParamID(),     2.0f);
    setParam (ParamIDs::ngHold.getParamID(),       40.0f);
    setParam (ParamIDs::ngRelease.getParamID(),    120.0f);
    setParam (ParamIDs::ngHysteresis.getParamID(), 3.0f);
    setParam (ParamIDs::ngSync.getParamID(),       0.0f);
    setParam (ParamIDs::ngSyncDiv.getParamID(),    1.0f);   // 1/8
    setParam (ParamIDs::ngMode.getParamID(),       1.0f);   // Soft
    setParam (ParamIDs::ngScHPF.getParamID(),      80.0f);
    setParam (ParamIDs::ngScLPF.getParamID(),      8000.0f);
    setParam (ParamIDs::ngOutputDb.getParamID(),   0.0f);

    // Spectral / Granular Gate
    setParam (ParamIDs::sgMode.getParamID(),       0.0f);   // Off
    setParam (ParamIDs::sgThreshold.getParamID(),  -40.0f);
    setParam (ParamIDs::sgMix.getParamID(),        50.0f);
    setParam (ParamIDs::sgSync.getParamID(),       0.0f);
    setParam (ParamIDs::sgRate.getParamID(),       100.0f);
    setParam (ParamIDs::sgSyncDiv.getParamID(),    2.0f);   // 1/16
    setParam (ParamIDs::sgGrainSize.getParamID(),  50.0f);
    setParam (ParamIDs::sgSmoothing.getParamID(),  10.0f);
}
