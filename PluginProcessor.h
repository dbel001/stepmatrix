#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include "Params.h"
#include "Dsp.h"

class StepMatrixProcessor : public juce::AudioProcessor
{
public:
    static constexpr int numRows  = SM::numFx;
    static constexpr int numSteps = SM::numSteps;

    StepMatrixProcessor();
    ~StepMatrixProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "StepMatrix"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // griglia
    bool getCell (int row, int step) const { return grid[(size_t) (row * numSteps + step)].load(); }
    void setCell (int row, int step, bool v) { grid[(size_t) (row * numSteps + step)].store (v); }
    void randomize();
    void clearGrid();
    bool isFxEnabled (int fx) const { return pOn[fx]->load() > 0.5f; }
    int getCurrentStep() const { return currentStep.load(); }

    // preset
    static int getNumPresets();
    static const char* getPresetName (int i);
    void loadPreset (int i);
    int getPresetIndex() const { return presetIndex.load(); }

    // info per la grafica
    std::atomic<float> outLevel { 0.0f };
    std::atomic<float> patternPos { 0.0f };
    std::atomic<double> bpmShown { 120.0 };
    std::atomic<double> srShown { 44100.0 };
    std::array<std::atomic<float>, 128> waveHist;
    std::atomic<int> waveW { 0 };

    juce::AudioProcessorValueTreeState apvts;

private:
    struct FxP { bool en = true; int mode = 0; float p[4] {}; float mix = 0.5f; };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void effectStepStart (const FxP* fp);
    void captureLoop (const FxP& f);
    void doLoop (const FxP& f, float act, float* s);
    void doStretch (const FxP& f, float act, float* s);
    void doVari (const FxP& f, float act, float* s);
    void updateSpread (const FxP& f);
    void doSpread (const FxP& f, float act, float* s);
    void doBlur (const FxP& f, float act, float* s);
    void doDistort (const FxP& f, float act, float* s);
    void doColor (const FxP& f, float act, float* s);
    void doSpace (const FxP& f, float act, float* s);

    // parametri
    std::atomic<float>* pOn[numRows] {};
    std::atomic<float>* pMode[numRows] {};
    std::atomic<float>* pP[numRows][4] {};
    std::atomic<float>* pMix[numRows] {};
    std::atomic<float>* pIn = nullptr;
    std::atomic<float>* pOut = nullptr;
    std::atomic<float>* pLen = nullptr;
    std::atomic<float>* pPower = nullptr;

    std::array<std::atomic<bool>, (size_t) (numRows * numSteps)> grid;
    std::atomic<int> currentStep { 0 };
    std::atomic<int> presetIndex { 0 };

    // tempo e stato generale
    double sr = 44100.0, spq = 22050.0, stepLen = 5000.0, freePpq = 0.0;
    long long curNow = 0;
    unsigned int sampleCounter = 0;
    bool ctl = false;
    int lastStep = -1;
    bool stepOn[numRows] {};
    float actSm[numRows] {};
    juce::Random rng;
    Ring ring[2];
    float wavePeak = 0.0f, levelLocal = 0.0f;
    int waveCount = 0;

    // loop
    long long loopStart = 0;
    int loopLen = 1, loopCounter = 0;
    double retrigTimer = 0.0, retrigInterval = 1.0e9;
    float repGain = 1.0f;

    // stretch
    struct Grain { double pos = 0.0; int age = 0, len = 1; bool on = false; };
    Grain grains[4];
    double grainTimer = 0.0, stretchOffset = 0.0;
    long long freezeIdx = 0;
    float lfHold[2] {};
    int lfCount[2] {};
    float lfBits = 16.0f;

    // varispeed
    double varOffset = 0.0, varT = 0.0, wobblePhase = 0.0;
    float varPitch = 1.0f;

    // spread
    static constexpr int maxBands = 12;
    struct Band
    {
        juce::dsp::StateVariableTPTFilter<float> filt;
        DelayLine dl;
        float cur = 0.0f, tgt = 100.0f, gl = 0.7f, gr = 0.7f;
    };
    std::array<Band, (size_t) maxBands> bands;
    float rnd1[maxBands] {}, rnd2[maxBands] {};
    int lastBands = 0;

    // blur
    struct BlurCh { DelayLine ap[4]; DelayLine fbd; float lp = 0.0f; };
    BlurCh blur[2];
    float blurSizeS = 0.0f, blurSizeT = 1000.0f, blurFb = 0.5f, blurG = 0.4f, blurK = 0.5f;

    // distort
    float dGain = 1.0f, dBias = 0.0f, dK = 0.5f, dQ = 1024.0f, dcS[2] {}, dLp[2] {};
    int dBits = 16;

    // color
    DelayLine col[2];
    double colPhase = 0.0;
    float colRate = 1.0f;

    // space
    struct SpaceCh { DelayLine pre, dl; float lp = 0.0f; };
    SpaceCh sp[2];
    juce::Reverb reverb;
    float spPre = 1.0f, spTime = 1000.0f, spFb = 0.3f, spDk = 0.5f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StepMatrixProcessor)
};
