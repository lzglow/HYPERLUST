#pragma once

#include <JuceHeader.h>
#include <rubberband/RubberBandStretcher.h>

/**
 * OctaveShifter - Professional pitch shifting using Rubber Band Library
 * Supports octave intervals: +1/+2/+3/-1/-2/-3
 * High quality, low latency, polyphonic, minimal artifacts
 */
class OctaveShifter
{
public:
    OctaveShifter() = default;
    
    ~OctaveShifter() = default;

    void prepare(double sampleRate, int maxBlockSize)
    {
        this->sampleRate = sampleRate;
        this->blockSize = maxBlockSize;

        stretchers.clear();

        for (int ch = 0; ch < 2; ++ch)
        {
            stretchers.push_back (std::make_unique<RubberBand::RubberBandStretcher>(
                static_cast<size_t>(sampleRate),
                1, // Mono per stretcher
                RubberBand::RubberBandStretcher::OptionProcessRealTime |
                RubberBand::RubberBandStretcher::OptionEngineFaster    |
                RubberBand::RubberBandStretcher::OptionWindowShort     |
                RubberBand::RubberBandStretcher::OptionThreadingNever  |
                RubberBand::RubberBandStretcher::OptionChannelsApart
            ));
        }
        
        // Allocate input/output buffers for Rubber Band
        inputBuffer.resize(1); // Mono processing
        outputBuffer.resize(1);
        
        currentShift = 0;
        updatePitchScale();
    }
    
    void reset()
    {
        for (auto& stretcher : stretchers)
            if (stretcher) stretcher->reset();
    }
    
    void setShift(int shift)
    {
        if (currentShift != shift)
        {
            currentShift = shift;
            updatePitchScale();
        }
    }

    // Fine pitch adjustment added on top of the octave selection.
    // -24 to +24 semitones. Combined with octave so a single RubberBand
    // pass handles both, avoiding double-processing latency.
    void setTransposeSemitones(int semitones)
    {
        if (transposeSemitones != semitones)
        {
            transposeSemitones = semitones;
            updatePitchScale();
        }
    }

    /** Returns RubberBand's startup latency in samples (0 when no stretchers created yet). */
    int getLatency() const
    {
        if (stretchers.empty())
            return 0;
        return static_cast<int> (stretchers[0]->getLatency());
    }
    
    /** Returns true when pitch processing is active (octave or transpose non-zero). */
    bool isActive() const noexcept { return currentShift != 0 || transposeSemitones != 0; }

    void processBlock(juce::AudioBuffer<float>& buffer)
    {
        if (!isActive() || stretchers.empty())
            return; // Bypass when both octave and transpose are at unity
        
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();
        
        for (int ch = 0; ch < numChannels && ch < 2; ++ch)
        {
            auto* stretcher = stretchers[ch].get();
            auto* channelData = buffer.getWritePointer(ch);
            
            // Prepare input pointer
            inputBuffer[0] = channelData;
            
            // Feed input to Rubber Band
            stretcher->process(inputBuffer.data(), numSamples, false);
            
            // Retrieve output
            int available = stretcher->available();
            if (available > 0)
            {
                int toRetrieve = std::min(available, numSamples);
                outputBuffer[0] = channelData;
                int retrieved = static_cast<int> (stretcher->retrieve(outputBuffer.data(), toRetrieve));
                // Zero any tail the stretcher didn't fill
                if (retrieved < numSamples)
                    juce::FloatVectorOperations::clear (channelData + retrieved, numSamples - retrieved);
            }
            else
            {
                // Startup latency window — stretcher hasn't accumulated enough input yet.
                // Zero output so no unshifted audio leaks through while the host
                // compensates for the reported latency via setLatencySamples().
                juce::FloatVectorOperations::clear (channelData, numSamples);
            }
        }
    }
    
    // Compatibility method for sample-by-sample processing (used in serial mode)
    float processSample(float input, int /*channel*/)
    {
        // Note: Rubber Band works on blocks, not samples
        // This is a passthrough - use processBlock instead
        return input;
    }
    
    void advanceWritePos()
    {
        // No-op for Rubber Band (block-based processing)
    }
    
private:
    // Convert octave choice index → semitones
    static int octaveChoiceToSemitones(int choice) noexcept
    {
        switch (choice)
        {
            case 1: return  12;   // +1 oct
            case 2: return  24;   // +2 oct
            case 3: return  36;   // +3 oct
            case 4: return -12;   // -1 oct
            case 5: return -24;   // -2 oct
            case 6: return -36;   // -3 oct
            default: return  0;   // Off
        }
    }

    void updatePitchScale()
    {
        const int totalSemitones = octaveChoiceToSemitones(currentShift) + transposeSemitones;
        const double pitchScale  = std::pow(2.0, static_cast<double>(totalSemitones) / 12.0);

        for (auto& stretcher : stretchers)
        {
            if (stretcher)
            {
                stretcher->setPitchScale(pitchScale);
                stretcher->setTimeRatio(1.0);
            }
        }
    }
    
    std::vector<std::unique_ptr<RubberBand::RubberBandStretcher>> stretchers;
    std::vector<const float*> inputBuffer;
    std::vector<float*> outputBuffer;
    
    int currentShift      = 0;
    int transposeSemitones = 0;
    double sampleRate     = 44100.0;
    int blockSize         = 512;
    
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(OctaveShifter)
};
