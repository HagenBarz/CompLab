/*******************************************************************************
 The block below describes the properties of this module, and is read by
 the Projucer to automatically generate project code that uses it.
 For details about the syntax and how to create or use a module, see the
 JUCE Module Format.md file.


 BEGIN_JUCE_MODULE_DECLARATION

  ID:                 complab_shared
  vendor:             Haba the Jut
  version:            1.0.0
  name:               CompLab Shared Core
  description:        Shared DSP, UI, and utility code for the CompLab compressor suite.
  website:            https://hagenbarz.de
  license:            GPLv3
  minimumCppStandard: 17

  dependencies:       juce_core, juce_audio_basics, juce_audio_processors, juce_graphics, juce_gui_basics

 END_JUCE_MODULE_DECLARATION

*******************************************************************************/

#pragma once
#define COMPLAB_SHARED_H_INCLUDED

#include <juce_core/juce_core.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_graphics/juce_graphics.h>
#include <juce_gui_basics/juce_gui_basics.h>

#include "CompLab_Core.h"
#include "Utils/MeterData.h"
#include "Utils/TransportSeekDetector.h"
#include "DSP/SidechainFilter.h"
#include "DSP/DryWetMixer.h"
#include "DSP/OutputSaturation.h"
#include "DSP/Oversampler.h"
#include "Presets/PresetManager.h"
#include "UI/CompLabTheme.h"
#include "UI/CompLabLookAndFeel.h"
#include "UI/AnalogVuMeter.h"
#include "Reaper/ReaperEmbeddedVu.h"
#include "UI/LabeledKnob.h"
#include "UI/SegmentedSwitch.h"
#include "UI/TopBarControls.h"
#include "UI/PresetBar.h"
#include "UI/ScalableEditor.h"
