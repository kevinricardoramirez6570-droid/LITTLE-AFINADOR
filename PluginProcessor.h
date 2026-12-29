#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <vector>
#include <atomic>

struct ScaleDefinition
{
    const char* name;
    std::vector<int> intervals;
    std::array<float, 12> profile;
};

struct PitchNoteBlock
{
    float startNorm = 0.0f;   // 0..1 dentro de la toma capturada
    float endNorm   = 0.0f;
    float midiNote  = 60.0f;  // nota editada manualmente
    float origMidi  = 60.0f;  // nota original detectada
};

class AfinadorLittleAudioProcessor : public juce::AudioProcessor
{
public:
    AfinadorLittleAudioProcessor();
    ~AfinadorLittleAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Afinador Little"; }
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

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    static const std::vector<ScaleDefinition>& getScales();
    static bool isMidiNoteInScale (int midiNote, int rootNote, int scaleIndex);
    static float snapMidiToScale (float midiNote, int rootNote, int scaleIndex);

    // Deteccion de escala automatica (correlacion Krumhansl-Schmuckler)
    void detectScaleFromHistory();
    void clearPitchHistory();

    // Edicion manual tipo NewTone (bloques y recorte)
    void setManualNotes (const std::vector<PitchNoteBlock>& newNotes);
    std::vector<PitchNoteBlock> getManualNotes() const;
    void sliceNoteAt (int index, float splitNorm);

    // Lecturas atomicas para la UI
    std::atomic<float> currentInputMidi { 0.0f };
    std::atomic<float> currentTargetMidi { 0.0f };
    std::atomic<float> currentCentsOffset { 0.0f };
    std::atomic<bool>  hasPitchLock { false };
    std::atomic<float> lastPlayNorm { 0.0f };

    // Historia de pitch reciente para trazo continuo en la grilla
    std::array<std::atomic<float>, 128> recentTrace {};
    std::atomic<int> traceWritePos { 0 };

private:
    float detectPitchAutocorr (const float* data, int numSamples, double sr);

    double currentSampleRate = 44100.0;
    std::vector<float> analysisBuffer;
    int analysisWritePos = 0;

    // Delay line dual-grain para pitch shifting suave sin artefactos bruscos
    std::vector<float> grainBuffer;
    int grainWritePos = 0;
    double grainPhase = 0.0;
    float smoothedRatio = 1.0f;
    float vibratoPhase = 0.0f;

    // Acumulador de clases de altura (12 semitonos) para Detectar Escala
    std::array<float, 12> pitchClassHistogram {};
    mutable juce::CriticalSection notesLock;
    std::vector<PitchNoteBlock> manualNotes;
    int sampleCounterForTrim = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AfinadorLittleAudioProcessor)
};
