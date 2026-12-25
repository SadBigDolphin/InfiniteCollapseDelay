#include "Processor.h"

namespace icd
{
using namespace juce;
static State::ParameterLayout layout()
{
    State::ParameterLayout result;
    for (auto &d : definitions)
    {
        ParameterID id{d.id, 1};
        if (!d.options)
            result.add(std::make_unique<AudioParameterFloat>(
                id, d.name, NormalisableRange<float>(d.low, d.high, d.step, d.skew), d.initial,
                AudioParameterFloatAttributes().withLabel(d.unit)));
        else if (*d.options)
            result.add(std::make_unique<AudioParameterChoice>(
                id, d.name, StringArray::fromTokens(d.options, "|", ""), int(d.initial)));
        else
            result.add(std::make_unique<AudioParameterBool>(id, d.name, d.initial != 0));
    }
    return result;
}
Processor::Processor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", AudioChannelSet::stereo(), true)
                         .withOutput("Output", AudioChannelSet::stereo(), true)),
      state(*this, nullptr, "InfiniteCollapse", layout())
{
    for (int k = 0; k < count; ++k)
        params[k] = state.getRawParameterValue(definitions[k].id);
}
Settings Processor::read() const noexcept
{
    Settings result;
    for (int k = 0; k < count; ++k)
    {
        auto &d = definitions[k];
        auto v = params[k]->load(std::memory_order_relaxed);
        result[k] = std::isfinite(v) ? std::clamp(v, d.low, d.high) : d.initial;
    }
    return result;
}
void loadPatch(State &state, int index)
{
    if (index < 0 || index >= int(std::size(presets)))
        return;
    auto s = patch(index);
    bool locked = state.getRawParameterValue("lockMix")->load() > .5f;
    for (int i = 0; i < count; ++i)
    {
        if (i == input || i == output || i == lockMix || i == bypass || (i == mix && locked))
            continue;
        auto *p = state.getParameter(definitions[i].id);
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(s[i]));
        p->endChangeGesture();
    }
}
bool Processor::isBusesLayoutSupported(const BusesLayout &b) const
{
    auto in = b.getMainInputChannelSet(), out = b.getMainOutputChannelSet();
    return (in == AudioChannelSet::mono() && (out == in || out == AudioChannelSet::stereo())) ||
           (in == AudioChannelSet::stereo() && in == out);
}
void Processor::prepareToPlay(double sr, int block)
{
    engine.prepare(sr, block);
    setLatencySamples(engine.latencySamples());
    display.level = 0;
    display.bpm = 120;
}
void Processor::processBlock(AudioBuffer<float> &buffer, MidiBuffer &)
{
    ScopedNoDenormals guard;
    double bpm = 120;
    if (auto *host = getPlayHead())
        if (auto info = host->getPosition())
            if (auto tempo = info->getBpm(); tempo && std::isfinite(*tempo) && *tempo > 0)
                bpm = *tempo;
    display.bpm = float(bpm);
    bool stereo = getTotalNumOutputChannels() == 2;
    if (stereo && getTotalNumInputChannels() == 1)
        buffer.copyFrom(1, 0, buffer, 0, 0, buffer.getNumSamples());
    engine.process(buffer.getWritePointer(0), stereo ? buffer.getWritePointer(1) : nullptr, buffer.getNumSamples(),
                   read(), bpm);
    display.level = engine.level();
}
void Processor::getStateInformation(MemoryBlock &dst)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary(*xml, dst);
}
void Processor::setStateInformation(const void *data, int bytes)
{
    auto xml = getXmlFromBinary(data, bytes);
    if (!xml || !xml->hasTagName(state.state.getType().toString()))
        return;
    auto tree = ValueTree::fromXml(*xml);
    for (auto &d : definitions)
    {
        auto child = tree.getChildWithProperty("id", d.id);
        if (!child.isValid())
        {
            child = ValueTree("PARAM");
            child.setProperty("id", d.id, nullptr);
            tree.appendChild(child, nullptr);
        }
        float v = child.getProperty("value", d.initial);
        child.setProperty("value", std::isfinite(v) ? std::clamp(v, d.low, d.high) : d.initial, nullptr);
    }
    state.replaceState(tree);
}
} // namespace icd
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter()
{
    return new icd::Processor;
}
