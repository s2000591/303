#include "PluginProcessor.h"
#include "PluginEditor.h"

HappoProcessor::HappoProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", hp::createLayout())
{
}

bool HappoProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void HappoProcessor::prepareToPlay (double sampleRate, int)
{
    engine.setParams (readParams());
    engine.prepare (sampleRate);
    safety.prepare (sampleRate);
    setLatencySamples (hp::Engine::latencySamples());
    prepared = true;
}

hp::Params HappoProcessor::readParams() const
{
    using namespace hp;
    Params e;
    e.wave = p (id::wave);
    e.sub = p (id::sub);
    e.tune = p (id::tune);
    e.oscStart = juce::jlimit (0, (int) osCount - 1, (int) std::lround (p (id::oscStart)));
    e.filterType = juce::jlimit (0, (int) fCount - 1, (int) std::lround (p (id::filterType)));
    e.cutoff = p (id::cutoff);
    e.reso = p (id::reso);
    e.envMod = p (id::envMod);
    e.decay = p (id::decay);
    e.accent = p (id::accent);
    e.drive = p (id::drive);
    e.acid = p (id::acid);
    e.keyTrack = p (id::keyTrack);
    e.ampDecay = p (id::ampDecay);
    e.slideTime = p (id::slideTime);
    e.slideKey = (int) std::lround (p (id::slideKey));
    e.accentKey = (int) std::lround (p (id::accentKey));
    e.accentVel = (int) std::lround (p (id::accentVel));
    e.dist = p (id::dist);
    e.tone = p (id::tone);
    e.distMix = p (id::distMix);
    e.distType = juce::jlimit (0, (int) dCount - 1, (int) std::lround (p (id::distType)));
    e.bandFreq = p (id::bandFreq);
    e.bandFocus = p (id::bandFocus);
    e.eqLow = p (id::eqLow);
    e.eqMid = p (id::eqMid);
    e.eqHigh = p (id::eqHigh);
    e.phAmount = p (id::phAmount);
    e.phRate = (int) std::lround (p (id::phRate));
    e.phFeedback = p (id::phFeedback);
    e.mbSquash = p (id::mbSquash);
    e.mbScream = p (id::mbScream);
    e.satModel = juce::jlimit (0, 4, (int) std::lround (p (id::satModel)));
    e.satDrive = p (id::satDrive); e.satChar = p (id::satChar); e.satTone = p (id::satTone); e.satMix = p (id::satMix);
    e.volumeDb = p (id::volume);
    return e;
}

void HappoProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    if (! prepared || buffer.getNumChannels() < 2)
        return;

    engine.setParams (readParams());
    {
        double bpm = 120.0, ppq = 0.0;
        bool playing = false;
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
            {
                if (auto b = pos->getBpm()) bpm = *b;
                if (auto q = pos->getPpqPosition()) ppq = *q;
                playing = pos->getIsPlaying();
            }
        engine.setTransport (bpm, ppq, playing);
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const int total = buffer.getNumSamples();
    int cursor = 0;
    for (const auto meta : midi)
    {
        const int at = juce::jlimit (0, total, meta.samplePosition);
        if (at > cursor)
        {
            engine.render (L + cursor, R + cursor, at - cursor);
            cursor = at;
        }
        const auto m = meta.getMessage();
        if (m.isNoteOn() && learnWhich.load() != 0 && learnedNote.load() < 0)
            learnedNote.store (m.getNoteNumber()); // opittava nuotti ei soi
        else if (m.isNoteOn())
            engine.noteOn (m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff())
            engine.noteOff (m.getNoteNumber());
        else if (m.isAllNotesOff() || m.isAllSoundOff())
            engine.allNotesOff (m.isAllSoundOff());
    }
    if (cursor < total)
        engine.render (L + cursor, R + cursor, total - cursor);
    ledGate.store (engine.gateLed());
    ledSlide.store (engine.slideLed());
    ledAccent.store (engine.accentLed());

    // kuulon turvaketju: aina viimeisenä, ei ohitusta
    safety.process (L, R, total);

    for (int ch = 2; ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, total);
}

int HappoProcessor::getNumPrograms()
{
    return (int) hp::factoryPresets().size();
}

const juce::String HappoProcessor::getProgramName (int index)
{
    const auto& p = hp::factoryPresets();
    return juce::isPositiveAndBelow (index, (int) p.size()) ? hp::u8 (p[(size_t) index].name) : juce::String();
}

void HappoProcessor::setCurrentProgram (int index)
{
    const auto& presets = hp::factoryPresets();
    if (! juce::isPositiveAndBelow (index, (int) presets.size()))
        return;
    currentProgram = index;
    // slide-/aksenttinuotit ja velocity-raja ovat käyttäjän asetuksia: preset ei koske niihin
    auto keep = [] (const juce::String& pid)
    { return pid == hp::id::slideKey || pid == hp::id::accentKey || pid == hp::id::accentVel; };
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            if (! keep (rp->getParameterID()))
                rp->setValueNotifyingHost (rp->getDefaultValue());
    for (const auto& [pid, value] : presets[(size_t) index].values)
        if (auto* rp = apvts.getParameter (pid))
            rp->setValueNotifyingHost (rp->convertTo0to1 (value));
}

juce::AudioProcessorEditor* HappoProcessor::createEditor()
{
    return new HappoEditor (*this);
}

void HappoProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void HappoProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            apvts.replaceState (tree);
            for (auto c : tree)
                if (auto* rp = apvts.getParameter (c.getProperty ("id").toString()))
                    rp->setValueNotifyingHost (rp->convertTo0to1 ((float) (double) c.getProperty ("value")));
        }
}

#ifndef HP_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HappoProcessor();
}
#endif
