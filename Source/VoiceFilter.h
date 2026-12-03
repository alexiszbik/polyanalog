/*
  ==============================================================================

    VoiceFilter.h
    Created: 3 Dec 2026
    Author:  Alexis ZBIK

  ==============================================================================
*/

#pragma once

#include "DaisyYMNK/Common/Common.h"

// Per-voice 4-pole lowpass (ZDF ladder + saturating feedback), with envelope and LFO on cutoff.
class VoiceFilter {
public:
    void init(double sampleRate);
    void reset();

    void setCutoffMidi(float midiFreq);
    void setResonance(float res);
    void setEnvelopeAmount(float amount);
    void setKeyboardAmount(float amount);

    float process(float input, float filterMod, float envOut, float pitchMidi);

private:
    void updateLowpass(float midiNote);
    void setCutoffHz(float cutoffHz);
    void setResonanceAmount(float resonance);
    void updateCoefficients();
    float processLadder(float in);

    static constexpr int kPoleCount = 4;
    static constexpr int kCoeffUpdateInterval = 1;
    static constexpr float kMaxMidiNote = 132.f;
    static constexpr float kEnvPitchMod = 90.f;
    static constexpr float kKeyboardCenterNote = 48.f;
    static constexpr float kMaxK = 5.3f;
    static constexpr float kSaturationLevel = 2.4f;
    static constexpr float kBassCompensation = 0.75f;

    float sampleRate = 48000.f;
    float cutoffHz = 1000.f;
    float feedbackK = 0.f;

    float G = 0.f;
    float G2 = 0.f;
    float G3 = 0.f;
    float G4 = 0.f;
    float oneMinusG = 1.f;
    float loopGain = 1.f;
    float ladderState[kPoleCount] = {};

    float cutoffMidi = 800.f;
    float resonance = 0.5f;
    float envelopeAmount = 0.25f;
    float keyboardAmount = 0.f;

    int coeffUpdateCounter = 0;
};
