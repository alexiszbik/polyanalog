/*
  ==============================================================================

    VoiceFilter.cpp
    Created: 3 Dec 2026
    Author:  Alexis ZBIK

  ==============================================================================
*/

#include "VoiceFilter.h"

#include <cmath>
#include "daisysp.h"

void VoiceFilter::init(double inSampleRate) {
    sampleRate = static_cast<float>(inSampleRate);
    reset();
    updateCoefficients();
    coeffUpdateCounter = 0;
}

void VoiceFilter::reset() {
    for (float& s : ladderState) {
        s = 0.f;
    }
}

void VoiceFilter::setCutoffMidi(float midiFreq) {
    cutoffMidi = midiFreq;
}

void VoiceFilter::setResonance(float res) {
    resonance = res;
}

void VoiceFilter::setEnvelopeAmount(float amount) {
    envelopeAmount = amount;
}

void VoiceFilter::setKeyboardAmount(float amount) {
    keyboardAmount = amount;
}

void VoiceFilter::setCutoffHz(float hz) {
    const float clamped = daisysp::fclamp(hz, 20.f, sampleRate * 0.45f);
    if (clamped == cutoffHz) {
        return;
    }
    cutoffHz = clamped;
    updateCoefficients();
}

void VoiceFilter::setResonanceAmount(float res) {
    feedbackK = daisysp::fclamp(res, 0.f, 1.f) * kMaxK;
    updateCoefficients();
}

void VoiceFilter::updateCoefficients() {
    const float g = tanf(static_cast<float>(M_PI) * cutoffHz / sampleRate);

    G = g / (1.f + g);
    G2 = G * G;
    G3 = G2 * G;
    G4 = G3 * G;
    oneMinusG = 1.f - G;
    loopGain = 1.f / (1.f + feedbackK * G4);
}

void VoiceFilter::updateLowpass(float midiNote) {
    setCutoffHz(fast_mtof(midiNote));
    setResonanceAmount(resonance);
}

float VoiceFilter::processLadder(float in) {
    const float S = oneMinusG * (G3 * ladderState[0] + G2 * ladderState[1] + G * ladderState[2] + ladderState[3]);
    const float predicted = (G4 * in + S) * loopGain;

    const float u = in * (1.f + kBassCompensation * feedbackK) - feedbackK * predicted;
    float x = kSaturationLevel * daisysp::SoftClip(u / kSaturationLevel);

    for (float& s : ladderState) {
        const float v = (x - s) * G;
        x = v + s;
        s = x + v;
    }

    return x;
}

float VoiceFilter::process(float input, float filterMod, float envOut, float pitchMidi) {
    if (coeffUpdateCounter == 0) {
        float midiFreq = cutoffMidi + envOut * kEnvPitchMod * envelopeAmount + filterMod;
        midiFreq += (pitchMidi - kKeyboardCenterNote) * keyboardAmount;
        if (midiFreq > kMaxMidiNote) {
            midiFreq = kMaxMidiNote;
        }
        updateLowpass(midiFreq);
    }

    coeffUpdateCounter++;
    if (coeffUpdateCounter > kCoeffUpdateInterval) {
        coeffUpdateCounter = 0;
    }

    return processLadder(input);
}