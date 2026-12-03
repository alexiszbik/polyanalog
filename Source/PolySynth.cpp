/*
  ==============================================================================

    PolySynth.cpp
    Created: 10 Jan 2024 3:37:02pm
    Author:  Alexis ZBIK

  ==============================================================================
*/

#include "PolySynth.h"

PolySynth::PolySynth() {
    for (size_t i = 0; i < VOICE_COUNT; i++) {
        voices.push_back(new SynthVoice());
    }
}

PolySynth::~PolySynth() {
    for (auto v : voices)
    {
        delete v;
    }
    voices.clear();
}

void PolySynth::init(double sampleRate)  {
    for (auto v : voices)
    {
        v->init(sampleRate);
    }
    modulation.Init(sampleRate);
    modulation.SetFreq(8);
    whiteNoise.Init();
    whiteNoise.SetAmp(0.707f);
}

void PolySynth::setNote(bool isNoteOn, Note note) {
    
    int voiceCount = 1;
    switch (polyMode) {
        case Mono:
            voiceCount = 1;
            break;
        case Unison:
            voiceCount = UNISON_VOICE_COUNT;
            break;
        case Poly:
            voiceCount = VOICE_COUNT;
            break;
            
        default:
            break;
    }

    if (isNoteOn) {
        
        noteState.push_back(note);
        
        if (polyMode != Poly) {
            for (int i = 0; i < voiceCount; i++)
            {
                voices.at(i)->setNoteOn(note);
            }
        } else { // Polyphonic part
            int order[VOICE_COUNT];
            for (int k = 0; k < voiceCount; k++) {
                order[k] = k;
            }
            std::sort(order, order + voiceCount, [&](int a, int b) {
                unsigned long ta = voices.at(a)->noteTimeStamp;
                unsigned long tb = voices.at(b)->noteTimeStamp;
                if (ta != tb) {
                    return ta < tb;
                }
                return a < b;
            });

            for (int j = 0; j < voiceCount; j++) {
                int i = order[j];
                if (!voices.at(i)->isPlaying()) {
                    voices.at(i)->setNoteOn(note);
                    return;
                }
            }
            for (int j = 0; j < voiceCount; j++) {
                int i = order[j];
                if (!voices.at(i)->isPressed()) {
                    voices.at(i)->setNoteOn(note);
                    return;
                }
            }
            voices.at(order[0])->setNoteOn(note);
        }
    } else {
        auto nIt = noteState.begin();
        
        while (nIt != noteState.end()) {
            if (nIt->pitch == note.pitch) {
                nIt = noteState.erase(nIt);
            } else {
                nIt++;
            }
        }
        
        bool sendNoteOff = true;
        
        if (polyMode != Poly) {
            if (noteState.size()) {
                for (int i = 0; i < voiceCount; i++)
                {
                    if (voices.at(i)->currentPitch() != noteState.back().pitch) {
                        voices.at(i)->setNoteOn(noteState.back());
                    }
                    sendNoteOff = false;
                }
            }
        }
        
        if (sendNoteOff) {
            for (int i = 0; i < voiceCount; i++)
            {
                if (voices.at(i)->currentPitch() == note.pitch && voices.at(i)->isPlaying()) {
                    voices.at(i)->setNoteOff();
                }
            }
        }
    }
}

void PolySynth::setGlobalOctave(int octave) {
    for (int i = 0; i < VOICE_COUNT; i++)
    {
        voices[i]->setGlobalOctave(octave);
    }
}

void PolySynth::setPitchBend(float bend) {
    this->bend.setValue(bend);
}

void PolySynth::setModWheel(float value) {
    this->vibratoAmount.setValue(value);
}

void PolySynth::setPitchLfo(float tune) {
    this->pitchLfoMod = tune * 24.f;
}

void PolySynth::setFilterLfo(float f) {
    this->filterLfoMod = f * 50.f;
}

void PolySynth::setPolyMode(EPolyMode newPolyMode) {
    if (newPolyMode != polyMode) {
        polyMode = newPolyMode;
        for (int i = 0; i < VOICE_COUNT; i++)
        {
            voices[i]->setNoteOff();
            voices[i]->kill();
        }
    }
}

void PolySynth::kill() {
    for (int i = 0; i < VOICE_COUNT; i++)
    {
        voices[i]->setNoteOff();
        voices[i]->kill();
    }
}

const char* PolySynth::getPolyModeName() {
    switch (polyMode) {
        case Mono:
            return "Mono";
            
        case Unison:
            return "Unison";
            
        case Poly:
            return "Poly";
            
        default:
            return ""; //Shouldn't happen
    }
}

void PolySynth::setGlide(float glide) {
    for (auto v : voices)
    {
        v->setGlide(glide);
    }
}

void PolySynth::setAlwaysGlide(bool alwaysGlide) {
    for (auto v : voices) {
        v->setAlwaysGlide(alwaysGlide);
    }
}

void PolySynth::setEnvRetrigger(bool retrigger) {
    for (auto v : voices) {
        v->setEnvRetrigger(retrigger);
    }
}

void PolySynth::setWaveform(uint8_t oscIndex, float value) {
    for (auto v : voices)
    {
        v->setWaveform(oscIndex, value);
    }
}

void PolySynth::setOctave(int8_t octave) {
    for (auto v : voices)
    {
        v->setOctave(octave);
    }
}

void PolySynth::setOscBTune(uint8_t tuneIndex) {
    for (auto v : voices)
    {
        v->setOscBTune(tuneIndex);
    }
}

void PolySynth::setOscMix(float mix) {
    for (auto v : voices)
    {
        v->setOscMix(mix);
    }
}

void PolySynth::setNoiseMix(float mix) {
    for (auto v : voices)
    {
        v->setNoiseMix(mix);
    }
}

void PolySynth::setADSR(float attack, float decay, float sustain, float release) {
    for (auto v : voices)
    {
        v->setADSR(attack, decay, sustain, release);
    }
}

void PolySynth::setFilterMidiFreq(float freq) {
    for (auto v : voices)
    {
        v->setFilterMidiFreq(freq);
    }
}
void PolySynth::setFilterRes(float res) {
    for (auto v : voices)
    {
        v->setFilterRes(res);
    }
}
void PolySynth::setFilterEnv(float env) {
    for (auto v : voices)
    {
        v->setFilterEnv(env);
    }
}

void PolySynth::setFilterKeyboard(float amount) {
    for (auto v : voices) {
        v->setFilterKeyboard(amount);
    }
}

void PolySynth::prepare() {
    for (auto v : voices)
    {
        v->prepare();
    }
}

float PolySynth::process() {
    float pitchMod = 0;
    
    float result = 0;
    float idx = 0;
    
    bend.dezipperCheck(smoothGlobal);
    vibratoAmount.dezipperCheck(smoothGlobal);
    pitchMod = pitchLfoMod + bend.getAndStep() + modulation.Process() * vibratoAmount.getAndStep();

    for (auto v : voices)
    {
        v->pitchMod = pitchMod;
        
        if (polyMode == Unison) {
            float unisonMod = -0.015625 + (idx*(0.03125/(UNISON_VOICE_COUNT-1)));
            v->pitchMod += unisonMod;
        }
        result += v->process(whiteNoise.Process(), filterLfoMod);
        idx++;
    }
    if (polyMode != Mono) {
        result *= 0.707;
    }

    //result = result * 0.65; //SoftClip(result * 0.501);
    result = result * 0.65;
    
    return result;
}
