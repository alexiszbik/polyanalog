/*
  ==============================================================================

    Lfo.h
    Created: 17 Dec 2025 10:00:43am
    Author:  Alexis ZBIK

  ==============================================================================
*/

#pragma once

#include "daisysp.h"

using namespace std;
using namespace daisysp;

class Lfo {
public:
    enum LfoDest {
        LfoDest_None = 0,
        LfoDest_Pitch,
        LfoDest_FilterCutoff,
        
        LfoDest_Count
    };
    
    const char* destinationNames[3] = {
        "None", "Pitch", "FilterCutoff"
    };
    
    enum LfoWave {
        LfoWave_Triangle = 0,
        LfoWave_Saw,
        LfoWave_InvSaw,
        LfoWave_Square,
        LfoWave_Random,
        LfoWave_Smooth,

        LfoWave_Count
    };

    const char* waveformNames[LfoWave_Count] = {
        "Triangle", "Saw", "InvSaw", "Square", "Random", "SmRandom"
    };
    
public:
    Lfo();
    ~Lfo() = default;

public:
    void init(double sampleRate);
    void process(size_t frameCount);
    
    void setAmount(float amount);
    void setRate(float rate);
    void setRateHz(float hz);
    void setWaveform(float value);
    const char* getWaveformName() const;
    void retrigger();
    
    void setDestinationValue(float value);
    
    float getBuffer(LfoDest target, uint8_t frame, float multiplier = 1.f);
    
    const LfoDest& getDestination();

private:
    static constexpr uint8_t lfoBufSize = 128;
    float buffer[lfoBufSize];
    
    float nextRandom();
    float nextSmoothSample();

    Oscillator osc;
    LfoDest dest = LfoDest_None;
    LfoWave waveform = LfoWave_Triangle;
    float level = 1.f;
    float held = 0.f;
    float rateHz = 1.f;
    float sampleRate = 48000.f;
    float smoothFrom = 0.f;
    float smoothInterval = 0.f;
    float smoothPhase = 0.f;
    uint32_t rngState = 1u;
};
