#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace libella;

LibellaProcessor::LibellaProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LIBELLA", createLayout())
{
    for (int i = 0; i < NUM_PARAMS; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue (kParams[i].id);
    for (auto& m : ccMap) m.store (-1);

    setCurrentProgram (0); // start on "Libella"
}

void LibellaProcessor::clearLearn (int paramIndex)
{
    for (auto& m : ccMap)
        if (m.load() == paramIndex) m.store (-1);
}

int LibellaProcessor::ccForParam (int paramIndex) const
{
    for (int cc = 0; cc < 128; ++cc)
        if (ccMap[(size_t) cc].load() == paramIndex) return cc;
    return -1;
}

void LibellaProcessor::setCurrentProgram (int index)
{
    const auto& presets = factoryPresets();
    if (index < 0 || index >= (int) presets.size()) return;
    currentProgram = index;
    userPresetName.clear();
    const SynthParams p = presets[(size_t) index].toParams();
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! isGlobalParam (i))                       // tuning, MIDI and pedal settings stay as they are
            if (auto* param = apvts.getParameter (kParams[i].id))
                param->setValueNotifyingHost (param->convertTo0to1 (p[i]));
    ++presetChangeCount;
}

//==============================================================================
juce::File LibellaProcessor::userPresetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory)
               .getChildFile ("fiftyONE3").getChildFile ("Libella").getChildFile ("Presets");
}

juce::Array<juce::File> LibellaProcessor::userPresetFiles() const
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.libella");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    return files;
}

bool LibellaProcessor::saveUserPreset (const juce::String& name)
{
    const auto clean = name.trim();
    if (clean.isEmpty()) return false;
    auto folder = userPresetFolder();
    if (! folder.createDirectory()) return false;

    juce::XmlElement root ("LibellaPreset");
    root.setAttribute ("name", clean);
    root.setAttribute ("version", JucePlugin_VersionString);
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        if (isGlobalParam (i)) continue;
        auto* e = root.createNewChildElement ("PARAM");
        e->setAttribute ("id", kParams[i].id);
        e->setAttribute ("value", (double) raw[(size_t) i]->load());
    }
    const auto file = folder.getChildFile (juce::File::createLegalFileName (clean) + ".libella");
    if (! root.writeTo (file)) return false;
    userPresetName = clean;
    ++presetChangeCount;
    return true;
}

bool LibellaProcessor::loadUserPreset (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("LibellaPreset")) return false;

    SynthParams p; // defaults for anything an older preset file does not contain
    for (auto* e : xml->getChildWithTagNameIterator ("PARAM"))
    {
        const auto id = e->getStringAttribute ("id");
        for (int i = 0; i < NUM_PARAMS; ++i)
            if (id == kParams[i].id) p[i] = (float) e->getDoubleAttribute ("value", kParams[i].def);
    }
    for (int i = 0; i < NUM_PARAMS; ++i)
        if (! isGlobalParam (i))
            if (auto* param = apvts.getParameter (kParams[i].id))
                param->setValueNotifyingHost (param->convertTo0to1 (p[i]));
    userPresetName = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());
    ++presetChangeCount;
    return true;
}

juce::String LibellaProcessor::presetDisplayName() const
{
    if (userPresetName.isNotEmpty()) return "USER  " + userPresetName;
    const auto& presets = factoryPresets();
    const int i = juce::jlimit (0, (int) presets.size() - 1, currentProgram);
    return juce::String (i + 1).paddedLeft ('0', 3) + "  " + presets[(size_t) i].name;
}

const juce::String LibellaProcessor::getProgramName (int index)
{
    const auto& presets = factoryPresets();
    return (index >= 0 && index < (int) presets.size()) ? juce::String (presets[(size_t) index].name) : juce::String();
}

juce::AudioProcessorValueTreeState::ParameterLayout LibellaProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < NUM_PARAMS; ++i)
    {
        const auto& d = kParams[i];
        const juce::ParameterID pid { d.id, 1 };
        switch (d.type)
        {
            case PType::Float:
                layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, juce::NormalisableRange<float> (d.min, d.max, 0.0f), d.def));
                break;
            case PType::Int:
                layout.add (std::make_unique<juce::AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def));
                break;
            case PType::Bool:
                layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
                break;
            case PType::Choice:
                layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name, juce::StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
                break;
        }
    }
    return layout;
}

bool LibellaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LibellaProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    for (int i = 0; i < NUM_PARAMS; ++i) params[i] = raw[(size_t) i]->load();
    engine.setParams (params);
    engine.prepare (sr, samplesPerBlock);
    fx.prepare (sr);
    setLatencySamples (0); // zero-latency engine and effects
}

void LibellaProcessor::handleMidi (const juce::MidiMessage& m, int64_t absSample)
{
    if (m.isNoteOn())                 engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())           engine.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())        engine.pitchBend ((float) (m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isAllNotesOff())       engine.allNotesOff();
    else if (m.isAllSoundOff())       engine.allSoundOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        const int learning = learnParam.load();
        if (learning >= 0 && cc != 64)
        {
            clearLearn (learning);              // one CC per parameter
            ccMap[(size_t) cc].store (learning);
            learnParam.store (-1);
        }
        const int mapped = ccMap[(size_t) cc].load();
        if (mapped >= 0)
        {
            if (auto* p = apvts.getParameter (kParams[mapped].id))
                p->setValueNotifyingHost ((float) m.getControllerValue() / 127.0f);
        }
        else if (cc == 1)  engine.modWheel ((float) m.getControllerValue() / 127.0f);
        else if (cc == 64) engine.sustainPedal (m.getControllerValue() >= 64);
    }
    else if (m.isMidiClock())
    {
        if (lastClockSample >= 0.0)
        {
            const double period = (double) absSample - lastClockSample;
            if (period > 0.0)
                clockPeriodAvg = clockPeriodAvg <= 0.0 ? period : clockPeriodAvg * 0.9 + period * 0.1;
            if (clockPeriodAvg > 0.0)
                currentBpm.store (60.0 * sampleRate / (clockPeriodAvg * 24.0));
        }
        lastClockSample = (double) absSample;
    }
    else if (m.isMidiStart() || m.isMidiContinue()) midiClockRunning = true;
    else if (m.isMidiStop()) { midiClockRunning = false; lastClockSample = -1.0; clockPeriodAvg = 0.0; }
}

void LibellaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // host tempo (DAW sync); in standalone the MIDI clock drives currentBpm
    bool hostTempo = false, hostTransport = false, hostPlaying = false;
    double hostPpq = 0.0;
    if (wrapperType != juce::AudioProcessor::wrapperType_Standalone)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto bpm = pos->getBpm())
                {
                    currentBpm.store (*bpm);
                    hostTempo = true;
                }
                if (auto ppq = pos->getPpqPosition())
                {
                    hostPpq = *ppq;
                    hostTransport = true;
                    hostPlaying = pos->getIsPlaying();
                }
            }
    tempoSource.store (hostTempo ? 1 : (clockPeriodAvg > 0.0 ? 2 : 0));
    if (! hostTempo && clockPeriodAvg <= 0.0) currentBpm.store ((double) raw[(size_t) TEMPO]->load());

    for (int i = 0; i < NUM_PARAMS; ++i) params[i] = raw[(size_t) i]->load();
    engine.setParams (params);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;

    // sample-accurate: render up to each MIDI event, then apply it
    int done = 0;
    for (const auto meta : midi)
    {
        const int pos = juce::jlimit (0, n, meta.samplePosition);
        if (pos > done)
        {
            engine.render (L + done, R + done, pos - done);
            done = pos;
        }
        handleMidi (meta.getMessage(), sampleCounter + pos);
    }
    if (done < n) engine.render (L + done, R + done, n - done);

    fx.process (L, R, n, params, currentBpm.load());

    if (R == L && buffer.getNumChannels() > 1) buffer.copyFrom (1, 0, buffer, 0, 0, n);

    // ---- MIDI out: thru (optional) + our own clock (optional)
    const bool thru = params.on (MIDI_THRU);
    const bool clockOn = params.on (CLOCK_OUT);
    juce::MidiBuffer out;
    if (thru)
        for (const auto meta : midi)
        {
            const auto m = meta.getMessage();
            const bool realtimeClock = m.isMidiClock() || m.isMidiStart() || m.isMidiStop() || m.isMidiContinue();
            if (! (clockOn && realtimeClock)) out.addEvent (m, meta.samplePosition); // our clock replaces an incoming one
        }

    if (hostTransport)
    {
        if (clockOn)
        {
            if (hostPlaying && ! hostWasPlaying)
                out.addEvent (hostPpq < 0.01 ? juce::MidiMessage::midiStart() : juce::MidiMessage::midiContinue(), 0);
            if (hostPlaying)
                MidiClockGen::hostTicks (hostPpq, currentBpm.load(), sampleRate, n,
                                         [&out] (int s) { out.addEvent (juce::MidiMessage::midiClock(), s); });
            if (! hostPlaying && hostWasPlaying)
                out.addEvent (juce::MidiMessage::midiStop(), 0);
        }
        hostWasPlaying = hostPlaying;
    }
    else
    {
        // standalone or a host without a transport: free-running clock at the current tempo
        if (clockOn && ! clockWasOn) { freeClock.reset(); out.addEvent (juce::MidiMessage::midiStart(), 0); }
        if (clockOn)
            freeClock.freeTicks (currentBpm.load(), sampleRate, n,
                                 [&out] (int s) { out.addEvent (juce::MidiMessage::midiClock(), s); });
        if (! clockOn && clockWasOn) out.addEvent (juce::MidiMessage::midiStop(), 0);
    }
    clockWasOn = clockOn;
    midi.swapWith (out);

    sampleCounter += n;
}

juce::AudioProcessorEditor* LibellaProcessor::createEditor()
{
    return new LibellaEditor (*this);
}

void LibellaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.removeChild (state.getChildWithName ("MIDILEARN"), nullptr);
    juce::ValueTree learn ("MIDILEARN");
    for (int cc = 0; cc < 128; ++cc)
        if (const int idx = ccMap[(size_t) cc].load(); idx >= 0)
            learn.setProperty ("cc" + juce::String (cc), kParams[idx].id, nullptr);
    state.appendChild (learn, nullptr);
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("userPreset", userPresetName, nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LibellaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            for (auto& m : ccMap) m.store (-1);
            const auto learn = tree.getChildWithName ("MIDILEARN");
            for (int i = 0; i < learn.getNumProperties(); ++i)
            {
                const auto key = learn.getPropertyName (i).toString();
                const int cc = key.substring (2).getIntValue();
                const auto id = learn.getProperty (key).toString();
                for (int p = 0; p < NUM_PARAMS; ++p)
                    if (id == kParams[p].id && cc >= 0 && cc < 128) ccMap[(size_t) cc].store (p);
            }
            currentProgram = (int) tree.getProperty ("program", currentProgram);
            userPresetName = tree.getProperty ("userPreset", juce::String()).toString();
            ++presetChangeCount;
            apvts.replaceState (tree);
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LibellaProcessor();
}
