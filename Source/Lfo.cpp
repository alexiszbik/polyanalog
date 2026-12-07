/*
  ==============================================================================

    Lfo.cpp
    Created: 17 Dec 2025 10:00:43am
    Author:  Alexis ZBIK

  ==============================================================================
*/

#include "Lfo.h"
#include "DaisyYMNK/DSP/DSP.h"

Lfo::Lfo() {
    uint8_t k = lfoBufSize;
    while (k--) {
        buffer[k] = 0;
    }
}

void Lfo::init(double sampleRate) {
    static uint32_t seed = 0xA5A5u;
    seed += 0x9E3779B9u;
    rngState = seed ? seed : 1u;

    this->sampleRate = static_cast<float>(sampleRate);
    osc.Init(this->sampleRate);
    osc.SetAmp(1);
    osc.SetFreq(1);
    osc.SetWaveform(Oscillator::WAVE_TRI);
    waveform = LfoWave_Triangle;
    held = nextRandom();
}

float Lfo::nextRandom() {
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return (static_cast<float>(rngState >> 8) * (1.f / 16777216.f)) * 2.f - 1.f;
}

float Lfo::nextSmoothSample() {
    smoothPhase += rateHz / sampleRate;
    if (smoothPhase >= 1.f) {
        smoothPhase -= 1.f;
        smoothFrom += smoothInterval;
        smoothInterval = nextRandom() - smoothFrom;
    }
    const float t = smoothPhase * smoothPhase * (3.f - 2.f * smoothPhase);
    return (smoothFrom + smoothInterval * t) * level;
}

void Lfo::setDestinationValue(float value) {
    dest = (LfoDest)ydaisy::valueMap(value, 0, (int)LfoDest_Count - 1);
}

const Lfo::LfoDest& Lfo::getDestination() {
    return dest;
}

void Lfo::setWaveform(float value) {
    int index = ydaisy::valueMap(value, 0, static_cast<int>(LfoWave_Count) - 1);
    if (index < 0) {
        index = 0;
    }
    if (index >= LfoWave_Count) {
        index = LfoWave_Count - 1;
    }
    waveform = static_cast<LfoWave>(index);

    static const uint8_t kWaves[] = {
        Oscillator::WAVE_TRI,
        Oscillator::WAVE_SAW,
        Oscillator::WAVE_RAMP,
        Oscillator::WAVE_SQUARE
    };
    if (waveform == LfoWave_Random || waveform == LfoWave_Smooth) {
        osc.SetWaveform(Oscillator::WAVE_SQUARE);
        if (waveform == LfoWave_Smooth) {
            smoothFrom = 0.f;
            smoothPhase = 0.f;
            smoothInterval = nextRandom();
        } else {
            held = nextRandom();
        }
    } else {
        osc.SetWaveform(kWaves[waveform]);
    }
}

const char* Lfo::getWaveformName() const {
    return waveformNames[waveform];
}

void Lfo::retrigger() {
    osc.Reset(0.f);
    if (waveform == LfoWave_Random) {
        held = nextRandom();
    } else if (waveform == LfoWave_Smooth) {
        const float t = smoothPhase * smoothPhase * (3.f - 2.f * smoothPhase);
        smoothFrom += smoothInterval * t;
        smoothPhase = 0.f;
        smoothInterval = nextRandom() - smoothFrom;
    }
}

void Lfo::setAmount(float amount) {
    level = amount * amount;
    osc.SetAmp(level);
}

void Lfo::setRate(float rate) {
    setRateHz(ydaisy::valueMap(rate * rate * rate, 0.02f, 25.f));
}

void Lfo::setRateHz(float hz) {
    rateHz = hz;
    osc.SetFreq(rateHz);
}

void Lfo::process(size_t frameCount) {
    size_t i = frameCount;
    while(i--) {
        const float sample = osc.Process();
        if (waveform == LfoWave_Random) {
            if (osc.IsEOC()) {
                held = nextRandom();
            }
            buffer[i] = held * level;
        } else if (waveform == LfoWave_Smooth) {
            buffer[i] = nextSmoothSample();
        } else {
            buffer[i] = sample;
        }
    }
}

float Lfo::getBuffer(LfoDest target, uint8_t frame, float multiplier) {
    if (target != dest) {
        return 0;
    }
    return buffer[frame] * multiplier;
}
