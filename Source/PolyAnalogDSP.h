/*
  ==============================================================================

    PolyAnalogDSP.h
    Created: 8 Nov 2023 4:51:13pm
    Author:  Alexis ZBIK

  ==============================================================================
*/

#pragma once

#include "DaisyYMNK/DSP/DSP.h"
#include "DaisyYMNK/Helpers/BoundedInt.h"

#include "PolySynth.h"
#include "Lfo.h"

#include "daisysp.h"

using namespace daisysp;
using namespace ydaisy;

#define MIDI_CC_START 10

#define LFO_PARAM(_name) \
LfoType##_name, \
LfoDestination##_name, \
LfoRate##_name, \
LfoAmount##_name

class PolyAnalogDSP : public SyncedDSPKernel {
public:
    enum Parameters {
        PlayMode,
        Glide,
        Volume,
        
        OscWaveformA,
        OscOctaveA,
        
        OscWaveformB,
        OscTuneB,
        
        OscNoise,
        OscMix,
        
        FilterCutoff,
        FilterRes,
        FilterEnv,

        Attack,
        Decay,
        Sustain,
        
        HighPass,
        
        LFO_PARAM(A),
        LFO_PARAM(B),
        
        GlobalOctave,
        Keyboard,
        
        Release,
        AlwaysGlide,
        LfoRetriggerA,
        LfoRetriggerB,
        LfoSyncA,
        LfoSyncB,
        Retrigger,

        Count
    };
    
public:
    PolyAnalogDSP();
    ~PolyAnalogDSP();
    
public:
    virtual void init(int channelCount, double sampleRate) override;
    virtual void process(float** buf, int frameCount) override;
    virtual void processMIDI(MIDIMessageType messageType, int channel, int dataA, int dataB) override;
    void onMidiStart() override;

    const char* getLfoDestName(int lfoIdx);
    const char* getLfoWaveformName(int lfoIdx);
    const char* getPlayModeName();
    int getGlobalOctave();
    int getKeyboardPercent();
    const char* getHighPassName();
    const char* getAlwaysGlideName();
    const char* getLfoRetriggerName(int lfoIdx);
    const char* getLfoSyncName(int lfoIdx);
    const char* getRetriggerName();
    
    void togglePlayMode();
    void toggleLfoDestination(int lfoIndex);
    void toggleLfoWaveform(int lfoIndex);
    void toggleGlobalOctave();
    void toggleKeyboard();
    void toggleHighPass();
    void toggleAlwaysGlide();
    void toggleLfoRetrigger(int lfoIndex);
    void toggleLfoSync(int lfoIndex);
    void toggleRetrigger();
    
    void kill();
    
protected:
    virtual void updateParameter(int index, float value) override;
    
private:
    float getLfoBuffer(int lfoIdx, Lfo::LfoDest target, uint8_t frame, float multiplier = 1.f);
    
private:
    PolySynth synth;
    FastOnePole hpFilter;
    
    static constexpr uint8_t lfoCount = 2;
    const float multipliers[5] = { 0.001f, 0.01f, 0.1f, 1.f, 10.f };

    void applyHighPassStep(int step);
    int highPassStepFromValue(float value) const;
    
    Lfo lfo[lfoCount];
    
    unsigned long timeStamp = 0;
    Limiter limiter;

    /** LFO period in bars (4/4); knob indexes this list when tempo sync is on. */
    const vector<double> syncLfoRatioList = {4., 2., 1., 0.5, 0.25, 1. / 12., 0.125, 0.0625};
    double lfoSyncRatioA = 1.0;
    double lfoSyncRatioB = 1.0;
    bool lfoSyncA = false;
    bool lfoSyncB = false;

    float syncedLfoRateHz(double tempo, double periodBars) const;

};
