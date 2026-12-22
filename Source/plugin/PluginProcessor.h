// Mateo Clipper Pro – procesor wtyczki (JUCE 8). Cały DSP w mateo::dsp::Engine (64-bit double).
#pragma once

#include "../dsp/Engine.h"
#include "ParamIDs.h"
#include "PresetManager.h"

#include <juce_audio_processors/juce_audio_processors.h>

// Tekst polski w źródłach (UTF-8; MSVC kompiluje z /utf-8).
inline juce::String PL (const char* utf8) { return juce::String::fromUTF8 (utf8); }

class MateoClipperProAudioProcessor : public juce::AudioProcessor,
                                      private juce::Timer
{
public:
    MateoClipperProAudioProcessor();
    ~MateoClipperProAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Mateo Clipper Pro"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    mateo::dsp::EngineParams readParams() const noexcept;
    mateo::dsp::Engine& getEngine() noexcept { return engine; }
    int computeLatency() const noexcept;

    // COFNIJ / PONÓW – historia zmian wykonanych w oknie wtyczki (automatyka DAW nie trafia do historii)
    void beginUndoableGesture();
    void endUndoableGesture();
    bool canUndo() const noexcept { return ! undoStack.empty(); }
    bool canRedo() const noexcept { return ! redoStack.empty(); }
    void undo();
    void redo();

    // A | B – start w trybie zsynchronizowanym; po wyborze slotu A i B edytuje się niezależnie
    void selectAB (int slot);
    void copyAToB();
    int getABActive() const noexcept { return abActive; }
    bool isABSynced() const noexcept { return abSynced; }

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets { apvts };

    // WYRÓWNAJ GŁOŚNOŚĆ – tylko odsłuch na żywo (silnik wyłącza ją przy renderowaniu offline); zapisywane w projekcie
    void setLoudnessMatch (bool on);
    bool getLoudnessMatch() const noexcept { return loudnessMatchOn.load(); }

private:
    std::vector<float> captureParams (bool forAB) const;
    void applyParams (const std::vector<float>& values, const std::vector<float>* onlyWhereDiffersFrom, bool forAB);
    juce::ValueTree makeABTree() const;
    void loadABFromState();

    struct UndoStep { std::vector<float> before, after; };
    std::vector<UndoStep> undoStack, redoStack;
    std::vector<float> gestureBefore;
    int gestureDepth = 0;
    std::vector<float> abSlots[2];
    int abActive = 0;
    bool abSynced = true;

    template <typename T>
    void processGeneric (juce::AudioBuffer<T>& buffer, bool forceBypass) noexcept;
    void timerCallback() override;
    void ensureStateDefaults();

    mateo::dsp::Engine engine;
    std::atomic<bool> enginePrepared { false };
    std::vector<double> scratch[2];
    int scratchSize = 0;

    struct Raw
    {
        std::atomic<float>* p[std::size (mateo::ids::allParameterIds)] {};
    } raw;
    juce::AudioParameterBool* bypassParam = nullptr;
    std::atomic<bool> loudnessMatchOn { false };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MateoClipperProAudioProcessor)
};
