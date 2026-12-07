# Project Name
TARGET = PolyFM

# Sources
CPP_SOURCES = \
PolyAnalog.cpp \
Source/PolyAnalogCore.cpp \
Source/PolyAnalogDSP.cpp \
Source/PolySynth.cpp \
Source/SynthVoice.cpp \
Source/VoiceFilter.cpp \
Source/SynthOsc.cpp \
Source/Lfo.cpp \
DaisyYMNK/Base/DaisyBase.cpp \
DaisyYMNK/Base/HID.cpp \
DaisyYMNK/Display/DisplayManager.cpp \
DaisyYMNK/DSP/SmoothValue.cpp \
DaisyYMNK/DSP/Env/SynthEnv.cpp \
DaisyYMNK/DSP/ModuleCore.cpp \
DaisyYMNK/DSP/SyncedModuleCore.cpp \
DaisyYMNK/DSP/Parameter.cpp \
DaisyYMNK/DSP/DSPKernel.cpp \
DaisyYMNK/DSP/SyncedDSPKernel.cpp \
DaisyYMNK/DSP/MuteController.cpp \
DaisyYMNK/Mux/Mux16.cpp

# Library Locations
LIBDAISY_DIR = libDaisy
DAISYSP_DIR = DaisySP

# Core location, and generic makefile.
SYSTEM_FILES_DIR = $(LIBDAISY_DIR)/core

C_INCLUDES += \
-I. \
-ISource \
-IDaisyYMNK \
-IDaisyYMNK/Common \
-IDaisyYMNK/Base \
-IDaisyYMNK/Display \
-IDaisyYMNK/DSP \
-IDaisyYMNK/Mux

include $(SYSTEM_FILES_DIR)/Makefile

