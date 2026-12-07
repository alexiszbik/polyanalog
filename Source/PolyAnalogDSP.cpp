/*
  ==============================================================================

    PolyAnalogDSP.cpp
    Created: 8 Nov 2023 4:51:13pm
    Author:  Alexis ZBIK

  ==============================================================================
*/

#include "PolyAnalogDSP.h"


#define DECLARE_LFO(_name, _label) \
{LfoType##_name,        _label " Lfo Type"}, \
{LfoDestination##_name, _label " Lfo Destination"}, \
{LfoRate##_name,        _label " Lfo Rate"}, \
{LfoAmount##_name,      _label " Lfo Amount"}

PolyAnalogDSP::PolyAnalogDSP()
: SyncedDSPKernel({
    {PlayMode,      "Play Mode"},
    {Glide,         "Glide"},
    
    {Volume,        "Volume"},
    
    {OscWaveformA,      "OscWaveformA"},
    {OscOctaveA,        "OscOctaveA"},
    
    {OscWaveformB,    "OscWaveformB"},
    {OscTuneB,        "OscTuneB"},
    {OscNoise,        "OscNoise"},
    
    {OscMix,        "OscMix"},
    
    {FilterCutoff,     "FilterCutoff"},
    {FilterRes,        "FilterRes"},
    {FilterEnv,        "FilterEnv"},
    
    {Attack,         "Attack"},
    {Decay,          "Decay"},
    {Sustain,        "Sustain"},
    {HighPass,        "HighPass"},
    
    {LfoTypeA,          "LfoWaveformA"},
    {LfoDestinationA,   "LfoDestinationA"},
    {LfoRateA,          "LfoRateA"},
    {LfoAmountA,        "LfoAmountA"},
    
    {LfoTypeB,          "LfoWaveformB"},
    {LfoDestinationB,   "LfoDestinationB"},
    {LfoRateB,          "LfoRateB"},
    {LfoAmountB,        "LfoAmountB"},
    
    {GlobalOctave,        "GlobalOctave"},
    {Keyboard,            "Keyboard"},
    {Release,             "Release"},
    {AlwaysGlide,         "AlwaysGlide"},
    {LfoRetriggerA,       "LfoRetriggerA"},
    {LfoRetriggerB,       "LfoRetriggerB"},
    {LfoSyncA,            "LfoSyncA"},
    {LfoSyncB,            "LfoSyncB"},
    {Retrigger,           "Retrigger"},
    
}, MIDI_CC_START){
#if defined _SIMULATOR_
    std::cout << getParameterCount() << " parameters" << std::endl;
    
#endif

}

PolyAnalogDSP::~PolyAnalogDSP() {
}

void PolyAnalogDSP::init(int channelCount, double sampleRate) {
    DSPKernel::init(channelCount, sampleRate);

    synth.init(sampleRate);
    
    lfo[0].init(sampleRate);
    lfo[1].init(sampleRate);
    
    hpFilter.Init(sampleRate);
    applyHighPassStep(0);
    
    limiter.Init();
    
    //It could be nice to initialize every parameters at first launch
    setParameterValue(LfoDestinationA, 0.4f);
    setParameterValue(LfoDestinationB, 0.75f);
    setParameterValue(LfoTypeA, 0.f);
    setParameterValue(LfoTypeB, 0.f);

    setParameterValue(GlobalOctave, 0.5);
    setParameterValue(Keyboard, 0.f);
    setParameterValue(HighPass, 0.f);
    setParameterValue(AlwaysGlide, 1.f);
    setParameterValue(LfoRetriggerA, 0.f);
    setParameterValue(LfoRetriggerB, 0.f);
    setParameterValue(LfoSyncA, 0.f);
    setParameterValue(LfoSyncB, 0.f);
    setParameterValue(Retrigger, 1.f);
}

void PolyAnalogDSP::onMidiStart() {
    if (lfoSyncA) {
        lfo[0].retrigger();
    }
    if (lfoSyncB) {
        lfo[1].retrigger();
    }
}

void PolyAnalogDSP::processMIDI(MIDIMessageType messageType, int channel, int dataA, int dataB) {
    //DSPKernel::processMIDI(messageType, channel, dataA, dataB);
    
    switch (messageType) {
        case MIDIMessageType::kNoteOn : {
            if (dataB > 0) {
                if (getValue(LfoRetriggerA) >= 0.5f) {
                    lfo[0].retrigger();
                }
                if (getValue(LfoRetriggerB) >= 0.5f) {
                    lfo[1].retrigger();
                }
            }
            synth.setNote(true, Note(dataA, dataB, timeStamp++));
        }
            break;
        case MIDIMessageType::kNoteOff : {
            synth.setNote(false, Note(dataA, 0, 0));
        }
            break;
        case MIDIMessageType::kControlChange : {
            if (dataA == 1 /* mod wheel */) {
                synth.setModWheel(dataB/127.f);
            } else {
                int parameterIndex = dataA - MIDI_CC_START;
                if (parameterIndex >= 0 && parameterIndex < getParameterCount()) {
                    setParameterValue(parameterIndex, dataB/127.f);
                }
            }
        }
            break;
        case MIDIMessageType::kPitchBend : {
            static const int midPB = 8192;
            float pitchBend;
            if (dataA < midPB) {
                pitchBend = -(1.f-(dataA/(float)midPB))*2.f;
            } else if (dataA > midPB) {
                pitchBend = ((dataA - midPB)/(16383.f - midPB))*2.f;
            } else {
                pitchBend = 0;
            }
            synth.setPitchBend(pitchBend);
        }
            break;
        default:
            break;
    }
}

void PolyAnalogDSP::kill() {
    synth.kill();
}

void PolyAnalogDSP::togglePlayMode() {
    auto playModeParam = getParameter(PlayMode);
    float fValue = playModeParam->getValue();
    int iValue = valueMap(fValue, 0, 2);
    iValue = ((iValue + 1) + 3) % 3;
    setParameterValue(PlayMode, iValue * 0.5f);
}

void PolyAnalogDSP::toggleLfoWaveform(int lfoIndex) {
    const auto parameterEnum = lfoIndex == 0 ? LfoTypeA : LfoTypeB;
    const float fValue = getParameter(parameterEnum)->getValue();
    int step = valueMap(fValue, 0, static_cast<int>(Lfo::LfoWave_Count) - 1);
    step = (step + 1) % static_cast<int>(Lfo::LfoWave_Count);
    setParameterValue(parameterEnum, static_cast<float>(step) / static_cast<float>(Lfo::LfoWave_Count - 1));
}

void PolyAnalogDSP::toggleLfoDestination(int lfoIndex) {
    auto parameterEnum = lfoIndex == 0 ? LfoDestinationA : LfoDestinationB;
    Parameter* parameter = getParameter(parameterEnum);
    
    float fValue = parameter->getValue();
    int iValue = valueMap(fValue, 0, 2);
    iValue = ((iValue + 1) + 3) % 3;
    
    setParameterValue(parameterEnum, iValue * 0.5f);
}

void PolyAnalogDSP::toggleGlobalOctave() {
    auto octaveParam = getParameter(GlobalOctave);
    float fValue = octaveParam->getValue();
    int iValue = valueMap(fValue, -2, 2);
    iValue = iValue + 1;
    if (iValue > 2) iValue = -2;
    if (iValue < -2) iValue = 2;

    setParameterValue(GlobalOctave, (iValue + 2) * 0.25f);
}

void PolyAnalogDSP::toggleKeyboard() {
    constexpr int kSteps = 4;
    auto keyboardParam = getParameter(Keyboard);
    const float fValue = keyboardParam->getValue();
    int step = static_cast<int>(fValue * static_cast<float>(kSteps) + 0.5f);
    step = (step + 1) % (kSteps + 1);
    setParameterValue(Keyboard, static_cast<float>(step) / static_cast<float>(kSteps));
}

namespace {
constexpr int kHighPassStepCount = 5;
constexpr int kHighPassMaxStep = kHighPassStepCount - 1;
constexpr float kHighPassCutoffHz[kHighPassStepCount] = { 20.f, 50.f, 120.f, 400.f, 1000.f };
constexpr const char* kHighPassLabels[kHighPassStepCount] = {
    "20 Hz", "50 Hz", "120 Hz", "400 Hz", "1000 Hz"
};
} // namespace

int PolyAnalogDSP::highPassStepFromValue(float value) const {
    int step = static_cast<int>(value * static_cast<float>(kHighPassMaxStep) + 0.5f);
    if (step < 0) {
        step = 0;
    }
    if (step > kHighPassMaxStep) {
        step = kHighPassMaxStep;
    }
    return step;
}

void PolyAnalogDSP::applyHighPassStep(int step) {
    if (step < 0) {
        step = 0;
    }
    if (step > kHighPassMaxStep) {
        step = kHighPassMaxStep;
    }
    hpFilter.SetHighpass(kHighPassCutoffHz[step]);
}

void PolyAnalogDSP::toggleHighPass() {
    auto hpParam = getParameter(HighPass);
    const float fValue = hpParam->getValue();
    int step = highPassStepFromValue(fValue);
    step = (step + 1) % kHighPassStepCount;
    setParameterValue(HighPass, static_cast<float>(step) / static_cast<float>(kHighPassMaxStep));
}

const char* PolyAnalogDSP::getHighPassName() {
  const float fValue = getParameter(HighPass)->getValue();
  return kHighPassLabels[highPassStepFromValue(fValue)];
}

void PolyAnalogDSP::toggleAlwaysGlide() {
    const float fValue = getParameter(AlwaysGlide)->getValue();
    setParameterValue(AlwaysGlide, fValue < 0.5f ? 1.f : 0.f);
}

const char* PolyAnalogDSP::getAlwaysGlideName() {
    return getParameter(AlwaysGlide)->getValue() < 0.5f ? "Off" : "On";
}

void PolyAnalogDSP::toggleLfoRetrigger(int lfoIndex) {
    const auto parameterEnum = lfoIndex == 0 ? LfoRetriggerA : LfoRetriggerB;
    const float fValue = getParameter(parameterEnum)->getValue();
    setParameterValue(parameterEnum, fValue < 0.5f ? 1.f : 0.f);
}

const char* PolyAnalogDSP::getLfoRetriggerName(int lfoIdx) {
    const auto parameterEnum = lfoIdx == 0 ? LfoRetriggerA : LfoRetriggerB;
    return getParameter(parameterEnum)->getValue() < 0.5f ? "Off" : "On";
}

void PolyAnalogDSP::toggleLfoSync(int lfoIndex) {
    const auto parameterEnum = lfoIndex == 0 ? LfoSyncA : LfoSyncB;
    const float fValue = getParameter(parameterEnum)->getValue();
    setParameterValue(parameterEnum, fValue < 0.5f ? 1.f : 0.f);
}

const char* PolyAnalogDSP::getLfoSyncName(int lfoIdx) {
    const auto parameterEnum = lfoIdx == 0 ? LfoSyncA : LfoSyncB;
    return getParameter(parameterEnum)->getValue() < 0.5f ? "Off" : "On";
}

void PolyAnalogDSP::toggleRetrigger() {
    const float fValue = getParameter(Retrigger)->getValue();
    setParameterValue(Retrigger, fValue < 0.5f ? 1.f : 0.f);
}

const char* PolyAnalogDSP::getRetriggerName() {
    return getParameter(Retrigger)->getValue() < 0.5f ? "Off" : "On";
}

void PolyAnalogDSP::updateParameter(int index, float value) {
    auto param = static_cast<Parameters>(index);
    switch (param) {
        case PlayMode :
            synth.setPolyMode(static_cast<PolySynth::EPolyMode>(valueMap(value, 0, 2)));
            break;
        case OscWaveformA :
            synth.setWaveform(0, value);
            break;
        case OscOctaveA :
            synth.setOctave(valueMap(value, -2, 2));
            break;
        case OscWaveformB :
            synth.setWaveform(1, value);
            break;
        case OscTuneB :
            synth.setOscBTune(valueMap(value, 0, SynthVoice::btuneCount - 1));
            break;
        case OscNoise :
            synth.setNoiseMix(value);
            break;
        case OscMix :
            synth.setOscMix(value);
            break;
        case FilterCutoff :
            synth.setFilterMidiFreq((value * 120.f) + 15.f);
            break;
        case HighPass:
            applyHighPassStep(highPassStepFromValue(value));
            break;
        case FilterRes:
            synth.setFilterRes(value);
            break;
        case FilterEnv :
            synth.setFilterEnv(value);
            break;
        case LfoTypeA:
            lfo[0].setWaveform(value);
            break;
        case LfoDestinationA:
            lfo[0].setDestinationValue(value);
            break;
        case LfoTypeB:
            lfo[1].setWaveform(value);
            break;
        case LfoDestinationB:
            lfo[1].setDestinationValue(value);
            break;
        case LfoRateA: {
            const int syncIdx = valueMapIndex(value, 0, static_cast<int>(syncLfoRatioList.size()) - 1);
            lfoSyncRatioA = syncLfoRatioList[static_cast<size_t>(syncIdx)];
            break;
        }
        case LfoRateB: {
            const int syncIdx = valueMapIndex(value, 0, static_cast<int>(syncLfoRatioList.size()) - 1);
            lfoSyncRatioB = syncLfoRatioList[static_cast<size_t>(syncIdx)];
            break;
        }
        case LfoSyncA:
            lfoSyncA = value >= 0.5f;
            break;
        case LfoSyncB:
            lfoSyncB = value >= 0.5f;
            break;
        case GlobalOctave:
            synth.setGlobalOctave(valueMap(value, -2, 2));
            break;
        case Keyboard:
            synth.setFilterKeyboard(value);
            break;
        case AlwaysGlide:
            synth.setAlwaysGlide(value >= 0.5f);
            break;
        case Retrigger:
            synth.setEnvRetrigger(value >= 0.5f);
            break;

        default:
            break;
    }
}

const char* PolyAnalogDSP::getLfoWaveformName(int lfoIdx) {
    return lfo[lfoIdx].getWaveformName();
}

const char* PolyAnalogDSP::getLfoDestName(int lfoIdx) {
    auto dest = lfo[lfoIdx].getDestination();
    return lfo[lfoIdx].destinationNames[dest];
}

const char* PolyAnalogDSP::getPlayModeName() {
    return synth.getPolyModeName();
}

int PolyAnalogDSP::getGlobalOctave() {
    auto octaveParam = getParameter(GlobalOctave);
    float fValue = octaveParam->getValue();
    int iValue = valueMap(fValue, -2, 2);
    return iValue;
}

int PolyAnalogDSP::getKeyboardPercent() {
    auto keyboardParam = getParameter(Keyboard);
    const float fValue = keyboardParam->getValue();
    return static_cast<int>(fValue * 100.f + 0.5f);
}

float PolyAnalogDSP::syncedLfoRateHz(double tempo, double periodBars) const {
    if (periodBars <= 0.0 || tempo <= 0.0) {
        return 0.02f;
    }
    return static_cast<float>(tempo / (periodBars * 240.0));
}

float PolyAnalogDSP::getLfoBuffer(int lfoIdx, Lfo::LfoDest target, uint8_t frame, float multiplier) {
    return lfo[lfoIdx].getBuffer(target, frame, multiplier);
}

void PolyAnalogDSP::process(float** buf, int frameCount) {
    DSPKernel::process(buf, frameCount);
    //TODO : move everything to updateParameter function
    synth.setGlide(getValue(Glide));

    const double tempo = getTempo();
    if (lfoSyncA) {
        lfo[0].setRateHz(syncedLfoRateHz(tempo, lfoSyncRatioA));
    } else {
        lfo[0].setRate(getValue(LfoRateA));
    }
    lfo[0].setAmount(getValue(LfoAmountA));
    lfo[0].process(frameCount);

    if (lfoSyncB) {
        lfo[1].setRateHz(syncedLfoRateHz(tempo, lfoSyncRatioB));
    } else {
        lfo[1].setRate(getValue(LfoRateB));
    }
    lfo[1].setAmount(getValue(LfoAmountB));
    lfo[1].process(frameCount);
    
    float decay = valueMapPow3(getValue(Decay), 0.01f, 8.f);
    float release = valueMapPow3(getValue(Release), 0.005f, 8.f);
    
    synth.setADSR(valueMapPow3(getValue(Attack), 0.002f, 16.f),
                  decay,
                  valueMap(getValue(Sustain), 0.f, 1.f),
                  release);
    
    synth.prepare();
    
    for (int i = 0; i < frameCount; i++) {
        //updateParameters(); // useless only for smoothed parameters
        
        float volume = getValue(Volume); 

        synth.setPitchLfo(getLfoBuffer(0, Lfo::LfoDest_Pitch, i) + getLfoBuffer(1, Lfo::LfoDest_Pitch, i));
        synth.setFilterLfo(getLfoBuffer(0, Lfo::LfoDest_FilterCutoff, i) + getLfoBuffer(1, Lfo::LfoDest_FilterCutoff, i));
        
        float out = synth.process() * volume;
        
        out = hpFilter.Process(out);
       
        buf[0][i] = out;//SoftClip(out * 0.25);
        
        for (int channel = 1; channel < channelCount; channel++) {
            buf[channel][i] = buf[0][i];
        }
    }
    
    limiter.ProcessBlock(buf[0], frameCount, 1);
}
