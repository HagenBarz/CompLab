/*
  ==============================================================================

    CompLab Analyzer
    PluginProcessor.cpp

  ==============================================================================
*/

#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
CompLabAnalyzerAudioProcessor::CompLabAnalyzerAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor (BusesProperties()
                     #if ! JucePlugin_IsMidiEffect
                      #if ! JucePlugin_IsSynth
                       .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       ),
       apvts (*this, nullptr, "CompLabAnalyzerState", createParameterLayout())
#else
     : apvts (*this, nullptr, "CompLabAnalyzerState", createParameterLayout())
#endif
{
    roleParam    = apvts.getRawParameterValue (ParamIDs::role);
    muteOutParam = apvts.getRawParameterValue (ParamIDs::muteOut);
}

CompLabAnalyzerAudioProcessor::~CompLabAnalyzerAudioProcessor()
{
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout CompLabAnalyzerAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { ParamIDs::role, 1 },
        "Role",
        juce::StringArray { "GEN", "SLOT A", "SLOT B" },
        0));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::muteOut, 1 },
        "Mute Analyzer Output",
        true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::alignGain, 1 },
        "Align Static Gain",
        true));

    params.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { ParamIDs::showPhase, 1 },
        "Show Phase",
        true));

    return { params.begin(), params.end() };
}

complab::analyzer::InstanceRole CompLabAnalyzerAudioProcessor::getCurrentRole() const noexcept
{
    const int idx = juce::jlimit (0, 2, static_cast<int> (std::lround (roleParam->load (std::memory_order_relaxed))));
    return static_cast<complab::analyzer::InstanceRole> (idx);
}

//==============================================================================
const juce::String CompLabAnalyzerAudioProcessor::getName() const { return JucePlugin_Name; }

bool CompLabAnalyzerAudioProcessor::acceptsMidi() const
{
   #if JucePlugin_WantsMidiInput
    return true;
   #else
    return false;
   #endif
}

bool CompLabAnalyzerAudioProcessor::producesMidi() const
{
   #if JucePlugin_ProducesMidiOutput
    return true;
   #else
    return false;
   #endif
}

bool CompLabAnalyzerAudioProcessor::isMidiEffect() const
{
   #if JucePlugin_IsMidiEffect
    return true;
   #else
    return false;
   #endif
}

double CompLabAnalyzerAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int CompLabAnalyzerAudioProcessor::getNumPrograms() { return 1; }
int CompLabAnalyzerAudioProcessor::getCurrentProgram() { return 0; }
void CompLabAnalyzerAudioProcessor::setCurrentProgram (int) {}
const juce::String CompLabAnalyzerAudioProcessor::getProgramName (int) { return "Default"; }
void CompLabAnalyzerAudioProcessor::changeProgramName (int, const juce::String&) {}

//==============================================================================
void CompLabAnalyzerAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    const double sr = (sampleRate > 0.0) ? sampleRate : 48000.0;
    generator.prepare (sr);
    analyzer.prepare  (sr);
    setLatencySamples (0);
}

void CompLabAnalyzerAudioProcessor::releaseResources()
{
    generator.reset();
    analyzer.reset();
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool CompLabAnalyzerAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
  #if JucePlugin_IsMidiEffect
    juce::ignoreUnused (layouts);
    return true;
  #else
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();

    if (mainOut != juce::AudioChannelSet::mono()
     && mainOut != juce::AudioChannelSet::stereo())
        return false;

   #if ! JucePlugin_IsSynth
    if (mainOut != mainIn)
        return false;
   #endif

    return true;
  #endif
}
#endif

void CompLabAnalyzerAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused (midiMessages);
    juce::ScopedNoDenormals noDenormals;

    auto mainBuf = getBusBuffer (buffer, true, 0);
    auto outBuf  = getBusBuffer (buffer, false, 0);

    for (int i = mainBuf.getNumChannels(); i < outBuf.getNumChannels(); ++i)
        outBuf.clear (i, 0, outBuf.getNumSamples());

    const auto role = getCurrentRole();
    auto& bus = *sharedBus;

    if (role == complab::analyzer::InstanceRole::Generator)
    {
        generator.process (mainBuf, bus);
    }
    else
    {
        const int slotIdx = (role == complab::analyzer::InstanceRole::SlotB) ? 1 : 0;
        analyzer.process (mainBuf, slotIdx, bus);

        if (muteOutParam->load (std::memory_order_relaxed) >= 0.5f)
            outBuf.clear();
    }
}

//==============================================================================
bool CompLabAnalyzerAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* CompLabAnalyzerAudioProcessor::createEditor()
{
    return new CompLabAnalyzerAudioProcessorEditor (*this);
}

//==============================================================================
void CompLabAnalyzerAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("editorWidth", lastEditorWidth.load (std::memory_order_relaxed), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void CompLabAnalyzerAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
    {
        if (xmlState->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xmlState);
            if (tree.hasProperty ("editorWidth"))
            {
                const int savedW = static_cast<int> (tree.getProperty ("editorWidth"));
                if (savedW >= 400 && savedW <= 2400)
                    lastEditorWidth.store (savedW, std::memory_order_relaxed);
            }
            apvts.replaceState (tree);
        }
    }
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new CompLabAnalyzerAudioProcessor();
}
