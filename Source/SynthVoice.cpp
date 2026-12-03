/*
  ==============================================================================

    SynthVoice.cpp
    Created: 10 Jan 2024 2:48:00pm
    Author:  Alexis ZBIK

  ==============================================================================
*/

#include "SynthVoice.h"


const float SynthVoice::btune[] = {-24, -17, -12, -5, 0, 0.08, 0.2, 7, 12, 19, 24};

void SynthVoice::init(double sampleRate) {

    this->sampleRate = sampleRate;
    noteTimeStamp = 0;
    
    pitch.setImmediate(60);

    adsr.Init(sampleRate);
    uint8_t k = oscCount;
    while(k--) {
        oscs[k].init(sampleRate);
    }
    voiceFilter.init(sampleRate);
}

void SynthVoice::setGlobalOctave(int octaveOffset) {
    oscs[0].setGlobalOctave(octaveOffset);
    oscs[1].setGlobalOctave(octaveOffset);
}

void SynthVoice::setAlwaysGlide(bool enabled) {
    alwaysGlide = enabled;
}

void SynthVoice::setEnvRetrigger(bool retrigger) {
    envRetrigger = retrigger;
}

void SynthVoice::setPitch(int pitch, bool usePortamento) {
    if (usePortamento) {
        this->pitch.setValue((float)pitch);
    } else {
        this->pitch.setImmediate((float)pitch);
    }
}

void SynthVoice::setGate(bool gate) {
    this->gate = gate;
}

void SynthVoice::setNoteOn(Note note) {
    if (adsr.IsRunning() == false) { //In order to avoid clicks we should verify any output operators
        uint8_t k = oscCount;
        while(k--) {
            oscs[k].reset();
        }
    }
    
    const bool notesOverlap = gate;
    setPitch(note.pitch, alwaysGlide || notesOverlap);
    if (!notesOverlap || envRetrigger) {
        adsr.Retrigger(false);
    }
    setGate(true);
    noteTimeStamp = note.timeStamp;
}

void SynthVoice::setNoteOff() {
    setGate(false);
}

void SynthVoice::kill() {
    setGate(false);
    adsr.Kill();
}

void SynthVoice::setGlide(float glide) {
    this->glideFrameLength = (glide*glide)*sampleRate;
}

void SynthVoice::setADSR(float attack, float decay, float sustain, float release) {
   adsr.SetAttackTime(attack);
   adsr.SetDecayTime(decay);
   adsr.SetSustainLevel(sustain);
   adsr.SetReleaseTime(release);
}

void SynthVoice::setWaveform(uint8_t oscIndex, float value) {
    oscs[oscIndex].setWaveform(value);
}

void SynthVoice::setOctave(int8_t octave) {
    this->octave = octave;
}

void SynthVoice::setOscBTune(uint8_t tuneIndex) {
    this->tune = btune[tuneIndex];
}

void SynthVoice::setOscBPW(float pw) {
    this->pw = pw;
}

void SynthVoice::setOscMix(float mix) {
    this->mix = (1.f - (mix * mix));
}

void SynthVoice::setNoiseMix(float mix) {
    this->noiseMix = mix;
}

void SynthVoice::setFilterMidiFreq(float freq) {
    voiceFilter.setCutoffMidi(freq);
}

void SynthVoice::setFilterRes(float res) {
    voiceFilter.setResonance(res);
}

void SynthVoice::setFilterEnv(float env) {
    voiceFilter.setEnvelopeAmount(env);
}

void SynthVoice::setFilterKeyboard(float amount) {
    voiceFilter.setKeyboardAmount(amount);
}

void SynthVoice::prepare() {
}

float SynthVoice::process(float whiteNoiseIn, float filterMod) {
    
    pitch.dezipperCheck(glideFrameLength);
    
    float mainPitch = pitch.getAndStep() + pitchMod;
    
    float envOut = adsr.Process(gate);
    
    oscs[0].setPitch(mainPitch + octave*12.f);
    oscs[1].setPitch(mainPitch + tune);

    float oscMix = ydaisy::sqrtDryWet(oscs[0].process(), oscs[1].process(), mix);
    float outMix = ydaisy::sqrtDryWet(whiteNoiseIn, oscMix, noiseMix);
    
    float filtered = voiceFilter.process(outMix, filterMod, envOut, mainPitch);
    float outVoice = filtered * envOut * envOut;

    return outVoice;
}
