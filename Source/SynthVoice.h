/*
  ==============================================================================

    SynthVoice.h
    Created: 10 Jan 2024 2:48:00pm
    Author:  Alexis ZBIK

  ==============================================================================
*/

#pragma once

#include "DaisyYMNK/DSP/DSP.h"
#include "DaisyYMNK/Common/Common.h"
#include "SynthOsc.h"
#include "VoiceFilter.h"

using namespace ydaisy;
using namespace std;

class SynthVoice {
public:
    void init(double sampleRate);
    
    void prepare();
    
    void setGlide(float glide);
    void setAlwaysGlide(bool alwaysGlide);
    void setEnvRetrigger(bool retrigger);
    
    void setGlobalOctave(int octaveOffset);
    
    void setADSR(float attack, float decay, float sustain, float release);
    
    void setWaveform(uint8_t oscIndex, float value);
    void setOctave(int8_t octave);
    void setOscBTune(uint8_t tuneIndex);
    void setOscBPW(float pw);
    void setOscMix(float mix);
    void setNoiseMix(float noiseMix);
    void setFilterMidiFreq(float freq);
    void setFilterRes(float res);
    void setFilterEnv(float env);
    void setFilterKeyboard(float amount);
    
    void setNoteOn(Note note);
    void setNoteOff();
    void kill();
    
    float process(float whiteNoiseIn, float filterMod);
    
    //TO REWRITE
    inline int currentPitch() noexcept {
        return pitch.getGoal();
    }
    
    inline bool isPlaying() noexcept {
        return gate || adsr.IsRunning();
    }
    
    inline bool isPressed() noexcept {
        return gate;
    }
    
private:
    void setPitch(int pitch, bool usePortamento);
    void setGate(bool gate);
    
public:
    static const uint8_t btuneCount = 11;
    
    static const float btune[];
    
    unsigned long noteTimeStamp; //TO REWRITE
    float pitchMod = 0; //TO REWRITE
    
    static const int kAlgorithmCount = 11;
    static const int kOperatorCount = 4;
    
private:
    int8_t octave;
    
    double sampleRate;
    
    long glideFrameLength = 0;
    bool alwaysGlide = true;
    bool envRetrigger = true;
    
    float tune = 0;
    float pw = 0.5;
    float mix = 0.5;
    
    SmoothValue pitch;
    bool gate = false;
    
    static const uint8_t oscCount = 2;
    
    float noiseMix = 0;

    SynthEnv adsr;
    SynthOsc oscs[oscCount];
    VoiceFilter voiceFilter;
};
